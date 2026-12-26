// Boundary fixture: real JNI career reader + SwiffHost, controlled Java ledger
// responses and imported catalogue. Does not claim an Android Activity or SWF run.
#include "Game/OfflineCareer.h"
#include "Game/ProfileManager.h"
#include "Core/ClassManager.h"
#include "Core/SmartItf.h"
#include "Menu/ISwiffHost.h"
// The host uses release() in production; expose only its destructor's access to
// allow a fixture subclass supplying the absent imported award catalogue.
#define private public
#include "Menu/SwiffHost.h"
#undef private
#include "Menu/MenuTeamManager.h"
#include "Game/Persistence/PlayerAwards.h"
#include "Game/Persistence/PlayerUnlockInfo.h"
#include "IO/File/FileManager.h"
#include <jni.h>
#include <cassert>
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <sstream>
#include <iterator>

using namespace dice::hfe;
namespace career = dice::bf2::offlineCareer;
namespace {
bool enabled = true, exceptionPending = false, online = false;
int snapshotCalls = 0, purchaseCalls = 0, checks = 0;
std::vector<int> values = {1, 800, 17, 9, 3, 3, 2, 1, 1, 11, 1031105, 1, 1700000000};
const char* name = "Offline Soldier";
void check(bool value) { ++checks; if (!value) { std::fprintf(stderr, "FAIL check %d\n", checks); std::abort(); } }
jboolean pending(JNIEnv*) { return exceptionPending; }
void clear(JNIEnv*) { exceptionPending = false; }
void drop(JNIEnv*, jobject) {}
jclass type(JNIEnv*, jobject) { return reinterpret_cast<jclass>(1); }
jmethodID method(JNIEnv*, jclass, const char* n, const char*)
{
    int id = !std::strcmp(n, "offlineCareerActive") ? 1 : !std::strcmp(n, "offlineCareerSnapshot") ? 2 :
        !std::strcmp(n, "offlineCareerPlayerName") ? 3 : !std::strcmp(n, "offlineCareerSelectUnlock") ? 4 : 0;
    return reinterpret_cast<jmethodID>(static_cast<intptr_t>(id));
}
jobject objectCall(JNIEnv*, jobject, jmethodID id, va_list)
{
    if (reinterpret_cast<intptr_t>(id) == 2) ++snapshotCalls;
    return reinterpret_cast<jobject>(id);
}
jboolean boolCall(JNIEnv*, jobject, jmethodID id, va_list args)
{
    if (reinterpret_cast<intptr_t>(id) == 1) return enabled;
    ++purchaseCalls;
    int item = va_arg(args, int);
    if (!career::isBaseUnlock(item) || !values[6]) return false;
    for (int i = 0; i < values[7]; ++i) if (values[9 + i] == item) return false;
    values.insert(values.begin() + 9 + values[7], item);
    ++values[7]; --values[6]; return true;
}
jsize length(JNIEnv*, jarray) { return values.size(); }
void region(JNIEnv*, jintArray, jsize from, jsize count, jint* out)
{ std::copy(values.begin() + from, values.begin() + from + count, out); }
const char* chars(JNIEnv*, jstring, jboolean*) { return name; }
void releaseChars(JNIEnv*, jstring, const char*) {}
JNINativeInterface table{};
JNIEnv env{&table};

class Profiles : public ProfileManager
{
    OnlineProfile remote;
public:
    OnlineProfile* getCurrentProfile() override { return online ? &remote : nullptr; }
};
class Teams : public MenuTeamManager
{
public:
    MenuTeam team;
    Teams()
    {
        team.teamId = 1;
        for (int i = 0; i < 7; ++i)
        {
            MenuKit kit{}; kit.index = i;
            MenuEquipment base{}; base.templateName = "base_" + std::to_string(i);
            base.description = "fixture_base_description"; base.unlockLevel = 1; base.equipmentType = 0;
            kit.equipment.push_back(base);
            base.templateName = "special_forces_" + std::to_string(i); base.unlockLevel = 2;
            kit.equipment.push_back(base);
            team.kits.push_back(kit);
        }
    }
    bool init() override { return true; }
    int getTeamCount() override { return 1; }
    MenuTeam* getTeam(unsigned int i) override { return i ? nullptr : &team; }
};
class Registry : public ClassManager
{
public:
    Profiles profiles;
    Teams teams;
    IMenuTeamManager* menu = &teams;
    IBase* getSingleton(const std::string& key) override
    {
        if (key == "ProfileManager") return &profiles;
        if (key == "MenuTeamManager") return menu;
        return nullptr;
    }
};
class Host : public SwiffHost
{
    PlayerAwards awards;
public:
    IBase* getPlayerAwards() override { return &awards; }
};

class DataStream : public io::INonlinearStream
{
    std::string data;
    unsigned position = 0;
public:
    explicit DataStream(std::string value) : data(std::move(value)) {}
    void addRef() override {}
    int getRef() override { return 1; }
    int release() override { delete this; return 0; }
    void* queryInterface(unsigned) const override { return nullptr; }
    unsigned read(void* out, unsigned size) override
    { size = std::min(size, static_cast<unsigned>(data.size()) - position); std::memcpy(out, data.data() + position, size); position += size; return size; }
    unsigned write(const void*, unsigned) override { std::abort(); }
    int skip(unsigned n) override { position += n; return position; }
    int getAvailableBytes() override { return data.size() - position; }
    io::IStream* clone() override { std::abort(); }
    bool canRead() override { return true; }
    bool canWrite() override { return false; }
    int seek(io::SeekOrigin, int) override { std::abort(); }
    int getPosition() override { return position; }
    int getSize() override { return data.size(); }
};
class DataFiles : public io::FileManager
{
    std::string root;
public:
    explicit DataFiles(const char* path) : root(path) {}
    bool load(std::string file, std::string& data)
    {
        for (char& c : file) { if (c >= 'A' && c <= 'Z') c += 'a' - 'A'; }
        std::ifstream input(root + "/" + file, std::ios::binary);
        if (!input) return false;
        data.assign(std::istreambuf_iterator<char>(input), {}); return true;
    }
    bool getFileInfo(const std::string& file, io::FileInfo& info) override
    { std::string text; if (!load(file, text)) return false; info.size = text.size(); return true; }
    bool readFile(const std::string& file, void* out, unsigned size, unsigned& read) override
    { std::string text; if (!load(file, text)) return false; read = std::min(size, static_cast<unsigned>(text.size())); std::memcpy(out, text.data(), read); return true; }
    io::IStream* open(const std::string& file, io::FileMode, io::FileAccess, unsigned) override
    { std::string text; return load(file, text) ? new DataStream(text) : nullptr; }
};
class ParsedTeams : public MenuTeamManager
{
public:
    // The fixture executes the real addTeam/addKit methods below before handing
    // this catalogue to BFHQ; there is no engine console in this boundary test.
    bool init() override { return true; }
};
void stockCatalogue(const char* path, Registry& registry)
{
    DataFiles files(path);
    io::FileManager* previous = io::fileManager; io::fileManager = &files;
    ParsedTeams parsed;
    std::string script; check(files.load("menu/external/flashmenu/menuteams.con", script));
    std::istringstream lines(script); std::string line;
    while (std::getline(lines, line))
    {
        for (char& c : line) if (c == '"') c = ' ';
        std::istringstream words(line); std::string command, a, b; words >> command >> a >> b;
        if (command == "MenuTeamManager.addTeam") check(parsed.addTeam(a, b));
        if (command == "MenuTeamManager.setTeamId") check(parsed.setTeamId(std::atoi(a.c_str())));
        if (command == "MenuTeamManager.addKit") check(parsed.addKit(a));
    }
    registry.menu = &parsed;
    {
        Host host;
        std::vector<IPlayerUnlockInfo::Item> items;
        auto* catalogue = static_cast<IPlayerUnlockInfo*>(host.getPlayerUnlockInfo());
        check(catalogue->getItems(items) && items.size() == 7);
        const char* expected[] = {"chsht_protecta", "usrif_G3A3", "USSHT_Jackhammer", "usrif_sa80", "usrif_g36c", "RULMG_PKM", "ussni_m95_barret"};
        for (int k = 0; k < 7; ++k)
        {
            check(items[k].id == 11u * (k + 1) && items[k].kit == unsigned(k));
            check(items[k].name == expected[k] && !items[k].description.empty());
        }
        check(parsed.getTeamCount() == 4);
        // Missing optional Weapon.desc leaves a readable kit but no sellable
        // weapon in that slot; actual parser must not read an indeterminate type.
        check(parsed.addTeam("MISSING", "fixture") && parsed.addKit("missing.con"));
        const MenuEquipment& missing = parsed.getTeam(4)->kits[0].equipment[0];
        check(missing.equipmentType == -1 && missing.stat70 == 0);
    }
    registry.menu = &registry.teams;
    io::fileManager = previous;
}
}
// Only the SDL/Java boundary is supplied by this executable; no production career
// or SwiffHost methods are overridden in the exact-library mode.
extern "C" void* SDL_GetAndroidJNIEnv() { return &env; }
extern "C" void* SDL_GetAndroidActivity() { return reinterpret_cast<void*>(1); }

