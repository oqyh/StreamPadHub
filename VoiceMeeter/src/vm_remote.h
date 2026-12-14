#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlwapi.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <stdint.h>

/* All Remote API calls run on Stream Pad's serialized device worker. The SDK DLL
   ships with VoiceMeeter. Connect only when a board contains a toggle. */
typedef LONG (WINAPI *VmCall)(void);
typedef LONG (WINAPI *VmGet)(char *,float *);
typedef LONG (WINAPI *VmSet)(char *);
static struct {
    HMODULE dll;
    VmCall login,logout,dirty;
    VmGet get;
    VmSet set;
    int logged;
    ULONGLONG retryAfter;
} vm;
static const wchar_t uninstallKey[]=L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VB:Voicemeeter {17359A74-1236-5467}";
static HMODULE findRemote(void){
    const DWORD views[]={RRF_SUBKEY_WOW6432KEY,RRF_SUBKEY_WOW6464KEY};
    for(size_t i=0;i<2;i++){
        wchar_t path[2048];DWORD bytes=sizeof(path);
        if(RegGetValueW(HKEY_LOCAL_MACHINE,uninstallKey,L"UninstallString",RRF_RT_REG_SZ|views[i],NULL,path,&bytes)!=ERROR_SUCCESS)continue;
        wchar_t *dir=path;
        if(*dir==L'"'){++dir;wchar_t *end=wcschr(dir,L'"');if(!end)continue;*end=0;}
        wchar_t *slash=wcsrchr(dir,L'\\');
        if(!slash||PathIsRelativeW(dir)||(size_t)(slash-path)+24>=ARRAYSIZE(path))continue;
        wcscpy(slash+1,L"VoicemeeterRemote64.dll");
        HMODULE h=LoadLibraryExW(dir,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(h)return h;
    }
    return NULL;
}
static void disconnect(void){
    if(vm.logged)vm.logout();
    vm.logged=0;
    if(vm.dll)FreeLibrary(vm.dll);
    vm.dll=NULL;
}
static void vmShutdown(void){
    disconnect();memset(&vm,0,sizeof(vm));
}
static int connectVm(ULONGLONG now){
    if(vm.logged)return 1;
    if(now<vm.retryAfter)return 0;
    vm.retryAfter=now+2000;
    vm.dll=findRemote();if(!vm.dll)return 0;
    vm.login=(VmCall)GetProcAddress(vm.dll,"VBVMR_Login");
    vm.logout=(VmCall)GetProcAddress(vm.dll,"VBVMR_Logout");
    vm.dirty=(VmCall)GetProcAddress(vm.dll,"VBVMR_IsParametersDirty");
    vm.get=(VmGet)GetProcAddress(vm.dll,"VBVMR_GetParameterFloat");
    vm.set=(VmSet)GetProcAddress(vm.dll,"VBVMR_SetParameters");
    if(!vm.login||!vm.logout||!vm.dirty||!vm.get||!vm.set){disconnect();return 0;}
    LONG result=vm.login();
    if(result<0){disconnect();return 0;}
    vm.logged=1;
    return 1;
}
static int pollVm(ULONGLONG now){
    if(!connectVm(now))return -1;
    LONG dirty=vm.dirty();
    if(dirty==-2)return -1; /* Keep the client while the mixer is closed. */
    if(dirty<0){disconnect();vm.retryAfter=now+1500;return -1;}
    return (int)dirty;
}
static int readValue(const char *name,float *actual){
    return vm.get((char *)name,actual)==0;
}

static int writeValues(const char *script){
    return vm.set((char *)script)==0;
}
static uint64_t vmTime(void){
    return GetTickCount64();
}
