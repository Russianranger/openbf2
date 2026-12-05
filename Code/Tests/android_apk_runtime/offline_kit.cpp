// Actual packaged Player, HUD cycling, ServerGameLogic selection and Kit assembly.
// The fixture supplies the imported object registry and post-init part ownership;
// it does not simulate a soldier spawn, firing, rendering, or network replication.
#define BF2_OFFLINE_MATCH_NO_MAIN
#include "offline_match.cpp"
#include "Game/Objects/Game/Kit.h"
#include "Game/Objects/ItemTemplate.h"
#include "Physics/ResponsePhysicsManager.h"
#include "Menu/HudKitSelection.h"
#include "Menu/BF2HudManager.h"
#include "Game/HudInformationLayer.h"
#include <cctype>
#include <fstream>

namespace dice { namespace hfe {
extern IBase* g_hudInformationLayer;
extern hud::BF2HudManager* hudManager;
namespace world { extern ResponsePhysicsManager* responsePhysicsManager; }
}}
namespace dice { namespace hfe { namespace hud {
struct HudKitSelectionFixture {
    static void display(HudKitSelection& selection,int team) { selection.m_selectedTeam=team; }
};
}}}
namespace {
struct StockContainer : world::ItemContainerTemplate {
    explicit StockContainer(const char* name) { setName(name); m_unlockLevel=1; }
};
struct StockKitTemplate : world::KitTemplate {
    StockKitTemplate(const char* name,const char* unlock) {
        setName(name); m_creationIndex=1;
        m_templateInfos.push_back(new TemplateInfo(unlock));
    }
};
struct WeaponTemplate : world::ItemTemplate {
    WeaponTemplate(const char* name,int index) { setName(name);m_itemIndex=index; }
};
struct Part : world::Item {
    explicit Part(const world::ItemTemplate* type):Item(type){}
    void* queryInterface(unsigned int id) const override {
        // IKitPart is used only as a marker by the assembly body under test.
        return id==world::IID_IKitPart ? const_cast<Part*>(this) : Item::queryInterface(id);
    }
};
struct StockTemplates : world::ObjectTemplateManager {
    std::map<std::string,world::IObjectTemplate*> all;
    static std::string lower(std::string s) { for(char& c:s)c=std::tolower(static_cast<unsigned char>(c));return s; }
    void insert(world::IObjectTemplate* value) { all[lower(value->getName())]=value; }
    world::IObjectTemplate* getTemplate(const std::string& n) const override {
        auto p=all.find(lower(n));return p==all.end()?nullptr:p->second;
    }
};
struct KitAssembly : world::Kit {
    world::IObject *baseRifle,*baseGrenade,*g3,*m67;
    KitAssembly(const world::KitTemplate* type,StockContainer* unlock,
                const char* rifle,const char* grenade):Kit(type) {
        auto* binType=new StockContainer("fixture recycle bin");
        m_recycleBin=binType->createObject();addChild(m_recycleBin);
        auto* container=unlock->createObject();addChild(container);
        baseRifle=new Part(new WeaponTemplate(rifle,3));
        baseGrenade=new Part(new WeaponTemplate(grenade,4));
        g3=new Part(new WeaponTemplate("usrif_G3A3",3));
        m67=new Part(new WeaponTemplate("ushgr_m67",4));
        addChild(baseRifle);addChild(baseGrenade);container->addChild(g3);container->addChild(m67);
        m_partOwners[baseRifle]=nullptr;m_partOwners[baseGrenade]=nullptr;
        m_partOwners[g3]=container;m_partOwners[m67]=container;
        m_itemContainers[container]={baseRifle,baseGrenade};
    }
    void deploy(int selected) { m_chosenUnlockLevel=selected; updateUnlockStatus(); }
    void verify(bool unlocked) {
        check(baseRifle->getParent()==(unlocked?m_recycleBin:this));
        check(baseGrenade->getParent()==(unlocked?m_recycleBin:this));
        check(g3->getParent()==(unlocked?this:m_recycleBin));
        check(m67->getParent()==(unlocked?this:m_recycleBin));
        check(g3->getTemplate()->getName()=="usrif_G3A3");
    }
};
struct KitInformation : HudInformationLayer {
    int refreshes=0;
    void updateKits(int) override { ++refreshes; }
};
struct KitHud : hud::BF2HudManager {
    int help=0;
    int getMode() override { return 0; }
    void disableVOHelpMessage(int id) override { check(id==61);++help; }
};
static std::vector<int> snapshotFile(const char* path) {
    std::ifstream input(path);check(bool(input));
    std::vector<int> result;int item;
    while(input>>item)result.push_back(item);
    check(input.eof());career::Snapshot decoded;
    check(career::decode(result.data(),result.size(),decoded));return result;
}
static void badgeRetained(int id) {
    career::Snapshot snapshot;check(career::read(snapshot));
    bool found=false;for(const auto& award:snapshot.awards)if(award.id==id)found=true;
    check(found);
}
}
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);check(argc==2||argc==5);
    char expected[PATH_MAX];check(realpath(argv[1],expected));
    provenance("_ZN4dice3hfe6Player10isUnlockedEiii",expected);
    provenance("_ZN4dice3hfe5world3Kit18updateUnlockStatusEv",expected);
    provenance("_ZN4dice3hfe3hud15HudKitSelection11cycleUnlockEi",expected);
    table.ExceptionCheck=pending;table.ExceptionClear=clear;table.DeleteLocalRef=drop;
    table.GetObjectClass=type;table.GetMethodID=method;table.CallObjectMethodV=objectCall;
    table.CallBooleanMethodV=boolCall;table.GetArrayLength=length;table.GetIntArrayRegion=region;
    table.GetStringUTFChars=chars;table.ReleaseStringUTFChars=releaseChars;
    Py_NoSiteFlag=1;Py_Initialize();new BF2Engine(nullptr);setDedicated(true);
    g_system=new System;settings=new SettingsRepostitory;eventManager=new Events;
    classManager->registerServer(new world::ObjectModule);
    world::objectManager=new world::ObjectManager;world::playerManager=new world::PlayerManager;
    world::responsePhysicsManager=new world::ResponsePhysicsManager;
    auto* templates=new StockTemplates;world::objectTemplateManager=templates;
    gameEventRegistry=new GameEventRegistry;game=new Server;io::networkManager=new io::NetworkManager;
    world::scoreManager=reinterpret_cast<IBase*>(new world::ScoreManager);SingletonServer::init();
    auto* logic=new ServerGameLogic;gameLogic=logic;
    auto* hud=new KitHud;hudManager=hud;
    auto* information=new KitInformation;g_hudInformationLayer=information;
    auto* player=new LocalPlayer;world::playerManager->setLocalHumanPlayer(player);
    auto* us=new StockKitTemplate("US_Assault","UnlockUSAssault");
    auto* mec=new StockKitTemplate("MEC_Assault","UnlockMECAssault");
    auto* usUnlock=new StockContainer("UnlockUSAssault");auto* mecUnlock=new StockContainer("UnlockMECAssault");
    templates->insert(us);templates->insert(mec);templates->insert(usUnlock);templates->insert(mecUnlock);
    logic->setKit(1,1,"MEC_Assault","");logic->setKit(2,1,"US_Assault","");
    hud::HudKitSelection selection;
    setenv("BF2_PORT_LOCAL_COOP","1",1);
    const auto beforePurchase=argc==5?snapshotFile(argv[2]):std::vector<int>{1,500,7,2,1,2,1,0,0};
    const auto afterPurchase=argc==5?snapshotFile(argv[3]):std::vector<int>{1,500,7,2,1,2,0,1,0,22};
    const int expectedBadge=argc==5?std::atoi(argv[4]):0;
    if(argc==5) {
        check(expectedBadge>0);
        check(beforePurchase[6]==1&&beforePurchase[7]==0);
        check(afterPurchase[6]==0&&afterPurchase[7]==1&&afterPurchase[9]==22);
        check(beforePurchase[1]==afterPurchase[1]&&beforePurchase[5]==afterPurchase[5]);
    }
    values=beforePurchase;career::invalidate();check(apply()==1);
    if(expectedBadge)badgeRetained(expectedBadge);
    for(int team=1;team<=2;++team) {
        player->team=team;hud::HudKitSelectionFixture::display(selection,team);
        check(!player->isUnlocked(1,team,1));selection.cycleUnlock(1);
        check(player->getChosenUnlockLevel(1,team)==0);
    }
    values=afterPurchase;career::invalidate();check(apply()==1);
    if(expectedBadge)badgeRetained(expectedBadge);
    for(int team=1;team<=2;++team) {
        player->team=team;hud::HudKitSelectionFixture::display(selection,team);
        check(player->isUnlocked(1,team,1)&&!player->isUnlocked(1,team,2));
        auto* kit=new KitAssembly(team==1?mec:us,team==1?mecUnlock:usUnlock,
            team==1?"RURIF_GP30":"USRIF_M203",team==1?"RURGL_GP30":"USRGL_M203");
        kit->deploy(player->getChosenUnlockLevel(1,team));kit->verify(false);
        selection.cycleUnlock(1);check(player->getChosenUnlockLevel(1,team)==1);
        kit->deploy(player->getChosenUnlockLevel(1,team));kit->verify(true);
        // The next tier is not owned: the real HUD cycles back to the authored base kit.
        selection.cycleUnlock(1);check(player->getChosenUnlockLevel(1,team)==0);
        kit->deploy(player->getChosenUnlockLevel(1,team));kit->verify(false);
        selection.cycleUnlock(1);kit->deploy(player->getChosenUnlockLevel(1,team));kit->verify(true);
        world::playerManager->setLocalHumanPlayer(nullptr);selection.cycleUnlock(1);
        world::playerManager->setLocalHumanPlayer(player);
        // New kit object consumes the retained per-team chosen level on redeployment.
        auto* again=new KitAssembly(team==1?mec:us,team==1?mecUnlock:usUnlock,
            team==1?"RURIF_GP30":"USRIF_M203",team==1?"RURGL_GP30":"USRGL_M203");
        again->deploy(player->getChosenUnlockLevel(1,team));again->verify(true);
    }
    check(information->refreshes==8);check(hud->help==6);
    std::printf("PASS %d actual ARM64 entitlement/HUD/base-G3 assembly/redeployment checks\n",checks);
    std::fflush(stdout);_Exit(0);
}
