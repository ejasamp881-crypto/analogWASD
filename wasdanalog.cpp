// wasdanalog - ditulis ulang dari libwasdanalog32.so
// Analog jalan dibuat seperti WASD: tiap sumbu hanya -127, 0, atau 127
#include <stdint.h>
#include <dlfcn.h>
#include <android/log.h>
#define EXPORT extern "C" __attribute__((visibility("default")))
#define LOG(...) __android_log_print(4, "wasdanalog", __VA_ARGS__)

struct ModInfo { char guid[48], name[48], version[24], author[48]; uint16_t v[4]; };
static ModInfo info = { "net.sugushytam.wasdanalog", "wasdanalog", "1.0", "SugusHytam", {1,0,0,0} };
class IAML { public:
    virtual const char* GetCurrentGame();
    virtual const char* GetConfigPath();
    virtual bool      HasMod(const char*);
    virtual bool      HasModOfVersion(const char*, const char*);
    virtual uintptr_t GetLib(const char*);
    virtual uintptr_t GetSym(void*, const char*);
    virtual bool      Hook(void* target, void* repl, void** orig);
};

typedef int16_t (*PadFn)(void*);
static PadFn oWalkLR, oWalkUD;

// axis = sumbu yang dihitung, other = sumbu satunya
static int16_t snapAxis(int axis, int other) {
    int a = axis < 0 ? -axis : axis;
    int b = other < 0 ? -other : other;
    if (a < 32 || a * 100 < b * 41) return 0;   // deadzone, lalu batas arah diagonal
    return axis > 0 ? 127 : -127;
}
static int16_t hWalkLR(void* pad) {
    int lr = oWalkLR(pad), ud = oWalkUD(pad);
    return snapAxis(lr, ud);
}
static int16_t hWalkUD(void* pad) {
    int ud = oWalkUD(pad), lr = oWalkLR(pad);
    return snapAxis(ud, lr);
}

EXPORT ModInfo* __GetModInfo() { return &info; }

EXPORT void OnModLoad() {
    void* lib = dlopen("libAML.so", RTLD_NOW);
    if (!lib) return;
    void* (*getIf)(const char*) = (void* (*)(const char*))dlsym(lib, "GetInterface");
    IAML* aml = getIf ? (IAML*)getIf("AMLInterface") : 0;
    if (!aml) return;
    void* game = dlopen("libGTASA.so", RTLD_NOW);
    if (!game) { LOG("libGTASA.so not found"); return; }
    void* lr = dlsym(game, "_ZN4CPad19GetPedWalkLeftRightEv");
    void* ud = dlsym(game, "_ZN4CPad16GetPedWalkUpDownEv");
    if (!lr || !ud) { LOG("symbol missing"); return; }
    aml->Hook(lr, (void*)&hWalkLR, (void**)&oWalkLR);
    aml->Hook(ud, (void*)&hWalkUD, (void**)&oWalkUD);
    LOG("wasdanalog loaded");
}
