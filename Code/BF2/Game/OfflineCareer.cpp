#include "OfflineCareer.h"
#include <algorithm>
#include <cstdlib>
#include <mutex>
#if defined(__ANDROID__) && !DEDICATED
#include <jni.h>
#include "ProfileManager.h"
#include "../Core/ClassManager.h"
#include "../Core/SmartItf.h"
extern "C" void* SDL_GetAndroidJNIEnv();
extern "C" void* SDL_GetAndroidActivity();
#endif

namespace dice { namespace bf2 { namespace offlineCareer {
namespace { std::mutex cacheMutex; Snapshot cached; bool cachedValid = false; }
void invalidate() { std::lock_guard<std::mutex> lock(cacheMutex); cachedValid = false; }
bool isBaseUnlock(int id) { return id >= 11 && id <= 77 && id % 11 == 0; }

bool decode(const int* v, std::size_t count, Snapshot& out)
{
    if (!v || count < 9 || (v[0] != 1 && v[0] != 2) || v[2] < 0 || v[3] < 0 || v[4] < 0 ||
        v[5] < 0 || v[5] > 21 || v[6] < 0 || v[6] > 7 ||
        v[7] < 0 || v[7] > 7 || v[8] < 0 || v[8] > 128) return false;
    const std::size_t end = 9u + static_cast<std::size_t>(v[7]) + 3u * v[8];
    if (count < end || (v[0] == 1 && count != end)) return false;
    Snapshot fresh;
    fresh.score = v[1]; fresh.kills = v[2]; fresh.deaths = v[3];
    fresh.rounds = v[4]; fresh.rank = v[5]; fresh.credits = v[6];
    for (int i = 0; i < v[7]; ++i)
    {
        const int id = v[9 + i];
        if (!isBaseUnlock(id) || std::find(fresh.unlocks.begin(), fresh.unlocks.end(), id) != fresh.unlocks.end())
            return false;
        fresh.unlocks.push_back(id);
    }
    for (int i = 0; i < v[8]; ++i)
    {
        const int* a = v + 9 + v[7] + 3 * i;
        if (a[0] <= 0 || a[1] < 1 || a[1] > 3 || a[2] < 0) return false;
        for (const Award& old : fresh.awards) if (old.id == a[0]) return false;
        fresh.awards.push_back({a[0], a[1], a[2]});
    }
    if (v[0] == 2)
    {
        if (count == end || v[end] < 0 || v[end] > 13 || count != end + 1 + 4u * v[end])
            return false;
        bool seen[13] = {};
        for (int i = 0; i < v[end]; ++i)
        {
            const int* row = v + end + 1 + 4 * i;
            if (row[0] < 0 || row[0] >= 13 || seen[row[0]] ||
                row[1] < 0 || row[2] < 0 || row[3] < 0) return false;
            seen[row[0]] = true;
            fresh.weapons.push_back({row[0], row[1], row[2], row[3]});
        }
    }
    out = fresh;
    return true;
}

#if defined(__ANDROID__) && !DEDICATED
namespace {
// SDL owns the JavaVM and attaches its native game thread. Activity references
// returned here are local JNI references and are always released on that thread.
struct Activity
{
    JNIEnv* env;
    jobject object;
    jclass type;
    Activity() : env(static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv())), object(nullptr), type(nullptr)
    {
        if (env) object = static_cast<jobject>(SDL_GetAndroidActivity());
        if (object) type = env->GetObjectClass(object);
    }
    ~Activity() { if (type) env->DeleteLocalRef(type); if (object) env->DeleteLocalRef(object); }
    bool ok() { if (!env) return false; if (env->ExceptionCheck()) { env->ExceptionClear(); return false; } return object && type; }
    jmethodID method(const char* name, const char* signature)
    {
        if (!ok()) return nullptr;
        jmethodID id = env->GetMethodID(type, name, signature);
        return ok() ? id : nullptr;
    }
    bool enabled()
    {
        const char* disabled = std::getenv("BF2_PORT_CAREER_DISABLED");
        if (disabled && disabled[0] == '1') return false;
        if (hfe::classManager)
        {
            hfe::IBase* manager = hfe::classManager->getSingleton(std::string("ProfileManager"));
            if (manager && static_cast<hfe::IProfileManager*>(manager)->getCurrentProfile()) return false;
        }
        jmethodID id = method("offlineCareerActive", "()Z");
        if (!id) return false;
        bool value = env->CallBooleanMethod(object, id) == JNI_TRUE;
        return ok() && value;
    }
};
}
bool active() { Activity a; return a.enabled(); }
bool read(Snapshot& out)
{
    Activity a;
    if (!a.enabled()) return false;
    std::lock_guard<std::mutex> lock(cacheMutex);
    if (cachedValid) { out = cached; return true; }
    jmethodID method = a.method("offlineCareerSnapshot", "()[I");
    if (!method) return false;
    jintArray array = static_cast<jintArray>(a.env->CallObjectMethod(a.object, method));
    if (!a.ok() || !array) return false;
    const jsize count = a.env->GetArrayLength(array);
    std::vector<int> values;
    if (count >= 9 && count <= 453)
    {
        values.resize(count);
        a.env->GetIntArrayRegion(array, 0, count, values.data());
    }
    a.env->DeleteLocalRef(array);
    Snapshot fresh;
    if (!a.ok() || !decode(values.data(), values.size(), fresh)) return false;
    method = a.method("offlineCareerPlayerName", "()Ljava/lang/String;");
    if (!method) return false;
    jstring name = static_cast<jstring>(a.env->CallObjectMethod(a.object, method));
    if (!a.ok() || !name) return false;
    const char* chars = a.env->GetStringUTFChars(name, nullptr);
    if (chars) { fresh.name = chars; a.env->ReleaseStringUTFChars(name, chars); }
    a.env->DeleteLocalRef(name);
    if (!a.ok() || fresh.name.empty()) return false;
    cached = fresh;
    cachedValid = true;
    out = fresh;
    return true;
}
bool selectUnlock(int id)
{
    if (!isBaseUnlock(id)) return false;
    Activity a;
    if (!a.enabled()) return false;
    jmethodID method = a.method("offlineCareerSelectUnlock", "(I)Z");
    if (!method) return false;
    bool result = a.env->CallBooleanMethod(a.object, method, id) == JNI_TRUE;
    invalidate();
    return a.ok() && result;
}
#else
bool active() { return false; }
bool read(Snapshot&) { return false; }
bool selectUnlock(int) { return false; }
#endif
int profileId() { return active() ? 1 : 0; }
} } }
