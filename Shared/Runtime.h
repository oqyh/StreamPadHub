#pragma once
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wincred.h>
#include <winhttp.h>
#include <shellapi.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include <ctype.h>
#include "SDK/StreamPadKit.h"
#include "SDK/vendor/cJSON.c"
#define eq(a,b) (strcmp((a),(b))==0)
#define IS(x) eq(j->action,x)
#define get(o,k) cJSON_GetObjectItemCaseSensitive((o),(k))
#define putS(o,k,v) cJSON_AddStringToObject((o),(k),(v))
#define putN(o,k,v) cJSON_AddNumberToObject((o),(k),(v))
#define putB(o,k,v) cJSON_AddBoolToObject((o),(k),(v))
#define drop(o) cJSON_Delete(o)
#define countof(arr) (sizeof(arr)/sizeof((arr)[0]))
static const char *str(const cJSON *o,const char *k){cJSON *v=get(o,k);return cJSON_IsString(v)?v->valuestring:"";}
static cJSON *first(const cJSON *o,const char *k){return cJSON_GetArrayItem(get(o,k),0);}
static int num(const cJSON *o,const char *k){cJSON *v=get(o,k);return cJSON_IsNumber(v)?v->valueint:0;}
static int flag(const cJSON *o,const char *k){return cJSON_IsTrue(get(o,k));}
static int digits(const char *s){return *s&&strlen(s)<=20&&strspn(s,"0123456789")==strlen(s);}
static int range(const char *s,int minValue,int maxValue){
    if(!digits(s)||strlen(s)>8)return 0;
    int n=atoi(s);return n>=minValue&&n<=maxValue;
}
static int token(const char *s,size_t cap){
    return *s&&strlen(s)<=cap&&strspn(s,"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")==strlen(s);
}
static int wideText(const char *s,WCHAR *w,size_t cap){
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,w,(int)cap)>0;
}
static int browser(const char *url){
    WCHAR path[2048];
    return wideText(url,path,countof(path))&&(INT_PTR)ShellExecuteW(NULL,L"open",path,NULL,NULL,SW_SHOWNORMAL)>32;
}
typedef struct Job {
    struct Job *next;
    int slot,remote,poll,panel,level,flags;
#ifdef OBS_SCENE_PANEL
    int preview;
#endif
    unsigned key,epoch;
#ifdef VOICE_FEEDBACK
    unsigned long long callTime;
#endif
    char action[65],target[4097],value[4097],extra[4097],mode[4097],note[128];
} Job;
static void note(Job *j,const char *s){snprintf(j->note,sizeof(j->note),"%s",s);}
static const char *check(Job *j);
static unsigned refreshMs(Job *j);
static void run(Job *j);
static void shutdownService(void);
static SRWLOCK lock=SRWLOCK_INIT;
static unsigned epoch=1;
static int running,queued;
static Job *head,*tail;
static struct State {
    int slot,busy,reading,level,flags;
    unsigned key;
    ULONGLONG next,until,used;
    char text[128],summary[80];
} states[256];
static struct State *findState(Job *j,int create){
    struct State *old=NULL;
    for(size_t i=0;i<countof(states);i++){
        struct State *s=states+i;
        if(s->key==j->key&&s->slot==j->slot)return s;
        if(!s->busy&&!s->reading&&(!old||s->used<old->used))old=s;
    }
    if(!create||!old)return NULL;
    *old=(struct State){.slot=j->slot,.key=j->key,.level=-1,.flags=-1};return old;
}
static int active(Job *j){
    AcquireSRWLockShared(&lock);int ok=epoch==j->epoch;ReleaseSRWLockShared(&lock);return ok;
}
#ifdef VOICE_FEEDBACK
static int configuring;
static int setupRequest(Job *j){return IS("connect");}
static int pendingBit(Job *j){
    return IS("camera")?2:IS("share")?4:IS("disconnect")?8:1;
}
static void finishRequest(Job *j,struct State *s){
    if(j->epoch!=epoch)return;
    if(setupRequest(j)&&!j->poll){
        configuring=0;
        for(size_t i=0;i<countof(states);i++)if(!states[i].busy&&!states[i].reading)states[i].next=0;
    }
    if(s&&(!j->poll||!j->panel))s->busy&=~pendingBit(j);
}
static CONDITION_VARIABLE wake=CONDITION_VARIABLE_INIT;
static int voiceEvent(Job *j,SpPad *pad);
static int savedAppId(StreamPadEvent *e);
static void closeReader(void);
#endif
static DWORD WINAPI worker(void *arg){
    for(;;){
        AcquireSRWLockExclusive(&lock);
#ifdef VOICE_FEEDBACK
        if(!head)SleepConditionVariableSRW(&wake,&lock,4800,0);
#endif
        Job *j=head;
        if(!j){running=0;ReleaseSRWLockExclusive(&lock);break;}
        head=j->next;queued--;if(!head)tail=NULL;
        ReleaseSRWLockExclusive(&lock);
        if(active(j))run(j);
        AcquireSRWLockExclusive(&lock);
        struct State *s=j->key?findState(j,0):NULL;
#ifdef VOICE_FEEDBACK
        finishRequest(j,s);
#endif
        if(s&&j->epoch==epoch){
            s->used=GetTickCount64();
            if(j->panel&&j->poll){
                s->reading=0;s->next=s->used+refreshMs(j);
                s->level=j->level;s->flags=j->flags;
                snprintf(s->summary,sizeof(s->summary),"%.79s",j->note);
            }else{
#ifndef VOICE_FEEDBACK
                s->busy=0;
#endif
                if(!j->panel)s->next=s->used+refreshMs(j);
                else if(!IS("chat")&&!IS("ad")&&!IS("clip")&&!IS("clipchat")&&!IS("marker")&&!IS("latest"))
                    s->next=0;
                s->until=s->used+(j->panel?3200:8000);
                snprintf(s->text,sizeof(s->text),"%s",*j->note?j->note:"Done");
            }
        }
        ReleaseSRWLockExclusive(&lock);free(j);
    }
#ifdef VOICE_FEEDBACK
    closeReader();
#endif
    FreeLibraryAndExitThread((HMODULE)arg,0);return 0;
}
static int startWorker(void){
    if(running){
#ifdef VOICE_FEEDBACK
        WakeConditionVariable(&wake);
#endif
        return 1;
    }
    HMODULE self=NULL;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&epoch,&self))return 0;
    HANDLE thread=CreateThread(NULL,0,worker,self,0,NULL);
    if(!thread){FreeLibrary(self);return 0;}
    CloseHandle(thread);return running=1;
}
static int enqueue(Job *j){
    if(queued>=24)return 0;
    Job *copy=malloc(sizeof(*copy));
    if(!copy||!startWorker()){free(copy);return 0;}
    j->epoch=epoch;*copy=*j;
#ifdef VOICE_FEEDBACK
    if(!j->poll&&tail&&tail->poll){
        Job **at=&head;
        while(*at&&!(*at)->poll)at=&(*at)->next;
        copy->next=*at;*at=copy;queued++;return 1;
    }
#endif
    if(tail)tail->next=copy;else head=copy;
    tail=copy;queued++;return 1;
}
#ifdef MEMBER_PANEL
static void memberSnapshot(StreamPadPanelEvent *event);
#ifdef LIVE_SPEAKERS
static void speakerSnapshot(StreamPadPanelEvent *event);
#endif
#endif
#ifdef IMMEDIATE_ACTIONS
static int immediate(Job *j,unsigned event);
#endif
static int dispatchService(SpPad *pad){
    StreamPadEvent *e=pad->event;
    unsigned event=sp_event(pad);
    if(event==SP_IDLE||event==SP_UNLOAD){
        AcquireSRWLockExclusive(&lock);
        ++epoch;memset(states,0,sizeof(states));
#ifdef VOICE_FEEDBACK
        configuring=0;
#endif
        while(head){Job *next=head->next;free(head);head=next;}
#ifdef VOICE_FEEDBACK
        WakeConditionVariable(&wake);
#endif
        queued=0;tail=NULL;ReleaseSRWLockExclusive(&lock);shutdownService();return 0;
    }
    if(event==SP_LOAD)return 0;
    if(!*sp_action(pad)||!e->value||strlen(sp_action(pad))>64)return 1;
    Job j={.slot=sp_slot(pad),.remote=sp_remote(pad),.poll=sp_reading(pad)};
    const char *names[]={"target","value","extra","mode"};
    char *fields[]={j.target,j.value,j.extra,j.mode};
    snprintf(j.action,sizeof(j.action),"%s",sp_action(pad));
    unsigned h=2166136261u;
    for(int k=-1;k<4;k++){
        const char *v=k<0?j.action:sp_field(pad,names[k]);
        if(strlen(v)>4096)return 1;
        if(k>=0)strcpy(fields[k],v);
        do{h=(h^(unsigned char)*v)*16777619u;}while(*v++);
    }
    const char *panel=sp_panel(pad);
#ifdef VOICE_FEEDBACK
    if(eq(j.action,"savedAppId")){
        *e->message=0;
        if(!sp_reading(pad)||*panel||sp_remote(pad))return 1;
        return savedAppId(e);
    }
    if(eq(j.action,"desk-connect")&&!*panel){
        if(j.poll)return voiceEvent(&j,pad);
        if(event==SP_VALIDATE)return 0;
        strcpy(e->message,"Use Connect Discord on the PC.");return 0;
    }
    if(!*panel&&(eq(j.action,"mute")||eq(j.action,"deafen")||eq(j.action,"share")||
       eq(j.action,"camera")||eq(j.action,"disconnect")))*j.mode=0;
#endif
    if(!strncmp(j.action,"desk-",5)&&!*panel){
        strcpy(e->message,"Update Stream Pad to open controls.");return 1;
    }
    j.panel=!!*panel;j.level=-1;j.flags=-1;
#ifdef OBS_SCENE_PANEL
    if(eq(j.action,"desk-scenes")&&sp_open(pad)){
        j.preview=eq(j.mode,"Preview");
        const char *keys[]={"scene1","scene2","scene3","scene4"};
        for(int i=0;i<4;i++){
            const char *v=sp_field(pad,keys[i]);
            if(!v||strlen(v)>4096)return 1;
            strcpy(fields[i],v);
        }
    }
#endif
    if(j.panel){
        h=sp_revision(pad)^2166136261u;
        for(const char *v=panel;*v;v++)h=(h^(unsigned char)*v)*16777619u;
    }
    j.key=h?h:1;
    int parent=j.panel&&eq(panel,j.action);
#ifdef MEMBER_PANEL
    if(parent&&eq(panel,"desk-room")&&j.poll&&sp_open(pad)&&e->size>=sizeof(StreamPadPanelEvent))
        memberSnapshot((StreamPadPanelEvent*)e);
#ifdef LIVE_SPEAKERS
    int liveTile=parent&&eq(panel,"desk-room")&&j.poll&&!sp_open(pad)&&e->size>=sizeof(StreamPadPanelEvent);
    if(liveTile)speakerSnapshot((StreamPadPanelEvent*)e);
#endif
    if(!parent&&(eq(panel,"desk-room")||(eq(panel,"desk-voice")&&eq(j.action,"connect"))))snprintf(j.value,sizeof(j.value),"%s",sp_field(pad,"@level"));
#endif
    const char *error=check(&j);
    if(error){snprintf(e->message,sizeof(e->message),"%s",error);return 1;}
    if(event==SP_VALIDATE)return 0;
    if(event!=SP_PRESS&&event!=SP_HOLD&&!j.poll)return 1;
#ifdef VOICE_FEEDBACK
    if(event==SP_PRESS&&setupRequest(&j)&&j.remote){
        strcpy(e->message,"Open setup on your PC.");return 1;
    }
    if((j.poll&&(eq(j.action,"desk-voice")||(!j.panel&&(eq(j.action,"camera")||
       eq(j.action,"share")||eq(j.action,"disconnect")))))||
       ((j.poll||event==SP_PRESS)&&(eq(j.action,"mute")||eq(j.action,"deafen"))))
        return voiceEvent(&j,pad);
#endif
#ifdef IMMEDIATE_ACTIONS
    int direct=parent?-1:immediate(&j,event);
    if(direct>=0){snprintf(e->message,sizeof(e->message),"%s",j.note);return direct;}
#endif
    if(event==SP_HOLD){strcpy(e->message,"Tap to run");return 0;}
    unsigned period=refreshMs(&j);
    ULONGLONG now=GetTickCount64();
    AcquireSRWLockExclusive(&lock);
    int opened=parent&&sp_open(pad);
#ifdef LIVE_SPEAKERS
    if(liveTile)opened=1;
#endif
    struct State *s=findState(&j,!j.poll||(period&&(!parent||opened)));
    if(j.poll&&parent){
        const char *msg=s&&(s->busy||now<s->until)?s->text:"";
        if(opened){
            cJSON *data=cJSON_CreateObject();
            if(s){
                if(s->level>=0)putN(data,"level",s->level);
                if(s->flags>=0)putN(data,"flags",s->flags);
                if(*s->summary)putS(data,"summary",s->summary);
                if(s->busy)putB(data,"busy",1);
                if(*msg)putS(data,"message",msg);
            }
            char *json=cJSON_PrintUnformatted(data);
            if(json&&strlen(json)<sizeof(e->message))strcpy(e->message,json);
            cJSON_free(json);drop(data);
        }else if(*msg)snprintf(e->message,sizeof(e->message),"%s",msg);
        else if(s&&now<s->next)snprintf(e->message,sizeof(e->message),"%s",s->summary);
        if(!opened||!s||s->reading){ReleaseSRWLockExclusive(&lock);return 0;}
    }else if(j.poll&&s&&(s->busy||period||now<s->until))snprintf(e->message,sizeof(e->message),"%s",s->text);
#ifdef VOICE_FEEDBACK
    if(j.poll&&eq(j.action,"channelLookup")&&s&&!s->busy&&now>=s->next)*e->message=0;
#endif
    if(j.poll&&(!period||!s||now<s->next||s->busy)){ReleaseSRWLockExclusive(&lock);return 0;}
#ifdef VOICE_FEEDBACK
    if(configuring)error="Finish Discord setup on your PC.";
    else if(!s||queued>=24)error="Discord queue full. Check the desktop app.";
    else if(s->busy&pendingBit(&j))error=eq(j.action,"camera")?"Camera already requested.":
        eq(j.action,"share")?"Share already requested. Check Discord.":
        eq(j.action,"disconnect")?"Disconnect already requested.":"Waiting for Discord to finish this action.";
#else
    if(!s||s->busy||queued>=24)error="Busy. Try again in a moment.";
#endif
    else{
        if(!enqueue(&j))error="Could not start the plugin.";
        else{
            s->used=now;
            if(j.panel&&j.poll)s->reading=1;
            else{
#ifdef VOICE_FEEDBACK
                s->busy|=pendingBit(&j);
                if(setupRequest(&j)){
                    configuring=1;strcpy(s->text,"Updating Discord access...");
                }else strcpy(s->text,"Waiting for Discord...");
#else
                s->busy=1;
                if(!j.poll||!*s->text)strcpy(s->text,"Working...");
#endif
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
    if(!j.poll)snprintf(e->message,sizeof(e->message),"%s",error?error:"Queued");
    return !j.poll&&error;
}
static void serviceEvent(SpPad *pad){
    pad->error=dispatchService(pad);
}
#ifndef OFFLINE_PLUGIN
#include "Credentials.h"
#include "Network.h"
#endif