#ifndef BF2_OFFLINE_BFHQ_NO_MAIN
int main(int argc, char** argv)
{
    table.ExceptionCheck = pending; table.ExceptionClear = clear;
    table.DeleteLocalRef = drop; table.GetObjectClass = type; table.GetMethodID = method;
    table.CallObjectMethodV = objectCall; table.CallBooleanMethodV = boolCall;
    table.GetArrayLength = length; table.GetIntArrayRegion = region;
    table.GetStringUTFChars = chars; table.ReleaseStringUTFChars = releaseChars;
    Registry registry;
    ClassManager* previous = classManager; classManager = &registry;
    {
        Host host;
        career::Snapshot state;
        check(career::active()); check(career::profileId() == 1);
        check(career::read(state) && state.score == 800 && state.unlocks.size() == 1);
        check(state.awards.size() == 1 && state.name == name);
        check(career::read(state) && snapshotCalls == 1);
        SwiffPlayerStatsRecord stats;
        check(host.getPlayerStatsRecord(1, stats));
        check(stats.scor == 800 && stats.kill == 17 && stats.deth == 9 && stats.rank == 3);
        check(stats.fkit == -1 && stats.fmap == -1);
        check(!host.getPlayerStatsRecord(999, stats));
        check(host.getSelectedPlayerId() == 1 && host.getSelectedPlayerName() == name);
        IPlayerRankInfo::RankInfo rank{};
        check(host.getRankInfo(1, &rank) && rank.rank == 3 && rank.change == 0);
        check(host.getRankProgress() == 0.0f);
        check(host.getRankC(7) == 9 && host.getRankC(9) == 9);
        IPlayerUnlocks::UnlockCache unlocks{};
        check(host.getUnlocks(1, &unlocks) && unlocks.items.size() == 7);
        check(unlocks.available == 2 && unlocks.selected == 1 && unlocks.items[0].status == 1);
        check(unlocks.items[6].id == 77 && unlocks.items[6].status == 0);
        IPlayerAwards::AwardList awards{};
        check(host.getCachedAwards(1, &awards) && awards.awards.size() == 1);
        check(awards.awards[0].id == 1031105 && awards.awards[0].when == 1700000000);
        check(!career::selectUnlock(88) && purchaseCalls == 0);
        check(career::selectUnlock(22) && purchaseCalls == 1);
        check(career::read(state) && state.credits == 1 && state.unlocks.size() == 2 && snapshotCalls == 2);
        check(!career::selectUnlock(22));
        values[1] = 1500; host.resetStatsCache();
        check(host.getPlayerStatsRecord(1, stats) && stats.scor == 1500);
        check(host.getRankProgress() > 0.4f && host.getRankProgress() < 0.42f);
        check(!host.fetchLeaderboard(1, 0, 1));
        enabled = false; check(!career::active() && !career::read(state)); enabled = true;
        online = true; check(!career::active() && !career::read(state)); online = false;
        setenv("BF2_PORT_CAREER_DISABLED", "1", 1); check(!career::active()); unsetenv("BF2_PORT_CAREER_DISABLED");
        values[0] = 2; career::invalidate(); check(!career::read(state)); values[0] = 1;
        values.push_back(0); check(!career::read(state)); values.pop_back();
        const auto legacy = values;
        values[0] = 2;
        values.insert(values.end(), {2, 5, 8, 2, 3661, 9, 7, 0, 15});
        career::invalidate();
        check(host.getPlayerStatsRecord(1, stats) && stats.fwea == 5 && stats.fweaTime == "1:01:01");
        check(stats.weapons[5].kills == 8 && stats.weapons[5].deaths == 2);
        check(stats.weapons[5].time == "1:01:01" && stats.weapons[5].kd == "4.00");
        check(stats.weapons[9].kills == 7 && stats.weapons[9].kd == "-");
        career::invalidate();
        values[values.size() - 4] = 5; check(!career::read(state));
        values[values.size() - 4] = 13; check(!career::read(state));
        values[values.size() - 4] = 9; values.back() = -1; check(!career::read(state));
        values.pop_back(); check(!career::read(state));
        values = legacy;
        values[7] = 100; check(!career::read(state)); values[7] = 2;
        values[10] = 11; check(!career::read(state)); values[10] = 22;
        values[6] = -1; check(!career::read(state)); values[6] = 1;
        check(career::read(state));
        values[1] = -10; career::invalidate();
        check(career::read(state) && state.score == -10 && host.getRankProgress() == 0.0f);
        values[1] = 50000; values[5] = 9; career::invalidate();
        check(career::read(state) && host.getRankProgress() == 1.0f);
    }
    if (argc > 1) stockCatalogue(argv[1], registry);
    classManager = previous;
    std::printf("PASS %d offline BFHQ JNI/host checks\n", checks);
    return 0;
}
#endif
