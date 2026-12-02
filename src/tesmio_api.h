// TesmioLoader API 4 declarations used by this plugin.
#pragma once

#include <stddef.h>

#define TSM_API_VERSION 4u

extern "C" {

struct TsmHost
{
    unsigned apiVersion;
    unsigned structSize;
    void* exeModule;
    unsigned char* exeBase;
    size_t exeSize;
    void* engineModule;
    const char* baseDir;
    const char* pluginDir;
    void (*log)(const char* format, ...);
    void** (*findIatSlot)(void* module, const char* dll, const char* function);
    int (*patchIat)(void* module, const char* dll, const char* function,
                    void* detour, void** original, const char* label);
    int (*installInlineHook)(void* target, void* detour, void** trampoline,
                             const unsigned char* expected, size_t stolen,
                             const char* label);
    unsigned char* (*allocNear)(unsigned char* anchor, size_t size);
    int (*readablePtr)(const void* pointer, size_t size);
    long (*faultFilter)(const char* label, void* exceptionPointers);
    int (*configInt)(const char* iniName, const char* section,
                     const char* key, int fallback);
    int (*configString)(const char* iniName, const char* section,
                        const char* key, char* out, int outSize,
                        const char* fallback);
    int (*provide)(const char* service, unsigned version, const void* api);
    const void* (*consume)(const char* service, unsigned version);
    const char* vfsRoot;
};

struct TsmPluginInfo
{
    const char* name;
    const char* version;
};

}

