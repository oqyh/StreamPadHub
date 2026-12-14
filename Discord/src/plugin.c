// GoldKingZ Discord controls. Custom keys stay local. Voice RPC is opt-in.
#define MEMBER_PANEL
#define IMMEDIATE_ACTIONS
#include "../../Shared/Runtime.h"
#include <tlhelp32.h>
#include "Keys.h"
#include "Room.h"
static unsigned refreshMs(Job *j){return IS("desk-room")?1600:0;}
static int localKey(Job *j){
    return IS("mute")||IS("deafen")||IS("talk")||IS("silence")||IS("camera")||IS("share")||IS("disconnect")||IS("overlay");
}
static int validChord(const char *s,int keys[5]){
    int n=decodeChord(s,keys);
    if(!n||keys[n-1]==VK_F12)return 0;
    int ctrl=0,alt=0;
    for(int i=0;i<n-1;i++){ctrl|=keys[i]==VK_CONTROL;alt|=keys[i]==VK_MENU;if(keys[i]==VK_LWIN)return 0;}
    if(ctrl&&alt&&keys[n-1]==VK_DELETE)return 0;
    if(!(ctrl||alt||(keys[n-1]>=VK_NUMPAD0&&keys[n-1]<=VK_F24)))return 0;
    return n;
}
static const char *check(Job *j){
    if(j->panel&&(IS("desk-room")||IS("desk-voice")||IS("desk-channels")))return NULL;
    if(IS("channel")||IS("voice"))return snow(j->target)&&snow(j->value)?NULL:"Enter numeric server and channel IDs.";
    if(IS("open")||IS("connect")||IS("moderator"))return NULL;
    if(IS("memberVolume")||IS("memberMute")||IS("memberDisconnect"))
        return j->panel&&digits(j->value)&&strtoull(j->value,NULL,10)<=2047999999ULL?NULL:"Select a member in Room Control.";
    int keys[5];if(localKey(j))return !*j->mode||validChord(j->mode,keys)?NULL:"Record a Discord keybind under Hotkeys.";
    return "Unknown Discord action.";
}
static int runningDiscord(void){
    HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(h==INVALID_HANDLE_VALUE)return 0;
    PROCESSENTRY32W p={.dwSize=sizeof(p)};int found=0;
    if(Process32FirstW(h,&p))do{
        if(!_wcsicmp(p.szExeFile,L"Discord.exe")||!_wcsicmp(p.szExeFile,L"DiscordCanary.exe")||!_wcsicmp(p.szExeFile,L"DiscordPTB.exe")){found=1;break;}
    }while(Process32NextW(h,&p));
    CloseHandle(h);return found;
}
static unsigned heldCount;
static int heldKeys[5],heldSlot,watching;
static ULONGLONG until;
static INPUT stroke(int vk,int up){
    INPUT in={0};in.type=INPUT_KEYBOARD;in.ki.wVk=(WORD)vk;
    in.ki.wScan=(WORD)MapVirtualKeyW(vk,MAPVK_VK_TO_VSC);
    if(up)in.ki.dwFlags=KEYEVENTF_KEYUP;
    if((vk>=VK_PRIOR&&vk<=VK_DOWN)||vk==VK_INSERT||vk==VK_DELETE||vk==VK_DIVIDE||vk==VK_SNAPSHOT)
        in.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
    return in;
}
static void release(void){
    while(heldCount){
        INPUT in=stroke(heldKeys[heldCount-1],1);
        if(SendInput(1,&in,sizeof(in))!=1)break;
        --heldCount;
    }
}
static void shutdownService(void){
    AcquireSRWLockExclusive(&lock);release();until=0;ReleaseSRWLockExclusive(&lock);
    endSession();
}
static DWORD WINAPI watchdog(void *arg){
    for(;;){
        Sleep(40);AcquireSRWLockExclusive(&lock);
        if(GetTickCount64()>=until)release();
        if(!heldCount){watching=0;ReleaseSRWLockExclusive(&lock);break;}
        ReleaseSRWLockExclusive(&lock);
    }
    FreeLibraryAndExitThread((HMODULE)arg,0);return 0;
}
static int sendKeys(int keys[5],int n,int hold){
    INPUT batch[10];int needed=0;
    for(int i=0;i<n;i++)if(GetAsyncKeyState(keys[i])&0x8000)return 0;
    for(int i=0;i<n;i++)batch[needed++]=stroke(keys[i],0);
    if(!hold)for(int i=n-1;i>=0;i--)batch[needed++]=stroke(keys[i],1);
    unsigned sent=SendInput(needed,batch,sizeof(INPUT));
    if(sent==(unsigned)needed&&!hold)return 1;
    heldCount=sent<=(unsigned)n?sent:2*n-sent;
    memcpy(heldKeys,keys,heldCount*sizeof(int));
    if(sent!=(unsigned)needed){release();return 0;}
    return 1;
}
static int immediate(Job *j,unsigned event){
    if(!localKey(j))return -1;
    int hold=IS("talk")||IS("silence");
    // RPC actions complete on the worker. Let SP_STATE retrieve its real
    // status instead of swallowing the result in the shortcut handler.
    if(event==SP_STATE&&!hold)return -1;
    if(event==SP_STATE||event==SP_HOLD){
        AcquireSRWLockExclusive(&lock);
        if(hold&&heldCount&&j->slot==heldSlot){
            if(event==SP_HOLD){release();note(j,"Released");}
            else note(j,"Held");
        }
        ReleaseSRWLockExclusive(&lock);return 0;
    }
    int keys[5]={0},n=0;
    if(!*j->mode&&(IS("mute")||IS("deafen"))){
        char saved[SECRET_CAP];int connected=readSecret(RPC_KEY,saved);SecureZeroMemory(saved,sizeof(saved));
        if(connected)return -1;
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        if(!discordProcess(pid)){note(j,"Focus Discord or use Hotkeys > + Add to match a Discord keybind.");return 1;}
        strcpy(j->mode,IS("mute")?"Ctrl+Shift+M":"Ctrl+Shift+D");
    }
    if(!(n=validChord(j->mode,keys))){note(j,"In Edit pad, add the matching Discord keybind under Hotkeys.");return 1;}
    AcquireSRWLockExclusive(&lock);
    if(hold&&heldCount&&heldSlot==j->slot&&heldCount==(unsigned)n&&!memcmp(keys,heldKeys,n*sizeof(int))){
        until=GetTickCount64()+1400;ReleaseSRWLockExclusive(&lock);note(j,"Held");return 0;
    }
    ReleaseSRWLockExclusive(&lock);
    if(!runningDiscord()){note(j,"Start Discord desktop first.");return 1;}
    AcquireSRWLockExclusive(&lock);
    if(hold&&!watching){
        HMODULE self=NULL;HANDLE thread=NULL;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&heldCount,&self)){
            thread=CreateThread(NULL,0,watchdog,self,0,NULL);if(!thread)FreeLibrary(self);
        }
        if(thread){CloseHandle(thread);watching=1;}
    }
    int ok=!heldCount&&(!hold||watching)&&sendKeys(keys,n,hold);
    if(hold&&ok){until=GetTickCount64()+1400;heldSlot=j->slot;}
    ReleaseSRWLockExclusive(&lock);
    if(!ok)note(j,"Shortcut blocked. Release held keys and check Windows privileges.");
    else if(hold)note(j,"Held");
    else snprintf(j->note,sizeof(j->note),"Sent %.60s · check Discord keybind",j->mode);
    return !ok;
}
static void run(Job *j){
    if(!IS("channel")&&!IS("voice")&&!IS("open")){serviceJob(j);return;}
    char link[128]="discord://-/channels/@me";
    if(!IS("open"))snprintf(link,sizeof(link),"discord://-/channels/%s/%s",j->target,j->value);
    note(j,browser(link)?"Opened":"Install Discord desktop and check its link handler.");
}
