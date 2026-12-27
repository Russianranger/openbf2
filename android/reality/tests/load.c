// Run on Android ARM64 against the extracted APK, without game data or a server.
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *load(const char *lib) {
    void *handle = dlopen(lib, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "%s: %s\n", lib, dlerror());
        exit(1);
    }
    return handle;
}

static void *symbol(void *handle, const char *name) {
    void *fn = dlsym(handle, name);
    if (!fn) {
        fprintf(stderr, "Missing %s\n", name);
        exit(2);
    }
    return fn;
}

int main(void) {
    symbol(load("libSDL3.so"), "SDL_Init");
    symbol(load("libopenal.so"), "alGetError");
    void *py = load("libdice_py27.so");
    const char *(*version)(void) = symbol(py, "Py_GetVersion");
    if (strncmp(version(), "2.7.", 4)) return 3;
    void *client = load("libbf2_client_pr.so");
    symbol(client, "main");
    symbol(client, "Java_io_github_sami16kazah_openbf2_GameActivity_nativeSetGameDir");
    symbol(client, "Java_io_github_sami16kazah_openbf2_GameActivity_nativePlayerStates");
    void *(*openPlugin)(const char *) = symbol(client, "_Z11LoadLibraryPKc");
    void *ai = openPlugin(".\\pr_ai.so");
    if (!ai) return 5;
    symbol(ai, "initDll");
    symbol(ai, "deinitDll");
    if (dlsym(ai, "_ZN4dice3hfe12classManagerE")) return 6;
    if (dlopen("libaidll.so", RTLD_NOLOAD | RTLD_NOW) ||
        dlopen("libmain.so", RTLD_NOLOAD | RTLD_NOW) ||
        dlopen("libdice_py.so", RTLD_NOLOAD | RTLD_NOW)) return 4;
    printf("PR client + JNI, AI, SDL and audio resolved, Python %s. BF2 images absent.\n", version());
    return 0;
}
