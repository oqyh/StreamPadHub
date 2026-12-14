// Run only against this project's own trusted VoiceMeeter build.
#define WIN32_LEAN_AND_MEAN
#define SP_HOST
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../SDK/StreamPad.h"
#include "../src/vm_commands.h"
static const char *field(const void *ctx,const char *name){
    if(ctx)return (const char*)ctx;
    return !strcmp(name,"off")?VM_OFF_EXAMPLE:VM_ON_EXAMPLE;
}
int main(void){
    wchar_t path[MAX_PATH];
    DWORD n=GetFullPathNameW(L"release\\VoiceMeeter\\StreamPadPlugin.dll",MAX_PATH,path,NULL);
    assert(n&&n<MAX_PATH);
    for(int i=0;i<25;i++){
        HMODULE h=LoadLibraryExW(path,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        assert(h);
        StreamPadHandler fn=(StreamPadHandler)GetProcAddress(h,"StreamPadPlugin");
        StreamPadEvent e={0};
        e.abi=1;e.size=sizeof(e);e.event=SP_LOAD;
        assert(fn&&!fn(&e));
        e.event=SP_VALIDATE;e.action="toggle";e.value=field;assert(!fn(&e));
        e.context="invalid";assert(fn(&e)&&e.message[0]);
        e.event=SP_IDLE;assert(!fn(&e));
        e.event=SP_UNLOAD;assert(!fn(&e));assert(FreeLibrary(h));
    }
    puts("25 DLL load, validate and unload cycles passed.");
    return 0;
}
