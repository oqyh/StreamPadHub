#define COBJMACROS
#define RPC_KEY L"StreamPad/GoldKingZ/DiscordRPC"
#define VOICE_FEEDBACK
#define MEMBER_PANEL
#define LIVE_SPEAKERS
#define IMMEDIATE_ACTIONS
#include "../../Shared/Runtime.h"

SP_PLUGIN_ALL(serviceEvent)

#include <tlhelp32.h>
#include "Keys.h"
#include "Rpc.h"
#include "Accessibility.h"
#include "CallButtons.h"
#include "Camera.h"
#include "Voice.h"
#include "Room.h"
#include "Calls.h"
#include "Channels.h"
static unsigned refreshMs(Job *j){return IS("desk-room")?(j->flags==-20?1800:230):IS("channelLookup")?(j->flags==1?60000:5000):0;}
static int localKey(Job *j){
    return IS("mute")||IS("deafen")||IS("camera")||IS("share")||IS("disconnect");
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
    if(IS("memberMuteAll"))return j->panel&&!j->poll?NULL:"Hold the Room Control pad.";
    if(j->panel&&(IS("desk-room")||IS("desk-voice")||IS("desk-channels")))return NULL;
    if(IS("channelLookup"))return !j->remote&&j->poll&&snow(j->target)?NULL:"Enter a channel ID.";
    if(IS("channel")||IS("voice")){
        const char *id=j->value;
        if(!strncmp(id,"v:",2)||!strncmp(id,"t:",2))id+=2;
        return snow(id)&&(!*j->target||snow(j->target))?NULL:"Enter a numeric channel ID.";
    }
    if(IS("connect"))return j->panel&&!j->remote?NULL:"Use Connect Discord on the PC.";
    if(IS("open"))return NULL;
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
static int heldKeys[5];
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
    AcquireSRWLockExclusive(&lock);release();resetVoice();ReleaseSRWLockExclusive(&lock);
    endSession();
}
static int sendKeys(int keys[5],int n){
    INPUT batch[10];int needed=0;
    for(int i=0;i<n;i++)if(GetAsyncKeyState(keys[i])&0x8000)return 0;
    for(int i=0;i<n;i++)batch[needed++]=stroke(keys[i],0);
    for(int i=n-1;i>=0;i--)batch[needed++]=stroke(keys[i],1);
    unsigned sent=SendInput(needed,batch,sizeof(INPUT));
    if(sent==(unsigned)needed)return 1;
    heldCount=sent<=(unsigned)n?sent:2*n-sent;
    memcpy(heldKeys,keys,heldCount*sizeof(int));
    release();return 0;
}
static int immediate(Job *j,unsigned event){
    if(IS("memberMuteAll")){j->callTime=GetTickCount64();return -1;}
    if(!localKey(j))return -1;
    if(IS("camera")&&event==SP_PRESS&&cameraBlocked()){
        note(j,"Camera unavailable. Check Windows and Discord video settings.");return 1;
    }
    if(event==SP_STATE)return -1;
    if(event==SP_HOLD){note(j,"Tap to run");return 0;}
    if(!j->panel){j->callTime=GetTickCount64();return -1;}
    if(!*j->mode&&(IS("disconnect")||IS("share")||IS("camera"))){
        j->callTime=GetTickCount64();return -1;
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
    if(!runningDiscord()){note(j,"Start Discord desktop first.");return 1;}
    AcquireSRWLockExclusive(&lock);
    if(heldCount)release();
    int ok=!heldCount&&sendKeys(keys,n);
    ReleaseSRWLockExclusive(&lock);
    if(!ok)note(j,"Shortcut blocked. Release held keys and check Windows privileges.");
    else snprintf(j->note,sizeof(j->note),"Sent %.60s · check Discord keybind",j->mode);
    return !ok;
}
static void run(Job *j){
    if(j->poll&&!j->panel&&(IS("camera")||IS("share")||IS("disconnect")||IS("desk-connect"))){
        strcpy(j->action,"desk-voice");
        serviceJob(j);return;
    }
    if(IS("disconnect")||IS("share")||IS("camera")){
        AcquireSRWLockExclusive(&sessionLock);
        if(active(j)){
            callJob(j);
            AcquireSRWLockExclusive(&lock);
            voice.callDue=voice.cameraDue=voice.due=0;
            if(IS("disconnect"))voice.callExpiry=0;
            ReleaseSRWLockExclusive(&lock);
        }
        ReleaseSRWLockExclusive(&sessionLock);
        return;
    }
    if(IS("channelLookup")||IS("channel")||IS("voice")){
        AcquireSRWLockExclusive(&sessionLock);
        if(active(j))channelJob(j);
        ReleaseSRWLockExclusive(&sessionLock);return;
    }
    if(IS("open")){note(j,browser("discord://-/channels/@me")?"Opened":"Open Discord desktop.");return;}
    serviceJob(j);
}
