// [TEMP] Headless menu collaborators. Only the setup/console/device boundaries are fixtures;
// class rows, ClassManager, the end-of-round class and all their virtual dispatch are production code.
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <limits>
#include <map>
#include <type_traits>
#include <string>
#include <vector>
#include "../BF2/Menu/EndOfRoundLogic.h"
#include "../BF2/Menu/BetweenRoundsLogic.h"
#include "../BF2/Menu/ISwiffPlayer.h"
#include "../BF2/Menu/ISwiffHost.h"
#include "../BF2/Menu/ISwiffRender.h"
#include "../BF2/Menu/IMenuTeamManager.h"
#include "../BF2/Game/ControlSettings.h"
#include "../BF2/Core/Modules.h"
#include "../BF2/Core/ClassManager.h"
#include "../BF2/Core/EventManager.h"
#include "../BF2/Core/Ids.h"
#include "../BF2/Game/Main/BF2Engine.h"
#include "../BF2/Game/Main/BF2EngineSetup.h"
#include "../BF2/Game/Main/BF2Console.h"
#include "../BF2/Game/Main/Game.h"
#include "../BF2/IO/Console/Console.h"
#include "../BF2/IO/Input/GameInput.h"

using namespace dice::hfe;
static unsigned checks;
static void check(bool value, const char* label)
{
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
[[noreturn]] static void unexpected(const char* name)
{
    std::fprintf(stderr, "[TEMP] unexpected dependency: %s\n", name);
    std::abort();
}
#include "menu_logic_fakes.h"

void* LoadLibrary(const char*) { unexpected("LoadLibrary"); }

static std::vector<std::string> calls;
static bool runtimeDedicated;
static int swiffStarts, swiffStops, consoleToggles;
static int translatedKey, translationResult;
static unsigned short translatedChar;
static bool cursorVisible;
static void* activeCursor;
int ShowCursor(int value) { cursorVisible = value != 0; return value; }
void* SetCursor(void* value) { activeCursor = value; return value; }

namespace dice { namespace hfe {
ClassManager* classManager;
EventManager* eventManager;
IGame* game;
BF2Engine* bf2Engine;
IMenuLogic* menuLogic = nullptr;
IBase* g_controlSettings;
namespace io {
IBase* inputDeviceManager; IBase* controlMapManager; OldConsole* mainConsole;
int g_falconMouseMode;
OldConsole::OldConsole() {}
OldConsole::~OldConsole() {}
OldConsole::Level::Level() {}
}
char consoleCharBuffer[256];
int consoleCharCount, consoleCharRead, consoleCharWrite;
bool isDedicated() { return runtimeDedicated; }
// Engine/setup carriers and side-effect recorders: no application, plugin, console or window starts.
BF2Engine::BF2Engine(BF2*) : bf2EngineSetup(0), window(0), bf2Console(0) {}
BF2Engine::~BF2Engine() {}
BF2EngineSetup::BF2EngineSetup(BF2Engine*) {}
BF2EngineSetup::~BF2EngineSetup() {}
bool BF2EngineSetup::initSwiff() { ++swiffStarts; calls.push_back("swiff-start"); return false; }
void BF2EngineSetup::shutdownSwiff() { ++swiffStops; calls.push_back("swiff-stop"); }
BF2Console::BF2Console() : m_consoleActive(false) {}
BF2Console::~BF2Console() {}
void BF2Console::setConsoleActive(bool active) { m_consoleActive = active; ++consoleToggles; }
EventManager::EventManager() {}
EventManager::~EventManager() {}
int menuScanCodeToChar(unsigned int key, unsigned short* out)
{
    if (static_cast<int>(key) != translatedKey) return 0;
    out[0] = translatedChar;
    return translationResult;
}
struct BF2EngineFixture
{
    static void setup(BF2Engine& engine, BF2EngineSetup& setup) { engine.bf2EngineSetup = &setup; }
};
struct MenuLogicFixture
{
    template<class T> static bool empty(const T& m)
    { return m.m_refCount == 1 && !m.m_swiffActive && !m.m_frameActive && !m.m_player && !m.m_host
          && !m.m_render && !m.m_console && m.m_activeControlMapName.empty(); }
    template<class T> static bool active(const T& m) { return m.m_swiffActive; }
    template<class T> static bool frame(const T& m) { return m.m_frameActive; }
    template<class T> static std::string map(const T& m) { return m.m_activeControlMapName; }
    static void layout()
    {
        // Native declaration/virtual dispatch is tested below. This host test does not
        // claim retail-x86 or Android-libc++ object offsets from a Linux STL build.
        static_assert(std::is_same<decltype(&EndOfRoundLogic::handleInput),
            bool (EndOfRoundLogic::*)(io::GameInput&)>::value, "Thor menu input ABI");
    }
};
} }

struct Player : ui::UnusedISwiffPlayer
{
    ui::ISwiffHost* host = nullptr;
    ui::ISwiffRender* render = nullptr;
    std::string movie;
    float sx = 0, sy = 0, dt = 0;
    int w = 400, h = 300, displays = 0, legacy = 0;
    struct Mouse { int x,y,buttons; };
    std::vector<Mouse> mouse;
    std::vector<std::pair<int,int>> keys;
    std::vector<int> chars;
    void setSwiffHost(ui::ISwiffHost* v) override { host = v; calls.push_back("host"); }
    ui::ISwiffHost* getSwiffHost() override { return host; }
    void setRender(ui::ISwiffRender* v) override { render = v; calls.push_back("render"); }
    bool loadMovie(const char* v) override { movie = v; calls.push_back(movie); return false; }
    int getMovieWidth() override { calls.push_back("width"); return w; }
    int getMovieHeight() override { calls.push_back("height"); return h; }
    void setScale(float x, float y) override { sx=x; sy=y; calls.push_back("scale"); }
    void update(float v) override { dt=v; calls.push_back("movie-update"); }
    void display() override { ++displays; }
    void queueMouseState(int x,int y,int b) override { mouse.push_back({x,y,b}); }
    void notifyKeyState(int key,int down) override { keys.push_back({key,down}); }
    void notifyChar(int c) override { chars.push_back(c); }
    void legacyModeOn() override { ++legacy; }
    void legacyModeOff() override { --legacy; }
};
struct Host : ui::UnusedISwiffHost
{
    bool pending = false, flag28 = true;
    int pendingReads = 0;
    std::vector<int> events;
    bool getFlag7B8() override { ++pendingReads; return pending; }
    void setFlag28(bool v) override { flag28 = v; calls.push_back("flag28"); }
    int pushEvent(MenuEvent& e) override { events.push_back(e.type); return 0; }
    bool getFlagE81() override { return true; }
    void setFlagE81(bool) override {}
    void setFlagEC4(bool) override {}
    void setFlagEA8(bool) override {}
    bool getFlagEA8() override { return false; }
    void setRenderFlag(bool) override {}
    void getViewportSize(unsigned* w, unsigned* h) override { *w = 800; *h = 600; }
    void* getCursor(int) override { return reinterpret_cast<void*>(1); }
    int getBusy() override { return 0; }
};
struct Render : ui::UnusedISwiffRender
{
    bool succeeds = true;
    int starts = 0, ends = 0;
    int init() override { calls.push_back("render-init"); return 0; }
    int beginFrame() override { ++starts; return succeeds; }
    int endFrame() override { ++ends; return 0; }
};
struct Settings : UnusedIControlSettings
{
    int backupsDeleted = 0;
    bool apply() override { calls.push_back("apply"); return false; }
    void deleteControlMapBackups() override { ++backupsDeleted; calls.push_back("delete-backups"); }
};
struct Map : io::UnusedIControlMap
{
    std::string name = "fixture-map";
    const std::string& getName() const override { calls.push_back("map-name"); return name; }
};
struct Maps : io::UnusedIControlMapManager
{
    io::IControlMap* active = nullptr;
    int reads = 0;
    io::IControlMap* getActive() const override
    { ++const_cast<Maps*>(this)->reads; calls.push_back("active-map"); return active; }
};
struct Teams : UnusedIMenuTeamManager
{
    int inits = 0;
    bool init() override { ++inits; calls.push_back("teams"); return false; }
};
struct Keyboard : io::UnusedIKeyboardDevice
{
    bool pressed[256] = {}, released[256] = {};
    bool keyPressed(io::InputDeviceKeys k) const override { return pressed[static_cast<unsigned>(k)]; }
    bool keyReleased(io::InputDeviceKeys k) const override { return released[static_cast<unsigned>(k)]; }
};
struct Mouse : io::UnusedIAdvancedInputDevice
{
    int activations = 0, deactivations = 0;
    float x = 1.25f, y = -1.25f;
    bool down = true;
    bool activate() override { ++activations; calls.push_back("mouse-activate"); return false; }
    bool deActivate() override { ++deactivations; calls.push_back("mouse-deactivate"); return false; }
    float readAxis(io::InputDeviceAxes axis,bool scaled) const override
    { check(!scaled, "unscaled mouse axes"); return axis == io::IDAxis_0 ? x : y; }
    bool buttonDown(io::InputDeviceButtons b) const override
    { check(static_cast<unsigned>(b) == 1, "left mouse button"); return down; }
};
struct Devices : io::UnusedIInputDeviceManager
{
    Mouse mouse;
    Keyboard keyboard;
    bool hasMouse = true, hasKeyboard = true;
    int updates = 0, allActivated = 0;
    float dt = 0;
    io::IInputDevice* getInputDevice(io::InputDeviceFlags flag) const override
    {
        if (flag == io::IDFMouse) return hasMouse ? const_cast<Mouse*>(&mouse) : nullptr;
        check(flag == io::IDFKeyboard, "device identity");
        return hasKeyboard ? const_cast<Keyboard*>(&keyboard) : nullptr;
    }
    bool activateDevices(unsigned mask) override
    { check(mask == ~0u, "all devices activated"); ++allActivated; calls.push_back("activate-all"); return false; }
    void update(float v) override { ++updates; dt=v; calls.push_back("input-update"); }
};
struct Console : io::OldConsole
{
    int macros = 0, inputs = 0;
    void updateKeyMacros(const io::GameInput&) override { ++macros; }
    void updateGameInput(const io::GameInput&) override { ++inputs; }
};
struct Events : EventManager
{
    std::vector<unsigned> posted;
    unsigned postEvent(EventCategory category,unsigned id,void* data,float delay) override
    {
        check(static_cast<int>(category) == 10 && !data && delay == 0, "menu notification payload");
        posted.push_back(id); calls.push_back(id == 1 ? "enable" : "disable"); return 0;
    }
};
// Real ClassManager receives just the two rows selected from the production module list.
struct Rows : IClassServer
{
    std::vector<ClassRegInfo> rows;
    void addRef() override {}
    int getRef() override { return 1; }
    int release() override { return 1; }
    void* queryInterface(unsigned) const override { unexpected("Rows::queryInterface"); }
    void getClassList(std::vector<ClassRegInfo>& out) override { out = rows; }
    void getSingletonList(std::vector<SingletonRegInfo>&) override {}
};

int main()
{
    MenuLogicFixture::layout();
    Devices devices;
    Settings controls;
    Maps maps;
    Map map;
    Teams teams;
    Player player;
    Host host;
    Render render;
    Events events;
    ClassManager manager;
    BF2Engine engine(nullptr);
    BF2EngineSetup setup(&engine);
    BF2EngineFixture::setup(engine, setup);
    bf2Engine = &engine; classManager = &manager; eventManager = &events;
    io::inputDeviceManager = &devices; io::controlMapManager = &maps;
    g_controlSettings = &controls;
    IBase* singletons[] = {&player, &host, &render, &teams};
    const char* names[] = {"SwiffPlayer", "SwiffHost", "SwiffRender", "MenuTeamManager"};
    for (int i = 0; i < 4; ++i) manager.registerSingleton({names[i], &singletons[i], 0, 0, 4});
    ModuleGame module;
    std::vector<ClassRegInfo> rows;
    module.getClassList(rows);
    size_t end = 0;
    for (; end < rows.size() && rows[end].classId != CID_EndOfRoundLogic; ++end) {}
    check(end > 0 && end + 1 < rows.size(), "production end-of-round registration exists");
    check(rows[end - 1].classId == CID_BetweenRoundsLogic &&
          rows[end + 1].classId == CID_LocalProfileManager, "registration order");
    check(rows[end].name == "dice.hfe.EndOfRoundLogic" &&
          rows[end].create == &EndOfRoundLogic::create, "class name and factory identity");
    Rows selected;
    selected.rows = {rows[end - 1], rows[end]};
    manager.registerServer(&selected);
    runtimeDedicated = true; rows.clear(); module.getClassList(rows);
    for (const auto& row : rows)
        check(row.classId != CID_EndOfRoundLogic, "runtime dedicated registration excluded");
    runtimeDedicated = false;
    check(!EndOfRoundLogic::create(IID_IMenuLogic, &player), "aggregation refused");
    const int deletedBefore = controls.backupsDeleted;
    check(!EndOfRoundLogic::create(9999, nullptr) && controls.backupsDeleted == deletedBefore + 1,
          "unsupported IID releases and tears down");
    for (int missing = 0; missing < 3; ++missing)
    {
        IBase* saved = singletons[missing]; singletons[missing] = nullptr;
        auto logic = static_cast<IMenuLogic*>(manager.createInstance(CID_EndOfRoundLogic, IID_IMenuLogic, nullptr));
        const int stopped = swiffStops;
        check(!logic->init(), "singleton failure reported");
        check(events.posted.back() == 1, "failed init retains enable until teardown");
        check(logic->release() == 0 && swiffStops == stopped + 1 && events.posted.back() == 2,
              "partial initialization tears down once");
        singletons[missing] = saved;
    }
    auto logic = static_cast<IMenuLogic*>(manager.createInstance(CID_EndOfRoundLogic, IID_IMenuLogic, nullptr));
    check(logic && logic->getClassId() == CID_EndOfRoundLogic && logic->getRef() == 1, "factory result");
    check(MenuLogicFixture::empty(*static_cast<EndOfRoundLogic*>(logic)), "constructor state");
    check(logic->queryInterface(1) == logic && logic->queryInterface(IID_IMenuLogic) == logic &&
          !logic->queryInterface(3), "interface identity");
    logic->addRef(); check(logic->release() == 1, "reference ownership");
    maps.active = &map; maps.reads = 0; calls.clear();
    check(logic->init(), "movie initialized");
    check(calls == std::vector<std::string>{"swiff-start", "enable", "host", "active-map", "active-map",
          "map-name", "apply", "render-init", "render", "EndOfRound.swf", "width", "height", "scale",
          "mouse-deactivate"}, "movie setup order");
    check(maps.reads == 2 && player.sx == 2 && player.sy == 2, "fallback viewport and map reads");
    check(logic->getSwiffPlayer() == &player && logic->getSwiffHost() == &host &&
          logic->getSwiffRender() == &render, "borrowed collaborators");
    logic->onResize(2400, 1080);
    check(player.sx == 3.6f && player.sy == 3.6f, "landscape uses centered4:3 scale");
    logic->onResize(0, 0);
    check(player.sx == 3.6f && player.sy == 3.6f, "empty resize ignored");
    player.w = 0; logic->onResize(800, 600);
    check(player.sx == 3.6f, "empty movie dimensions rejected"); player.w = 400;
    logic->update(0.125); check(player.dt == 0.125f, "movie delta forwarded");
    render.succeeds = false; check(!logic->beginFrame(), "begin refusal");
    render.succeeds = true; check(logic->beginFrame(), "begin succeeds");
    check(MenuLogicFixture::frame(*static_cast<EndOfRoundLogic*>(logic)), "frame flag set");
    logic->display(); logic->endFrame();
    check(player.displays == 1 && render.ends == 1 &&
          !MenuLogicFixture::frame(*static_cast<EndOfRoundLogic*>(logic)), "frame completes");
    io::GameInput input = {};
    logic->onMouseMove(17, 29); logic->onMouseButtonDown(); logic->handleInput(input);
    check(player.mouse.back().x == 17 && player.mouse.back().y == 29 &&
          player.mouse.back().buttons == 1, "pointer and press forwarded");
    logic->onMouseButtonUp(); logic->handleInput(input);
    check(player.mouse.back().buttons == 0, "release forwarded");
    logic->onMouseDoubleClick(); check(player.legacy == 1, "double click forwarded");
    devices.keyboard.pressed[15] = true; devices.keyboard.pressed[30] = true;
    devices.keyboard.released[28] = true; translatedKey = 30; translationResult = 1; translatedChar = 0xE4;
    logic->handleInput(input);
    check(player.chars == std::vector<int>{0xE4} &&
          player.keys == std::vector<std::pair<int,int>>{{15,1},{28,0}}, "text and key transitions");
    devices.keyboard = Keyboard(); devices.hasKeyboard = false;
    check(!logic->handleInput(input), "missing keyboard declines input"); devices.hasKeyboard = true;
    devices.keyboard.pressed[1] = true;
    game = reinterpret_cast<IGame*>(1); host.pending = true; logic->handleInput(input);
    check(host.events.empty(), "pending request suppresses Escape cancellation");
    host.pending = false; logic->handleInput(input);
    check(host.events == std::vector<int>{15}, "Escape cancels through menu event15");
    game = nullptr; host.events.clear(); logic->handleInput(input);
    check(host.events.empty(), "Escape without live game does not cancel");
    const size_t posted = events.posted.size(); const int stops = swiffStops;
    logic->deactivate(); check(events.posted.size() == posted + 1 && swiffStops == stops + 1, "deactivation");
    check(logic->release() == 0 && events.posted.size() == posted + 1 && swiffStops == stops + 1,
          "destruction does not disable or unload twice");
    // The real delayed Swiff results event uses BetweenRoundsLogic. Direct launcher
    // deployments must suppress loading-screen setup but allow round-result teardown.
    game = nullptr;
    for (bool direct : {false, true})
    {
        if (direct) setenv("BF2_PORT_DIRECT_START", "1", 1);
        else unsetenv("BF2_PORT_DIRECT_START");
        if (direct)
        {
            module.handleEvent(static_cast<EventCategory>(10), 3, nullptr, nullptr);
            check(!menuLogic, "direct deployment still skips loading movie");
        }
        for (unsigned remove : {10u, 5u})
        {
            const int activated = devices.mouse.activations;
            const int deactivated = devices.mouse.deactivations;
            module.handleEvent(static_cast<EventCategory>(10), 9, nullptr, nullptr);
            check(menuLogic && menuLogic->getClassId() == CID_BetweenRoundsLogic &&
                  player.movie == "endOfRound.swf", "real enable event creates round-results movie");
            check(devices.mouse.deactivations == deactivated + 1 && cursorVisible && activeCursor,
                  "round results own the menu cursor and release gameplay mouse");
            menuLogic->onMouseMove(52, 61); menuLogic->onMouseButtonDown(); menuLogic->handleInput(input);
            check(player.mouse.back().x == 52 && player.mouse.back().y == 61 &&
                  player.mouse.back().buttons == 1, "round-results pointer remains operable");
            module.handleEvent(static_cast<EventCategory>(10), remove, nullptr, nullptr);
            check(!menuLogic && devices.mouse.activations == activated + 1 && !cursorVisible && !activeCursor,
                  "disable or cancel restores gameplay mouse and clears menu cursor");
        }
    }
    unsetenv("BF2_PORT_DIRECT_START");
    manager.unregisterServer(&selected);
    std::printf("PASS end-of-round: %u real-class lifecycle/registration/input checks\n", checks);
}
