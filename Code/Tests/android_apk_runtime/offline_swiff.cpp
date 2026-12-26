// Actual packaged AS namespace registration and callbacks, loaded with a tiny
// synthetic SWF. Java responses and imported catalogue/localization are explicit
// boundaries; there is no renderer display or claim of a full stock movie run.
#define main offline_bfhq_fixture_not_run
#include "offline_bfhq.cpp"
#undef main
#include "Game/LocalProfileManager.h"
#include "External/gameswf/gameswf_action.h"
#include "External/gameswf/gameswf_impl.h"
#include "External/base/tu_file.h"
#define private public
#include "External/gameswf/SwiffPlayer/SwiffPlayer.h"
#undef private
#include <dlfcn.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <ucontext.h>
namespace dice { namespace hfe { namespace geom {
IBase* createSwiffRender(unsigned int,IBase*);
}}}
namespace dice { namespace hfe {
struct LocalProfileFixture {
    static void select(LocalProfileManager& manager,LocalProfile* soldier) { manager.m_currentProfile=soldier; }
};
}}
namespace {
void fault(int,siginfo_t*,void* context) {
    auto* c=static_cast<ucontext_t*>(context);
    for(auto pc:{c->uc_mcontext.pc,c->uc_mcontext.regs[30]}) {
        Dl_info info{};dladdr(reinterpret_cast<void*>(pc),&info);
        std::fprintf(stderr,"FAULT %s + 0x%lx %s\n",info.dli_fname?info.dli_fname:"?",
            static_cast<unsigned long>(pc-reinterpret_cast<uintptr_t>(info.dli_fbase)),info.dli_sname?info.dli_sname:"?");
    }
    std::fprintf(stderr,"x0=%lx x1=%lx x2=%lx x3=%lx\n",c->uc_mcontext.regs[0],c->uc_mcontext.regs[1],c->uc_mcontext.regs[2],c->uc_mcontext.regs[3]);
    _Exit(99);
}
const char* moviePath;
const char* pluginPath;
void origin(void*,const char*);
tu_file* openMovie(const char*) { return new tu_file(moviePath,"rb"); }
struct MovieRegistry : Registry {
    LocalProfileManager local;
    IBase* getSingleton(const std::string& key) override {
        if(key=="LocalProfileManager")return &local;
        return Registry::getSingleton(key);
    }
};
struct MovieHost : Host {
    bool getLocalizedString(std::wstring& out,const std::string&) override { out.clear();return true; }
    std::string getRankName(int id) override { return "BFHQ_RANK_"+std::to_string(id); }
};
gameswf::movie* rootMovie;
gameswf::as_value member(const gameswf::as_value& object,const char* key) {
    gameswf::as_value value;check(object.to_object()!=nullptr);
    check(object.to_object()->get_member(tu_stringi(key),&value));return value;
}
gameswf::as_value element(const gameswf::as_value& object,int index) {
    const auto key=std::to_string(index);return member(object,key.c_str());
}
gameswf::as_value invoke(const char* space,const char* method,std::vector<gameswf::as_value> args={}) {
    gameswf::as_value global(gameswf::get_global_object());
    auto dice=member(global,"dice");
    auto ns=std::strcmp(space,"General")==0?member(dice,"General"):member(member(dice,"bf2"),space);
    auto callable=member(ns,method);check(callable.to_c_function()!=nullptr);
    origin(reinterpret_cast<void*>(callable.to_c_function()),pluginPath);
    gameswf::as_environment environment;environment.set_target(rootMovie);
    for(auto i=args.rbegin();i!=args.rend();++i)environment.push_val(*i);
    gameswf::as_value result;
    gameswf::fn_call call(&result,ns.to_object(),&environment,args.size(),environment.get_top_index());
    std::printf("CALL %s.%s %s\n",space,method,args.empty()?"":args[0].to_string());
    callable.to_c_function()(call);
    std::printf("RETURN %s.%s type=%d\n",space,method,result.get_type());return result;
}
gameswf::as_value list(const char* name,int start=0,int count=-1) {
    return invoke("General","getListEntries",{gameswf::as_value(name),gameswf::as_value(start),gameswf::as_value(count)});
}
int count(const gameswf::as_value& result) { return member(element(result,0),"totalCount").to_number(); }
void origin(void* address,const char* expected) {
    Dl_info info{};char actual[PATH_MAX],want[PATH_MAX];
    check(realpath(expected,want)&&dladdr(address,&info)&&realpath(info.dli_fname,actual));
    check(!std::strcmp(actual,want));
}
}
int main(int argc,char** argv) {
    struct sigaction handler{};handler.sa_sigaction=fault;handler.sa_flags=SA_SIGINFO;
    sigaction(SIGSEGV,&handler,nullptr);sigaction(SIGABRT,&handler,nullptr);
    std::setvbuf(stdout,nullptr,_IONBF,0);check(argc==3||argc==4);moviePath=argv[1];pluginPath=argv[2];
    values[10]=1031119;
    table.ExceptionCheck=pending;table.ExceptionClear=clear;table.DeleteLocalRef=drop;
    table.GetObjectClass=type;table.GetMethodID=method;table.CallObjectMethodV=objectCall;
    table.CallBooleanMethodV=boolCall;table.GetArrayLength=length;table.GetIntArrayRegion=region;
    table.GetStringUTFChars=chars;table.ReleaseStringUTFChars=releaseChars;
    auto* registry=new MovieRegistry;classManager=registry;
    void* plugin=dlopen(argv[2],RTLD_NOW|RTLD_GLOBAL);check(plugin);
    const std::string libraryDir=std::string(argv[2]).substr(0,std::string(argv[2]).find_last_of('/')+1);
    origin(reinterpret_cast<void*>(&career::read),(libraryDir+"libmain.so").c_str());
    origin(reinterpret_cast<void*>(&geom::createSwiffRender),(libraryDir+"libRendDX9.so").c_str());
    auto** manager=static_cast<void**>(dlsym(plugin,"_ZN4dice3hfe12classManagerE"));check(manager);*manager=registry;
    auto* player=new ui::SwiffPlayer;
    player->setRender(reinterpret_cast<ui::ISwiffRender*>(geom::createSwiffRender(1,nullptr)));
    gameswf::register_file_opener_callback(openMovie);
    check(player->loadMovie("fixture.swf"));
    std::puts("loaded synthetic SWF");
    rootMovie=static_cast<gameswf::movie_interface*>(player->movie_instance)->get_root_movie();
    std::puts("obtained movie root");
    auto* host=new MovieHost;player->setSwiffHost(reinterpret_cast<ui::ISwiffHost*>(host));
    static_cast<IPlayerAwards*>(host->getPlayerAwards())->addAward(0,1031119,1,0,"bf2");
    auto global=gameswf::as_value(gameswf::get_global_object());
    auto profile=member(member(member(global,"dice"),"bf2"),"Profile");
    origin(reinterpret_cast<void*>(member(profile,"getLoginStatus").to_c_function()),argv[2]);
    std::puts("resolved actual Profile callback");
    career::Snapshot beforeRank;check(career::read(beforeRank));
    std::printf("provider before rank: %zu awards, name=%s\n",beforeRank.awards.size(),beforeRank.name.c_str());
    check(invoke("Profile","getLoginStatus").to_number()==0);
    LocalProfile soldier{};LocalProfileFixture::select(registry->local,&soldier);
    check(invoke("Profile","getLoginStatus").to_number()==2);
    if(argc==4) {
        check(!std::strcmp(argv[3],"regression"));
        // Minimal reproducer: the old ARM64 packed record damages an allocation
        // which is reused on the purchase-triggered provider refresh.
        check(count(list("playerStats 2"))==4);
        check(invoke("PlayerStats","unlock",{gameswf::as_value(22)}).to_bool());
        check(invoke("PlayerStats","getNumUnlockableItems").to_number()==1);
        std::printf("PASS %d focused stats/purchase/cache-refresh checks\n",checks);
        std::fflush(stdout);_Exit(0);
    }

    {
        check(invoke("Profile","getCurrentRankId").to_number()==3);
        check(invoke("Profile","getCurrentRankString").to_object()!=nullptr);
        check(invoke("Profile","getNextRankString").to_object()!=nullptr);
        const double progress=invoke("Profile","getRankProgress").to_number();
        check(progress>=0.0&&progress<=1.0);
        check(invoke("PlayerStats","getNextPromotionRank",{gameswf::as_value(3)}).to_number()==4);
        check(invoke("PlayerStats","getRankNotification").to_number()==0);
    }
    career::Snapshot debug;check(career::read(debug));
    std::printf("provider snapshot after rank: %zu awards, %zu unlocks, name=%s\n",debug.awards.size(),debug.unlocks.size(),debug.name.c_str());
    check(invoke("Profile","getStatPlayerName").to_tu_string()==name);
    check(invoke("PlayerStats","getNumUnlockableItems").to_number()==2);
    auto profiles=list("profileSelection");check(count(profiles)==1);
    check(member(element(element(profiles,1),0),"nick").to_tu_string()==name);
    check(invoke("PlayerStats","getKitAccuracy").to_number()==0);
    check(invoke("PlayerStats","getOpponentName").to_tu_string()=="-");
    check(invoke("PlayerStats","getVictimName").to_tu_string()=="-");
    check(invoke("PlayerStats","getOpponentRankId").to_number()==-1);
    check(invoke("PlayerStats","getVictimRankId").to_number()==-1);
    auto choices=list("uweapons");check(count(choices)==6);
    auto first=element(element(choices,1),0);
    check(member(first,"id").to_tu_string()=="base_1");check(member(first,"wid").to_number()==22);
    check(count(list("uweapons",2,1))==6);
    check(member(list("uweapons",2,1),"length").to_number()==2);
    {
        auto stats=list("playerStats 2");check(count(stats)==4);
        check(element(element(stats,1),2).to_tu_string()=="17");
        check(element(element(stats,2),2).to_tu_string()=="9");
        auto score=list("playerStats 0");check(count(score)==2);
        check(element(element(score,1),2).to_tu_string()=="800");
        check(element(element(score,2),2).to_tu_string()=="3");
        check(element(element(stats,3),2).to_tu_string()=="5.67");
        check(element(element(stats,4),2).to_tu_string()=="3.00");
        check(count(list("playerStats 7"))==0);
        for(int kind=0;kind<4;++kind) {
            check(invoke("PlayerStats","getFavouriteId",{gameswf::as_value(kind)}).to_tu_string()==(kind<3?"-1":""));
            check(invoke("PlayerStats","getFavouriteTime",{gameswf::as_value(kind)}).to_tu_string()=="-");
            check(invoke("PlayerStats","getFavouriteName",{gameswf::as_value(kind)}).to_object()!=nullptr);
        }
    }
    {
        values[0]=2;
        values.insert(values.end(),{2,5,8,2,3661,9,7,0,15});
        career::invalidate();
        auto guns=list("playerStats 7");check(count(guns)==2);
        auto pistol=element(guns,1),knife=element(guns,2);
        check(member(element(pistol,0),"id").to_number()==5 && member(element(knife,0),"id").to_number()==9);
        check(element(pistol,2).to_tu_string()=="8" && element(pistol,3).to_tu_string()=="2");
        check(element(pistol,4).to_tu_string()=="-" && element(pistol,5).to_tu_string()=="4.00");
        check(element(pistol,6).to_tu_string()=="1:01:01" && element(knife,5).to_tu_string()=="-");
        auto favourite=list("playerStats 14");check(count(favourite)==1);
        check(element(element(favourite,1),1).to_tu_string()=="weapon_5");
        check(invoke("PlayerStats","getFavouriteId",{gameswf::as_value(2)}).to_tu_string()=="5");
        check(invoke("PlayerStats","getFavouriteTime",{gameswf::as_value(2)}).to_tu_string()=="1:01:01");
        check(invoke("PlayerStats","getFavouriteName",{gameswf::as_value(2)}).to_object()!=nullptr);
    }
    check(count(list("ranklist"))==0);
    auto badges=list("badges");check(count(badges)==1);
    auto badge=element(element(badges,1),0);
    check(member(badge,"id").to_tu_string()=="1031119_1");
    check(member(badge,"level").to_number()==1);check(member(badge,"type").to_number()==1);
    auto latest=list("latestAwards");check(count(latest)==1);
    check(member(element(element(latest,1),0),"id").to_tu_string()=="1031119_1");
    check(invoke("PlayerStats","unlock",{gameswf::as_value(22)}).to_bool());
    check(purchaseCalls==1&&invoke("PlayerStats","getNumUnlockableItems").to_number()==1);
    check(count(list("uweapons"))==5);
    for(int n=0;n<8;++n) {
        check(count(list("playerStats 2"))==4);
        career::invalidate();
        check(invoke("PlayerStats","getNumUnlockableItems").to_number()==1);
    }
    check(!invoke("PlayerStats","unlock",{gameswf::as_value(22)}).to_bool());
    check(!invoke("PlayerStats","unlock",{gameswf::as_value(88)}).to_bool());
    invoke("Logic","setStorageString",{gameswf::as_value("loginStatus"),gameswf::as_value("1")});
    std::printf("storage loginStatus=%s\n",host->getStorageString("loginStatus","").c_str());
    check(host->getStorageString("loginStatus","")=="2");
    gameswf::as_value rootStatus;check(rootMovie->get_member("loginStatus",&rootStatus));
    check(rootStatus.to_number()==2);
    const int callsBeforeDisable=purchaseCalls;
    setenv("BF2_PORT_CAREER_DISABLED","1",1);
    check(invoke("Profile","getLoginStatus").to_number()==1);
    check(!career::active()&&!career::selectUnlock(33));
    check(purchaseCalls==callsBeforeDisable);unsetenv("BF2_PORT_CAREER_DISABLED");
    enabled=false;check(invoke("Profile","getLoginStatus").to_number()==1);
    LocalProfileFixture::select(registry->local,nullptr);check(invoke("Profile","getLoginStatus").to_number()==0);
    std::printf("PASS %d actual packaged SWF graph, login, profile, stats, chooser and purchase checks\n",checks);
    std::fflush(stdout);_Exit(0);
}
