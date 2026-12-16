#pragma once
#include <mfapi.h>
#include <mfidl.h>
static int cameraSources(void){
    static const GUID type={0xc60ac5fe,0x252a,0x478f,{0xa0,0xef,0xbc,0x8f,0xa5,0xf7,0xca,0xd3}};
    static const GUID video={0x8ac3587a,0x4ae7,0x42d8,{0x99,0xe0,0x0a,0x60,0x13,0xee,0xf9,0x0f}};
    HMODULE platform=LoadLibraryExW(L"mfplat.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE mf=LoadLibraryExW(L"mf.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    int found=-1;
    if(platform&&mf){
        HRESULT (WINAPI *startup)(ULONG,DWORD)=(void*)GetProcAddress(platform,"MFStartup");
        HRESULT (WINAPI *stop)(void)=(void*)GetProcAddress(platform,"MFShutdown");
        HRESULT (WINAPI *create)(IMFAttributes**,UINT32)=(void*)GetProcAddress(platform,"MFCreateAttributes");
        HRESULT (WINAPI *list)(IMFAttributes*,IMFActivate***,UINT32*)=(void*)GetProcAddress(mf,"MFEnumDeviceSources");
        if(startup&&stop&&create&&list&&SUCCEEDED(startup(MF_VERSION,MFSTARTUP_LITE))){
            IMFAttributes *attrs=NULL;IMFActivate **devices=NULL;UINT32 count=0;
            if(SUCCEEDED(create(&attrs,1))&&attrs&&SUCCEEDED(IMFAttributes_SetGUID(attrs,&type,&video))&&
               SUCCEEDED(list(attrs,&devices,&count)))found=count>0;
            if(devices){
                for(UINT32 i=0;i<count;i++)if(devices[i])IMFActivate_Release(devices[i]);
                CoTaskMemFree(devices);
            }
            if(attrs)IMFAttributes_Release(attrs);
            stop();
        }
    }
    if(mf)FreeLibrary(mf);
    if(platform)FreeLibrary(platform);
    return found;
}
static int cameraProbe(void){
    HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    if(FAILED(hr))return -1;
    int available=cameraSources();
    if(available!=0){
        HWND w=NULL;
        EnumWindows(findDiscordWindow,(LPARAM)&w);
        CallButton b={0};
        if(w&&!IsIconic(w)&&findCallButton(w,VIDEO_SWITCH,&b)>=0){
            if(b.disabled)available=0;
            IUIAutomationElement_Release(b.el);
        }
    }
    CoUninitialize();
    return available;
}
