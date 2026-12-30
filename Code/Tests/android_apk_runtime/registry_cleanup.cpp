// [TEMP] ARM64 fixture against either packaged client's real menu registry.
// Large mixed lists on a deliberately small Android thread stack.
#include "../../BF2/External/BFMeme/NamedObjectRegistry.h"
#include "../../BF2/External/BFMeme/Object.h"
#include "../../BF2/External/BFMeme/TypeDescriptor.h"
#include <jni.h>
#include <pthread.h>
#include <cstdio>
#include <cstring>

using namespace dice::meme;
extern "C" jlong JNICALL Java_com_mackillergr_bf2_BotActivityView_nativeSnapshot(JNIEnv*, jclass);

static char events[32];
static int indexInLog;
struct Payload : Object {
    int number;
    NameTreeObjectEntry* owner;
    explicit Payload(int n) : number(n), owner(new NameTreeObjectEntry(this)) { getType()->addInstance(); }
    const char* getName() override { return number == 2 ? nullptr : "named"; }
    bool visit0x2c(System*, Stream*) override {
        events[indexInLog++] = char('0' + number);
        return !owner->getObject() && number != 5;
    }
    bool destroyRuntime() override {
        events[indexInLog++] = char('a' + number - 1);
        return true;
    }
};

static bool verifyOrder()
{
    NameTreeRoot root;
    auto* first = (new Payload(1))->owner;
    auto* second = (new Payload(2))->owner;
    auto* folder = new NameTreeContainer("child");
    root.setChildren(first);
    first->next = second;
    second->next = folder;
    folder->setChildren((new Payload(3))->owner);
    root.next = (new Payload(4))->owner;
    // The anonymous object is consumed during preClose. Named objects
    // remain for close, after all siblings and children have been visited.
    if (!root.close(nullptr) || std::strcmp(events, "12b34acd")) return false;
    if (first->getObject() || second->getObject() || root.next->getObject()) return false;
    auto* refused = new Payload(5);
    auto* later = new Payload(6);
    NameTreeRoot rejected;
    rejected.setChildren(refused->owner);
    refused->owner->next = later->owner;
    if (rejected.close(nullptr) || refused->owner->getObject() || later->owner->getObject() != later ||
        std::strcmp(events, "12b34acd5")) return false;
    RuntimeObject* retained = refused;
    return destroyRuntimeObject(retained) && later->owner->close(nullptr);
}

static void* exercise(void*)
{
    static int failed;
    for (int pass = 0; pass < 3; ++pass) {
        NameTreeRoot root;
        NameTreeNode* head = nullptr;
        for (int i = 0; i < 65536; ++i) {
            NameTreeNode* node = new NameTreeObjectEntry(nullptr);
            if (i % 1024 == 0) {
                auto* folder = new NameTreeContainer("folder");
                folder->setChildren(node);
                node = folder;
            }
            node->next = head;
            head = node;
        }
        root.setChildren(head);
        root.next = new NameTreeObjectEntry(nullptr);
        if (!root.close(nullptr)) return &failed;
        int count = 0;
        for (auto* node = root.getChildren(); node; node = node->next) ++count;
        if (count != 65536) return &failed;
    }
    return nullptr;
}

int main()
{
    if (!verifyOrder()) return 4;
    pthread_attr_t attr;
    pthread_t thread;
    void* result = nullptr;
    if (pthread_attr_init(&attr) || pthread_attr_setstacksize(&attr, 256 * 1024) ||
        pthread_create(&thread, &attr, exercise, nullptr)) return 1;
    pthread_attr_destroy(&attr);
    if (pthread_join(thread, &result) || result) return 2;
    if (Java_com_mackillergr_bf2_BotActivityView_nativeSnapshot(nullptr, nullptr)) return 3;
    std::puts("Closed and destroyed 3 x 65536 entries on a 256 KiB stack. Bot HUD starts clear.");
    return 0;
}
