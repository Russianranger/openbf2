// [TEMP] Narrow observers for the verbatim Python-host method. No replacement
// implementation of that method, world simulation, Python interpreter or ABI claim.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int checks;
static void check(bool value, const char* label)
{
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::abort(); }
}
struct PyObject { std::string value; bool valid = true; int refs = 0; } none;
static PyObject* Py_None = &none;
#define Py_INCREF(object) (++(object)->refs)
template<class T> bool py_arg(PyObject* args, int index, T& out)
{ check(index == 0, "argument index"); if (!args->valid) return true; out = args->value; return false; }
struct TicketHistory {
    struct Ticket {
        std::string string0, string4;
        int dword8, dwordC, dword10;
        struct Team { std::string text; int value; } pair[2];
    };
    std::vector<Ticket> tickets;
};
static std::string trace;
struct EndOfRoundInfo {
    std::string data;
    int delay;
    void setData(const std::string& value) { data = value; }
    void setDelay(int value) { delay = value; }
    unsigned getNetBufferSize() { return data.size(); }
    const void* getNetBuffer() { return data.data(); }
};
namespace world {
struct ScoreManager {
    struct TeamScore { int m_tickets; } teams[2] = {{42}, {0}};
    int getVictoryType() { return 2; }
    int getWinner() { return 1; }
    TeamScore* getTeamScore(unsigned team) { check(team == 1 || team == 2, "team index"); return &teams[team - 1]; }
} scores;
void* scoreManager = &scores;
}
struct GameServer {
    std::string sent;
    int sends = 0;
    std::string getCurrentMapName() { return "gulf_of_oman"; }
    int getCurrentMapMaxPlayers() { return 64; }
    void sendDataBlockToAll(int id, const void* data, unsigned size, bool reliable)
    { check(id == 8 && reliable, "reliable end-round block8"); sent.assign(static_cast<const char*>(data), size); ++sends; trace += 'B'; }
} server;
GameServer* game = &server;
struct Logic {
    TicketHistory history;
    std::string getTeamName(int team) { return team == 1 ? "MEC" : "US"; }
    TicketHistory& getTicketHistory() { return history; }
} logic;
Logic* gameLogic = &logic;
struct Settings { int m_endOfRoundDelay = 13; } settings;
Settings* serverSettings = &settings;
namespace ui {
struct ISwiffHost {
    std::string data;
    float delay = 0;
    int calls = 0;
    bool setEndOfRoundInfo(const std::string& value, float seconds)
    { data = value; delay = seconds; ++calls; trace += 'L'; return true; }
} host;
}
struct Classes {
    int calls = 0;
    void* getSingleton(const std::string& name)
    { check(name == "SwiffHost", "lookup real host name"); ++calls; return &ui::host; }
} classes;
Classes* classManager = &classes;
static bool runtimeDedicated;
bool isDedicated() { return runtimeDedicated; }

#include "hosted_eor_actual.inc"

int main()
{
    PyObject args;
    args.valid = false;
    check(gl_sendEndOfRoundData(nullptr, &args) == nullptr && server.sends == 0 &&
          logic.history.tickets.empty() && classes.calls == 0, "invalid Python argument has no side effects");
    args.valid = true;
    for (bool dedicated : {false, true, false})
    {
        runtimeDedicated = dedicated;
        args.value = dedicated ? "\\winner\\1\\tickets1\\42" : "\\winner\\2\\np0\\Offline Player";
        const int localCalls = ui::host.calls, lookups = classes.calls, sends = server.sends;
        const auto histories = logic.history.tickets.size();
        trace.clear();
        check(gl_sendEndOfRoundData(nullptr, &args) == Py_None, "Python result preserved");
        check(server.sends == sends + 1 && server.sent == args.value, "unchanged remote payload");
        check(logic.history.tickets.size() == histories + 1, "one history record per round");
        const auto& ticket = logic.history.tickets.back();
        check(ticket.string0 == "gulf_of_oman" && ticket.string4 == "$gamemode_fixme" &&
              ticket.dword8 == 64 && ticket.dwordC == 2 && ticket.dword10 == 1 &&
              ticket.pair[0].text == "MEC" && ticket.pair[0].value == 42 &&
              ticket.pair[1].text == "US" && ticket.pair[1].value == 0, "authored round history unchanged");
        const bool expectedLocal = !DEDICATED && !dedicated;
        check(ui::host.calls == localCalls + expectedLocal && classes.calls == lookups + expectedLocal,
              "host delivery only in runtime client mode");
        check(trace == (expectedLocal ? "BL" : "B"), "broadcast precedes one local delivery");
        if (expectedLocal)
            check(ui::host.data == args.value && ui::host.delay == 13.0f, "same data and delay reach local menu");
    }
    check(none.refs == 3, "Python result refcount");
    std::printf("PASS hosted end-round DEDICATED=%d: %d checks\n", DEDICATED, checks);
}
