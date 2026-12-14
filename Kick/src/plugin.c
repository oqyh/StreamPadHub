#include "../../Shared/Runtime.h"
#define KB_KEY L"StreamPad/GoldKingZ/KickBot"
#define KICK_KEY L"StreamPad/GoldKingZ/Kick"
static unsigned refreshMs(Job *j){return IS("desk-speech")?4500:0;}
static void shutdownService(void){}
static const char *check(Job *j){
    if(IS("clip")||IS("chat")){
        if(!digits(j->target)||strlen(j->target)>15||!strtoull(j->target,NULL,10))
            return "Enter your numeric Kick broadcaster ID.";
        if(IS("chat")&&(!*j->value||strlen(j->value)>2000||j->value[0]=='/'))return "Enter a chat message without slash commands.";
        if(IS("clip")&&!range(j->value,1,120))return "Choose 1 to 120 seconds.";
    }
    if(IS("tts")&&!eq(j->mode,"Toggle")&&!eq(j->mode,"On")&&!eq(j->mode,"Off"))return "Choose a speech mode.";
    if(IS("volume")&&!range(j->value,0,100))return "Choose 0 to 100 percent.";
    if(IS("slow")&&!range(j->value,1,120))return "Choose 1 to 120 seconds.";
    return NULL;
}
// Moderation slash commands are desktop shortcuts. Only type fixed commands
// into the user's foreground Kick browser window after an explicit opt-in.
static int sendCommand(HWND fg,const char *command){
    if(fg!=GetForegroundWindow())return 0;
    INPUT keys[96]={0};int n=0;
    for(;*command&&n<92;command++){
        keys[n].type=INPUT_KEYBOARD;keys[n].ki.wScan=(WORD)*command;
        keys[n].ki.dwFlags=KEYEVENTF_UNICODE;
        keys[n+1]=keys[n];keys[n+1].ki.dwFlags|=KEYEVENTF_KEYUP;n+=2;
    }
    keys[n].type=INPUT_KEYBOARD;keys[n].ki.wVk=VK_RETURN;keys[n+1]=keys[n];keys[n+1].ki.dwFlags=KEYEVENTF_KEYUP;
    return SendInput(n+2,keys,sizeof(INPUT))==(UINT)n+2;
}
static void moderation(Job *j){
    if(!eq(j->extra,"Enabled")){note(j,"Enable shortcut");return;}
    HWND fg=GetForegroundWindow();WCHAR title[512]={0},cls[128]={0};
    GetWindowTextW(fg,title,512);GetClassNameW(fg,cls,128);
    if((wcscmp(cls,L"Chrome_WidgetWin_1")&&wcscmp(cls,L"MozillaWindowClass"))||
       (!wcsstr(title,L"Kick")&&!wcsstr(title,L"KICK")&&!wcsstr(title,L"kick.com"))){
        note(j,"Focus Kick chat");return;
    }
    int on=eq(j->mode,"On");char command[40];int ok=0;
    if(IS("reset")){
        const char *commands[]={"/slow off","/subonly off","/followonly off","/emoteonly off"};
        for(int i=0;i<4;i++){
            if(i)Sleep(600);
            if(!active(j)||!(ok=sendCommand(fg,commands[i])))break;
        }
    }else{
        if(IS("slow")&&on)snprintf(command,sizeof(command),"/slow on %d",atoi(j->value));
        else if(IS("slow"))strcpy(command,"/slow off");
        else if(IS("subs"))strcpy(command,on?"/subonly on":"/subonly off");
        else if(IS("emotes"))strcpy(command,on?"/emoteonly on":"/emoteonly off");
        else if(IS("followers"))strcpy(command,on?"/followonly on":"/followonly off");
        else if(IS("clear"))strcpy(command,"/clear");
        else{note(j,"Check settings");return;}
        ok=sendCommand(fg,command);
    }
    note(j,ok?"Shortcut sent":"Check focus");
}
static cJSON *ttsEnabled(cJSON *o,int depth){
    if(!depth)return NULL;
    if(cJSON_IsBool(get(o,"tts_enabled")))return get(o,"tts_enabled");
    cJSON *v;cJSON_ArrayForEach(v,o)if(cJSON_IsObject(v)){
        cJSON *found=ttsEnabled(v,depth-1);if(found)return found;
    }
    return NULL;
}
static cJSON *findLevel(cJSON *o,int depth){
    if(!depth)return NULL;
    if(cJSON_IsNumber(get(o,"global_tts_volume")))return get(o,"global_tts_volume");
    cJSON *v;cJSON_ArrayForEach(v,o)if(cJSON_IsObject(v)){
        cJSON *found=findLevel(v,depth-1);if(found)return found;
    }
    return NULL;
}
static void run(Job *j){
    if(IS("connect")){account(j,KB_KEY,L"GoldKingZ   |   Kick speech",L"Paste a read and write KickBot API key for TTS. This is separate from your Kick OAuth token.");return;}
    if(IS("kick")){account(j,KICK_KEY,L"GoldKingZ   |   Kick chat",L"Paste the Kick user OAuth access token with chat:write to send messages or request a clip. Renew it here when it expires.");return;}
    if(IS("dashboard")){note(j,browser("https://kickbot.com/dashboard")?"Opened":"Open failed");return;}
    if(IS("clear")||IS("reset")||IS("slow")||IS("subs")||IS("followers")||IS("emotes")){moderation(j);return;}
    int chat=IS("chat")||IS("clip");char access[SECRET_CAP];
    if(!readSecret(chat?KICK_KEY:KB_KEY,access)){note(j,chat?"Connect Kick":"Connect bot");return;}
    cJSON *body=cJSON_CreateObject(),*r=NULL;int on=0;
    if(IS("desk-speech")){
        r=http(j,L"kickbot.com",L"GET","/api/v1/tts/settings",access,"",NULL);
        if(!r)goto done;
        cJSON *state=ttsEnabled(r,4);
        cJSON *v=findLevel(r,4);
        if(v&&v->valuedouble>=0&&v->valuedouble<=1)j->level=(int)(v->valuedouble*100+.5);
        if(state){j->flags=cJSON_IsTrue(state)?1:0;note(j,j->flags?"Speech on":"Speech off");}
        else note(j,"State unavailable");
    }else if(chat){
        char clip[32];snprintf(clip,sizeof(clip),"!clip %d",IS("clip")?atoi(j->value):30);
        putS(body,"type","user");putS(body,"content",IS("clip")?clip:j->value);
        putN(body,"broadcaster_user_id",strtoull(j->target,NULL,10));
        r=http(j,L"api.kick.com",L"POST","/public/v1/chat",access,"",body);
        if(r)note(j,flag(get(r,"data"),"is_sent")?"Sent":"Check chat");
    }else if(IS("skip")||IS("empty")){
        r=http(j,L"kickbot.com",L"POST",IS("skip")?"/api/v1/tts/queue/skip":"/api/v1/tts/queue/clear",access,"",body);
    }else if(IS("tts")||IS("volume")){
        if(IS("tts")){
            if(eq(j->mode,"Toggle")){
                r=http(j,L"kickbot.com",L"GET","/api/v1/tts/settings",access,"",NULL);
                if(!r)goto done;
                cJSON *state=ttsEnabled(r,4);
                if(!state){note(j,"Use On or Off");goto done;}
                on=!cJSON_IsTrue(state);drop(r);r=NULL;
            }else on=eq(j->mode,"On");
            putB(body,"tts_enabled",on);
        }else putN(body,"global_tts_volume",atoi(j->value)/100.0);
        r=http(j,L"kickbot.com",L"PATCH","/api/v1/tts/settings",access,"",body);
        if(r&&IS("tts")){
            cJSON *actual=ttsEnabled(r,4);
            note(j,actual&&cJSON_IsTrue(actual)!=on?"Check speech settings":on?"TTS on":"TTS off");
        }
    }else note(j,"Unknown action");
done:
    drop(r);drop(body);SecureZeroMemory(access,sizeof(access));
}
