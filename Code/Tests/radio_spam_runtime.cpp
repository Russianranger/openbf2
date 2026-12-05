// [TEMP] [CHOSEN, not recovered] Typed lifetime/transport observers.
// Exact production submission, relay accounting, getIsThisASpam and update come from radio_actual.cpp.
#include "radio_observers.h"
namespace { int checks=0; double clockTime=100; }
[[noreturn]] void unexpected(const char* name) { std::fprintf(stderr,"FAIL %s\n",name); std::abort(); }
static void check(bool ok,const char* name) { ++checks; if(!ok) unexpected(name); }
namespace dice { namespace hfe {
IGameLogic* gameLogic=nullptr;
EventManager* eventManager=nullptr;
ServerInfo* serverInfo=nullptr;
EventManager::EventManager() {}
EventManager::~EventManager() {}
ServerInfoBlock::ServerInfoBlock() : radioSpamInterval(6),radioMaxSpamFlagCount(4),radioBlockedDuration(30) {}
ServerInfo::ServerInfo() {}
ServerInfo::~ServerInfo() {}
MapInfo::MapInfo() {}
Game::Game() {}
Game::~Game() {}
GameServer::GameServer() {}
GameServer::~GameServer() {}
GameLogic::GameLogic() {}
GameLogic::~GameLogic() {}
VoiceMessages* GameLogic::getVoiceMessages() const { return m_voiceMessages; }
VoiceMessages::VoiceMessages(const std::string&,const std::string&,const std::string&) {}
VoiceMessages::~VoiceMessages() {}
bool VoiceMessages::namesToIds(int* messageId,int*,int*,const std::string& name,const std::string&,const std::string&)
{ if(name!="roger_that") return false; *messageId=9; return true; }
Player::Player(int id,world::CPersistentExplosionEffectManager*) {
    m_playerId=id; m_isAI=false; m_isCommander=false; m_isInsideCP=false; m_checkVoip=false;
    m_verifyTeamPending=false; m_verifyTeamSendCount=3; resetSpamFilter();
}
Player::~Player() {}
namespace WorldPref { double getWorldTime() { return clockTime; } }
namespace io {
INetworkable::INetworkable() {}
INetworkable::~INetworkable() {}
NetworkableBase::NetworkableBase() {}
NetworkableBase::~NetworkableBase() {}
}
namespace world {
IPlayer::IPlayer() {}
IPlayer::~IPlayer() {}
PlayerManager* playerManager=nullptr;
PlayerManager::PlayerManager() {}
PlayerManager::~PlayerManager() {}
CPersistentExplosionEffectManager* explosionEffectManager=nullptr;
CPersistentExplosionEffectManager::CPersistentExplosionEffectManager() {}
CPersistentExplosionEffectManager::~CPersistentExplosionEffectManager() {}
void CPersistentExplosionEffectManager::handleObject(IPlayer*) {}
void CPersistentExplosionEffectManager::updateExplosionEffects(float) { unexpected("local effects"); }
}
} }
struct Speaker : Player {
    explicit Speaker(int id) : Player(id,nullptr) {}
    int getId() const override { return m_playerId; }
    int getTeam() const override { return 1; }
    bool getIsCommander() const override { return m_isCommander; }
    bool getIsAIPlayer() const override { return m_isAI; }
    bool getIsAlive() const override { return true; }
};
struct Players : world::PlayerManager {
    Speaker* host; Speaker* bot;
    world::IPlayer* getLocalHumanPlayer() override { return nullptr; }
    world::IPlayer* getPlayerFromId(int id) override {
        if(id==host->getId()) return host;
        return id==bot->getId()?bot:nullptr;
    }
};
struct Events : EventManager {
    std::vector<RadioMessageReceivedEvent*> queued;
    unsigned int postEvent(EventCategory category,EventNode* node,float delay) override {
        check(category==ECNetwork && node->getType()==13 && delay==0,"actual radio event envelope");
        queued.push_back(static_cast<RadioMessageReceivedEvent*>(node)); return 1;
    }
};
struct Relay : GameServer::IEventWrapper {
    int id; int channel;
    explicit Relay(RadioMessageReceivedEvent* event) : id(event->m_connectionId),channel(event->m_channel) {}
    int getSenderId() override { return id; }
    int getChannel() override { return channel; }
    int getFlags() override { return 0; }
    void sendMessage(ServerConnection*) override { unexpected("network delivery"); }
};
int main() {
    ServerInfo config; serverInfo=&config;
    RadioLogic logic; VoiceMessages voices("","",""); logic.m_voiceMessages=&voices; gameLogic=&logic;
    Events events; eventManager=&events;
    Speaker host(255),bot(254); bot.m_isAI=true;
    Players players; players.host=&host; players.bot=&bot; world::playerManager=&players;
    world::CPersistentExplosionEffectManager effects; world::explosionEffectManager=&effects;
    GameServer server;
    auto relay=[&] {
        check(!events.queued.empty(),"submission queues event");
        auto* event=events.queued.front(); events.queued.erase(events.queued.begin());
        Relay wrapper(event); server.playerMessageEvent(wrapper); delete event;
    };
    // Local human is charged at submission, never again by the server relay.
    for(int i=1;i<=4;++i) {
        server.radioMessage(TCTeam,"roger_that",&host,0,false,false);
        check(host.getRadioSpamFlagCount()==i,"host submission counts once"); relay();
        check(host.getRadioSpamFlagCount()==i,"host relay does not count twice");
    }
    auto before=events.queued.size();
    server.radioMessage(TCTeam,"roger_that",&host,0,false,false);
    check(events.queued.size()==before && host.getRadioSpamFlagCount()==4,"host blocked at limit");
    clockTime=129.999; host.update(0); check(host.getRadioSpamFlagCount()==4,"before block expiry");
    clockTime=130; host.update(0); check(host.getRadioSpamFlagCount()==0,"at block expiry");
    // Bots are checked at submission, and charged at relay; the host is untouched.
    clockTime=200;
    for(int i=1;i<=4;++i) {
        server.radioMessageFromPlayer(TCTeam,"roger_that",254,0,false,false);
        check(bot.getRadioSpamFlagCount()==i-1,"bot submission defers charge");
        check(events.queued.back()->m_connectionId==254 && events.queued.back()->m_senderId==254,
              "bot event retains bot identity"); relay();
        check(bot.getRadioSpamFlagCount()==i && host.getRadioSpamFlagCount()==0,"bot relay counts once");
    }
    before=events.queued.size();
    server.radioMessageFromPlayer(TCTeam,"roger_that",254,0,false,false);
    check(events.queued.size()==before && bot.getRadioSpamBlockedFlagCount()>0,"blocked bot is not queued");
    bot.resetSpamFilter();
    server.radioMessageFromPlayer(TCTeam,"unknown",254,0,false,false);
    check(events.queued.size()==before && bot.getRadioSpamFlagCount()==0,"unknown radio has no accounting");
    server.radioMessageFromPlayer(TCTeam,"roger_that",123,0,false,false);
    check(events.queued.size()==before,"missing player has no event");
    host.resetSpamFilter(); clockTime=300; host.getIsThisASpam(true);
    clockTime=305.999; host.update(0); check(host.getRadioSpamFlagCount()==1,"interval retained");
    clockTime=306; host.update(0); check(host.getRadioSpamFlagCount()==0,"interval equality resets");
    config.m_block.radioSpamInterval=0; clockTime=400; host.getIsThisASpam(true); host.update(0);
    check(host.getRadioSpamFlagCount()==1,"same clock does not reset");
    clockTime=std::nextafter(400.0,401.0); host.update(0);
    check(host.getRadioSpamFlagCount()==(DEDICATED?1:0),"image-specific clock precision");
    host.resetSpamFilter(); config.m_block.radioSpamInterval=10000000;
    host.setRadioSpamFlagCount(1); host.setRadioSpamFilterFlagTimer(0.5f); clockTime=10000000;
    host.update(0); check(host.getRadioSpamFlagCount()==1,"subtract before interval comparison");
    config.m_block.radioSpamInterval=6; config.m_block.radioBlockedDuration=31;
    host.resetSpamFilter(); host.m_isCommander=true; clockTime=500;
    for(int i=0;i<8;++i) check(!host.getIsThisASpam(true),"commander double allowance");
    check(host.getIsThisASpam(true),"commander limit");
    clockTime=514.999; host.update(0); check(host.getRadioSpamFlagCount()==8,"commander block retained");
    clockTime=515; host.update(0); check(host.getRadioSpamFlagCount()==0,"odd commander duration truncates");
    check(events.queued.empty(),"no undelivered fixture messages");
    std::printf("PASS %d checks: host/bot radio, block and expiry boundaries\n",checks);
}
