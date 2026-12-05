// Exact packaged engine boundary regression. Real JNI reader, Player unlock maps,
// kit eligibility, ServerGameLogic setter, score rank and local MedalEvent dispatch.
// Java responses, local-player flags, template registry and event sinks are fixtures.
#define BF2_OFFLINE_BFHQ_NO_MAIN 1
#include "offline_bfhq.cpp"
#undef BF2_OFFLINE_BFHQ_NO_MAIN
#include "Game/Main/BF2Engine.h"
#include "Game/GameServer/GameServer.h"
#include "Game/GameLogic/ServerGameLogic.h"
#include "Game/GameLogic/Player.h"
#include "Game/GameLogic/ScoreSystem/ScoreManager.h"
#include "Game/Objects/Game/KitTemplate.h"
#include "Game/Objects/ItemContainerTemplate.h"
#include "Game/SingletonServer.h"
#include "Game/Common/GameEvent.h"
#include "Core/Modules.h"
#include "Core/EventManager.h"
#include "Core/System.h"
#include "Core/SettingsRepostitory.h"
#include "Scene/Object/ObjectManager.h"
#include "Scene/Object/PlayerManager.h"
#include "Scene/Object/PlayerScoreData.h"
#include "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "IO/Network/NetworkManager.h"
#include <dlfcn.h>
#include <limits.h>
#include <unistd.h>
extern "C" {
struct _object; typedef _object PyObject;
void Py_Initialize(); extern int Py_NoSiteFlag;
PyObject* Py_BuildValue(const char*, ...);
long PyInt_AsLong(PyObject*);
int PyTuple_Size(PyObject*);
void PyErr_Print();
}
namespace dice { namespace hfe {
namespace python {
PyObject* offline_applyCareer(PyObject*, PyObject*);
PyObject* offline_careerState(PyObject*, PyObject*);
PyObject* sgl_sendMedalEvent(PyObject*, PyObject*);
}
namespace world { extern IBase* scoreManager; }
} }
struct Events : EventManager {
    int unlocks=0, medals=0, who=-1, medal=0, level=0;
    unsigned int postEvent(EventCategory category,unsigned int id,void* data,float) override {
        if (static_cast<int>(category)==2 && id==31) ++unlocks;
        if (static_cast<int>(category)==2 && id==39) {
            ++medals; auto* payload=static_cast<int*>(data);
            who=payload[0]; medal=payload[1]; level=payload[2];
        }
        return 0;
    }
};
struct Server : GameServer {
    int unlockEvents=0;
    void sendGameEventToAllPlaying(GameEvent* e) override { delete e; }
    void sendGameEventToAllConnected(GameEvent* e) override { delete e; }
    void sendGameEventIfConnected(unsigned int, GameEvent* e) override { ++unlockEvents; delete e; }
};
struct LocalPlayer : Player {
    bool remote=false, ai=false;
    int team=2;
    LocalPlayer():Player(-1,nullptr){}
    int getId() const override { return 7; }
    int getTeam() const override { return team; }
    bool getIsRemote() const override { return remote; }
    bool getIsAIPlayer() const override { return ai; }
    void updateClientSettings() override {}
};
struct Container : world::ItemContainerTemplate {
    Container(){m_unlockLevel=1;}
    void level(int value){m_unlockLevel=value;}
};
struct KitTemplate : world::KitTemplate {
    KitTemplate(){m_creationIndex=1;m_templateInfos.push_back(new TemplateInfo("unlock"));}
};
struct Templates : world::ObjectTemplateManager {
    Container container;
    bool present=true;
    world::IObjectTemplate* getTemplate(const std::string& n) const override {
        return present && n=="unlock" ? const_cast<Container*>(&container) : nullptr;
    }
};
struct Logic : ServerGameLogic {
    KitTemplate kit;
    world::IObjectTemplate* getKitTemplate(int,int) override { return &kit; }
};
static long apply(int id=7) {
    auto* result=python::offline_applyCareer(nullptr,Py_BuildValue("(i)",id));
    if (!result) PyErr_Print();
    check(result!=nullptr); return PyInt_AsLong(result);
}
static void provenance(const char* symbol,const char* expected) {
    Dl_info info{};char actual[PATH_MAX];auto* p=dlsym(RTLD_DEFAULT,symbol);
    check(p && dladdr(p,&info) && info.dli_fname && realpath(info.dli_fname,actual) && !std::strcmp(actual,expected));
    std::printf("ORIGIN %s %s\n",symbol,actual);
}
#ifndef BF2_OFFLINE_MATCH_NO_MAIN
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    check(argc==2);char expected[PATH_MAX];check(realpath(argv[1],expected));
    provenance("_ZN4dice3hfe6python19offline_applyCareerEP7_objectS3_",expected);
    provenance("_ZN4dice3hfe6python19offline_careerStateEP7_objectS3_",expected);
    provenance("_ZN4dice3hfe10MedalEventC1ENS0_5world5MedalEii",expected);
    provenance("_ZN4dice3bf213offlineCareer4readERNS1_8SnapshotE",expected);
    table.ExceptionCheck=pending;table.ExceptionClear=clear;table.DeleteLocalRef=drop;
    table.GetObjectClass=type;table.GetMethodID=method;table.CallObjectMethodV=objectCall;
    table.CallBooleanMethodV=boolCall;table.GetArrayLength=length;table.GetIntArrayRegion=region;
    table.GetStringUTFChars=chars;table.ReleaseStringUTFChars=releaseChars;
    Py_NoSiteFlag=1;Py_Initialize();
    auto* engine=new BF2Engine(nullptr);(void)engine;
    setDedicated(true);
    g_system=new System;settings=new SettingsRepostitory;
    auto* events=new Events;eventManager=events;
    classManager->registerServer(new world::ObjectModule);
    world::objectManager=new world::ObjectManager;
    world::playerManager=new world::PlayerManager;
    auto* templates=new Templates;world::objectTemplateManager=templates;
    gameEventRegistry=new GameEventRegistry;
    auto* server=new Server;game=server;
    io::networkManager=new io::NetworkManager;
    world::scoreManager=reinterpret_cast<IBase*>(new world::ScoreManager);
    SingletonServer::init();
    auto* logic=new Logic;gameLogic=logic;
    auto* player=new LocalPlayer;world::playerManager->setLocalHumanPlayer(player);
    // Engine services above use the real registry; the profile boundary below
    // supplies an explicit local/offline ProfileManager instead of lazily
    // constructing the online login service in this headless fixture.
    auto* registry=new Registry;classManager=registry;
    values={1,500,7,2,1,2,0,1,1,22,1031119,1,1700000000};career::invalidate();
    unsetenv("BF2_PORT_LOCAL_COOP");unsetenv("BF2_PORT_OFFLINE_MATCH");
    check(apply()==0 && events->unlocks==0);
    setenv("BF2_PORT_LOCAL_COOP","1",1);
    auto* state=python::offline_careerState(nullptr,nullptr);
    check(state && PyTuple_Size(state)==3);
    check(apply()==1 && events->unlocks==1 && server->unlockEvents==1);
    check(player->getUnlocks()[0][1]==1 && player->getUnlocks()[1][1]==1);
    check(player->getUnlocks()[0][0]==0 && player->getScoreData()->m_rank==2);
    check(player->isUnlocked(1,1,1) && player->isUnlocked(1,2,1));
    check(!player->isUnlocked(1,1,2));
    templates->container.level(0);check(!player->isUnlocked(1,1,1));templates->container.level(1);
    check(apply()==1 && events->unlocks==1 && server->unlockEvents==1);
    check(apply(8)==0);
    player->remote=true;check(apply()==0);player->remote=false;
    player->ai=true;check(apply()==0);player->ai=false;
    player->team=0;check(apply()==0);player->team=2;
    enabled=false;career::invalidate();check(apply()==0);enabled=true;
    setenv("BF2_PORT_CAREER_DISABLED","1",1);check(apply()==0);unsetenv("BF2_PORT_CAREER_DISABLED");
    values[9]=88;career::invalidate();check(apply()==0);values[9]=22;career::invalidate();
    auto* medal=python::sgl_sendMedalEvent(nullptr,Py_BuildValue("(iii)",7,1031119,1));
    check(medal && events->medals==1 && events->who==7 && events->medal==1031119 && events->level==1);
    world::playerManager->setLocalHumanPlayer(static_cast<world::IPlayer*>(nullptr));
    python::sgl_sendMedalEvent(nullptr,Py_BuildValue("(iii)",7,1031119,1));
    check(events->medals==1);
    std::printf("PASS %d exact-engine JNI, entitlement, real kit content gate, rank and local HUD medal checks\n",checks);
    std::fflush(stdout);_Exit(0);
}
#endif
