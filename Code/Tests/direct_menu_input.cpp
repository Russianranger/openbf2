// [TEMP] Execute the verbatim production input filter with bounded observers.
// The input sample uses its real declaration. Other objects observe decisions;
// this fixture does not claim their class ABI or an SDL/device integration test.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include "../BF2/IO/Input/GameInput.h"
using dice::hfe::io::GameInput;
static int checks;
static void check(bool value, const char* label)
{
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::abort(); }
}
namespace io {
using dice::hfe::io::GameInput;
struct Console { static std::string ignoredString_; };
std::string Console::ignoredString_;
struct MainConsole {
    void updateKeyMacros(const GameInput&) {}
    void updateGameInput(const GameInput&) {}
    bool getConsoleActive() { return false; }
    template<class... Args> void executeLine(Args...) { std::abort(); }
} console;
MainConsole* mainConsole = &console;
}
enum EventCategory { Menu = 10 };
struct Events {
    int count = 0;
    void postEvent(EventCategory category, unsigned id, void* data, float delay)
    { check(category == Menu && id == 11 && !data && delay == 2.0f, "original delayed menu event"); ++count; }
} events;
Events* eventManager = &events;
struct MenuLogic { int inputs = 0; void handleInput(GameInput&) { ++inputs; } } menu;
MenuLogic* menuLogic;
struct Settings {
    bool menu = false;
    bool boolGet(const std::string& key, bool fallback)
    { check(key == "GSMenu" && !fallback, "original settings query"); return menu; }
} settingsObject;
Settings* settings = &settingsObject;
struct Hud {
    bool chat = false, commander = false, loading = false;
    int mode = 0, inputs = 0;
    std::vector<int> modes;
    bool isChatActive() { return chat; }
    bool isSquadRenameActive() { return false; }
    bool isSquadCreateActive() { return false; }
    int getMode() { return mode; }
    void setMenuLoading(bool value) { loading = value; }
    std::wstring getLocalizedString(const std::string&) { return L"menu loading"; }
    void showWideHelp(const std::wstring&, float seconds) { check(seconds == 5.0f, "existing loading message"); }
    bool isCommanderShown() { return commander; }
    void setMode(int value, bool) { modes.push_back(value); }
    void handleGameInput(float, GameInput&) { ++inputs; }
} hud;
Hud* hudManager = &hud;
struct System { int rate = 0; void setSimulationRate(int value) { rate = value; } } systemObject;
System* g_system = &systemObject;
struct Console { bool active = false; bool getConsoleActive() { return active; } void setConsoleActive(bool value) { active = value; } } console;
struct Render { void toggleFullscreen() { std::abort(); } } render;
int consoleCharCount, consoleCharRead, consoleCharWrite;
static int gameObject;
void* game;
struct BF2Engine {
    Console* bf2Console = &console;
    Render* bf2Render = &render;
    bool byte53 = true, byte64 = true, quitNextFrameFlag = false;
    float frameTime = 0.02f;
    time_t sessionStartTime = 0;
    bool filterGameInput(GameInput&);
};
#include "direct_menu_actual.inc"

static void trigger(GameInput& input, bool enabled)
{
    std::memset(&input, 0, sizeof(input));
    const unsigned mask = enabled ? 4u : 0u;
    const float axis = enabled ? 1.0f : 0.0f;
    static_assert(sizeof(input) >= 0x130, "actual input mask storage");
    std::memcpy(reinterpret_cast<char*>(&input) + 0x128, &mask, sizeof(mask));
    std::memcpy(reinterpret_cast<char*>(&input) + 8, &axis, sizeof(axis));
}
int main()
{
    BF2Engine engine;
    GameInput input;
    setenv("BF2_PORT_DIRECT_START", "1", 1);
    trigger(input, true);
    engine.filterGameInput(input);
    check(events.count == 0 && !settings->menu, "direct boot without game cannot open menu or change GSMenu");
    game = &gameObject;
    trigger(input, false);
    engine.filterGameInput(input);
    check(events.count == 0 && !settings->menu, "direct game never automatically opens menu");
    trigger(input, true);
    for (int blockedMode : {13, 14}) {
        hud.mode = blockedMode; engine.filterGameInput(input);
        check(events.count == 0, "existing restricted HUD mode gate");
    }
    hud.mode = 0; hud.chat = true;
    engine.filterGameInput(input);
    check(events.count == 0, "chat still consumes Escape");
    hud.chat = false; engine.sessionStartTime = std::time(nullptr) + 60;
    engine.filterGameInput(input);
    check(events.count == 0, "existing recent-menu timing gate");
    engine.sessionStartTime = 0;
    const bool consumed = !engine.filterGameInput(input);
#if defined(__ANDROID__) && !DEDICATED
    check(consumed && events.count == 1 && hud.loading && g_system->rate == 100,
          "direct Escape requests original menu while startup GSMenu remains false");
    check(!settings->menu, "explicit direct menu request does not mutate startup setting");
#else
    check(events.count == 0, "Android policy does not alter other platforms or dedicated image");
#endif
    const int before = events.count;
    unsetenv("BF2_PORT_DIRECT_START");
    engine.filterGameInput(input);
    check(events.count == before, "ordinary no-menu sessions remain disabled");
    settings->menu = true; hud.commander = true; hud.modes.clear();
    engine.filterGameInput(input);
#if !DEDICATED
    check(events.count == before + 1 && hud.modes == std::vector<int>({15, 0}),
          "native-menu sessions and commander dismissal remain unchanged");
    menuLogic = &menu;
    engine.filterGameInput(input);
    check(events.count == before + 1 && menu.inputs == 1, "existing menu receives input without reopening");
#else
    check(events.count == before, "dedicated image never opens menu");
#endif
    std::printf("PASS direct menu input DEDICATED=%d: %d checks\n", DEDICATED, checks);
}
