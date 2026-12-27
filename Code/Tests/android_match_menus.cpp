// [CHOSEN, not recovered] Named Android actions through the packaged BF2 HUD filter.
// Only the game world, local player and screen transitions are observed boundaries.
#include "Core/EventManager.h"
#include "Game/MapInfo.h"
#include "Game/IGame.h"
#include "Game/IGameLogic.h"
#include "Game/GameLogic/SquadManager/ISquadManager.h"
#include "Game/Objects/IPlayer.h"
#include "Scene/Object/PlayerManager.h"
#include "Menu/HudRadio.h"
#include "IO/Input/PlayerInput.h"
#include "IO/Input/GameInput.h"
#include "PortShim/AndroidActionState.h"
#include <cstdio>
#include <cstdlib>
#define private public
#include "Menu/BF2HudManager.h"
#undef private
[[noreturn]] static void actionUnsupported(const char* name) {
    std::fprintf(stderr, "Unexpected match menu callback %s\n", name); std::abort();
}
#include "hud_action_observers.h"
namespace dice { namespace hfe {
extern hud::BF2HudManager* hudManager;
extern IGame* game;
extern IGameLogic* gameLogic;
} }
namespace androidcontrols {
void applySample(const Sample&, dice::hfe::io::PlayerInput&, dice::hfe::io::GameInput&);
}
using namespace dice::hfe;
using namespace dice::hfe::hud;
using namespace androidcontrols;
struct Player : world::ActionPlayerBoundary {
    bool alive=true, leader=false;
    int getId() const override { return 1; }
    int getTeam() const override { return 2; }
    int getSquadId() const override { return 1; }
    int getKit() const override { return 0; }
    bool getIsCommander() const override { return false; }
    bool getIsSquadLeader() const override { return leader; }
    bool getIsAlive() const override { return alive; }
};
struct Players : world::PlayerManager {
    Player local;
    world::IPlayer* getLocalHumanPlayer() override { return &local; }
};
struct Match : ActionGameBoundary {
    bool isPlayingDemo() override { return false; }
    bool radioMessage(TargetChannel,const std::string&,world::IPlayer*,unsigned int,bool,bool) override { actionUnsupported("radio"); }
    void sendGameEvent(unsigned int,GameEvent*) override { actionUnsupported("event"); }
};
struct Logic : ActionLogicBoundary {
    int status=1;
    int getGameStatus() override { return status; }
    bool isServer() const override { return false; }
    bool selectSpawnGroup(world::IPlayer*,int group) override { return group==0; }
};
struct Hud : BF2HudManager {
    int mode=0;
    bool isChatActive() override {return false;}
    bool isSquadRenameActive() override {return false;}
    bool isSquadCreateActive() override {return false;}
    int getMode() override {return mode;}
    void setMode(int next,bool) override {mode=next;}
    bool closeChat() override {return false;}
    bool isOrderMode() override {return false;}
    bool isCommanderShown() override {return false;}
    bool isPlayerAlive(world::IPlayer*) override {return false;}
    void resetRadio(HudRadio*) override {}
    void disableVOHelpMessage(int) override {}
    void setDone(bool) override {}
};
int main() {
    EventManager events; eventManager=&events;
    Players players; world::playerManager=&players;
    Match match; game=&match;
    Logic logic; gameLogic=&logic;
    auto* hud=new Hud; hudManager=hud;
    auto* radios=new HudRadio[5];
    hud->m_field108=&radios[0]; hud->m_field10c=&radios[1];
    hud->m_field110=&radios[2]; hud->m_field114=&radios[3]; hud->m_field118=&radios[4];
    hud->m_field0bf=false; hud->m_field248=true;
    ActionState state;
    int checks=0;
    auto toggle=[&](Action action,int expected){
        state.context(1,players.local.alive ? 1 : 0,0,hud->mode!=0,false,false,true);
        state.input(action,true);state.input(action,false);
        io::PlayerInput player{};io::GameInput input{};
        applySample(state.sample(),player,input);
        hud->filterGameInput(input);
        if(hud->mode!=expected) {
            std::fprintf(stderr,"Expected HUD mode %d, got %d\n",expected,hud->mode); std::exit(1);
        }
        ++checks;
    };
    for(bool alive : {true,false}) {
        players.local.alive=alive;
        toggle(Spawn,1);toggle(Spawn,0);
        players.local.leader=false;toggle(Squad,18);toggle(Squad,0);
        players.local.leader=true;toggle(Squad,17);toggle(Spawn,1);toggle(Squad,17);toggle(Squad,0);
    }
    std::printf("Packaged HUD menu transitions passed %d checks\n",checks);
}
