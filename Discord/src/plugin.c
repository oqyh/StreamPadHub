// Trigger shortcuts explicitly configured by the Windows user in Discord.
#define OFFLINE_PLUGIN
#define IMMEDIATE_ACTIONS
#include "../../Shared/Runtime.h"
static unsigned refreshMs(Job *j){(void)j;return 0;}
static const char *check(Job *j){
    if(IS("channel")||IS("voice"))
        return digits(j->target)&&digits(j->value)?NULL:"Enter numeric server and channel IDs.";
    if(IS("open"))return NULL;
    return j->mode[0]=='F'&&range(j->mode+1,13,24)?NULL:"Choose a key from F13 to F24.";
}
static WORD held;
static int heldSlot;
static ULONGLONG until;
static int watching;
static int key(WORD vk,int up){
    INPUT k={0};k.type=INPUT_KEYBOARD;k.ki.wVk=vk;k.ki.dwFlags=up?KEYEVENTF_KEYUP:0;
    return SendInput(1,&k,sizeof(k))==1;
}
static void release(void){if(held&&key(held,1))held=0;}
static void shutdownService(void){AcquireSRWLockExclusive(&lock);release();until=0;ReleaseSRWLockExclusive(&lock);}
static DWORD WINAPI watchdog(void *arg){
    for(;;){
        Sleep(40);AcquireSRWLockExclusive(&lock);
        if(GetTickCount64()>=until)release();
        if(!held){watching=0;ReleaseSRWLockExclusive(&lock);break;}
        ReleaseSRWLockExclusive(&lock);
    }
    FreeLibraryAndExitThread((HMODULE)arg,0);return 0;
}
static int immediate(Job *j,unsigned event){
    if(IS("channel")||IS("voice")||IS("open"))return -1;
    int hold=IS("talk")||IS("silence");
    WORD vk=(WORD)(VK_F1+atoi(j->mode+1)-1);
    AcquireSRWLockExclusive(&lock);
    int ok=1;
    if(event==SP_STATE){
        if(held&&j->slot==heldSlot)note(j,"Held");
    }else if(event==SP_HOLD){
        if(hold&&held&&j->slot==heldSlot)release();
        note(j,"Released");
    }else if(!hold){
        if(held==vk)ok=0;
        else{
            INPUT pair[2]={0};
            pair[0].type=pair[1].type=INPUT_KEYBOARD;pair[0].ki.wVk=pair[1].ki.wVk=vk;
            pair[1].ki.dwFlags=KEYEVENTF_KEYUP;
            UINT sent=SendInput(2,pair,sizeof(INPUT));ok=sent==2;
            if(sent==1)key(vk,1);
        }
        note(j,"Shortcut sent");
    }else{
        if(held&&(held!=vk||heldSlot!=j->slot))release();
        if(!watching){
            HMODULE self=NULL;HANDLE t=NULL;
            if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&held,&self)){
                t=CreateThread(NULL,0,watchdog,self,0,NULL);if(!t)FreeLibrary(self);
            }
            if(t){CloseHandle(t);watching=1;}
        }
        until=GetTickCount64()+1400;
        ok=watching&&(held?held==vk:key(vk,0));
        if(ok){held=vk;heldSlot=j->slot;note(j,"Held");}
    }
    ReleaseSRWLockExclusive(&lock);
    if(!ok)note(j,"Shortcut blocked");
    return !ok;
}
static void run(Job *j){
    char link[128]="discord://-/channels/@me";
    if(!IS("open"))snprintf(link,sizeof(link),"discord://-/channels/%s/%s",j->target,j->value);
    note(j,browser(link)?"Opened":"Check Discord");
}
