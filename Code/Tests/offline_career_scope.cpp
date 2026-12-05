// Uses the production scope selector; no Android/JNI service is needed.
#define BF2_OFFLINE_CAREER_TEST 1
#include "../BF2/Game/OfflineCareerMatch.h"
#include <cassert>
#include <initializer_list>
int main() {
    namespace scope=dice::hfe::offline_career_match;
    unsetenv("BF2_PORT_LOCAL_COOP");unsetenv("BF2_PORT_OFFLINE_MATCH");
    assert(!scope::enabled());
    for (const char* valid:{"sp1","sp2","sp3","SP1"}) {
        scope::selectMenuMode(valid,true);assert(scope::enabled());
        assert(!getenv("BF2_PORT_CAREER_DISABLED"));
    }
    for (const char* mode:{"","s","sp","sp0","sp4","sp1extra","gpm_cq","gpm_coop"}) {
        setenv("BF2_PORT_LOCAL_COOP","1",1);
        scope::selectMenuMode(mode,true);
        assert(!scope::enabled() && !getenv("BF2_PORT_LOCAL_COOP"));
        assert(!std::strcmp(getenv("BF2_PORT_CAREER_DISABLED"),"1"));
    }
    scope::selectMenuMode("sp1",false);assert(!scope::enabled());
    setenv("BF2_PORT_LOCAL_COOP","1",1);assert(scope::enabled());
    scope::selectMenuMode("",false);assert(!scope::enabled());
}
