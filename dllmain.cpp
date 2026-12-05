// Initialize outside DllMain's loader lock: console and diagnostic workers
// must be able to start without waiting under the loader lock.
#include <Windows.h>

void InitHooks();
void RemoveHooks();
void AbandonWorkersOnProcessExit() noexcept;
extern bool g_pluginHooksRemoved;
namespace {HANDLE initialization=nullptr;
DWORD WINAPI InitializePlugin(void*){InitHooks();return 0;}}

// Optional explicit shutdown, called BEFORE FreeLibrary and outside DllMain.
// As with RemoveHooks, the caller must first quiesce game detours. A false result
// means a hook/worker could not stop; keep the module loaded.
extern "C" __declspec(dllexport) BOOL WINAPI ShutdownSoWPlugin(){
    if(initialization){if(WaitForSingleObject(initialization,INFINITE)!=WAIT_OBJECT_0)return FALSE;
        CloseHandle(initialization);initialization=nullptr;}
    RemoveHooks();return g_pluginHooksRemoved?TRUE:FALSE;
}
BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID reserved){
    (void)reserved;
    if(reason==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(module);
        initialization=CreateThread(nullptr,0,&InitializePlugin,nullptr,0,nullptr);
        return initialization?TRUE:FALSE;
    }
    if(reason==DLL_PROCESS_DETACH && reserved)AbandonWorkersOnProcessExit();
    // Process termination tears down threads itself. Never wait or run
    // hook teardown under the loader lock. Explicit unload uses the export above.
    return TRUE;
}
