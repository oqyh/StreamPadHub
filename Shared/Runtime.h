#pragma once
// GoldKingZ service plugins. Each DLL owns one independent, bounded command queue.
// No borrowed host pointers, credentials or executable commands in saved settings.
#define _WIN32_WINNT 0x0A00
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
#include "SDK/StreamPad.h"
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
static DWORD WINAPI worker(void *arg){
    for(;;){
        AcquireSRWLockExclusive(&lock);
        Job *j=head;
        if(!j){running=0;ReleaseSRWLockExclusive(&lock);break;}
        head=j->next;queued--;if(!head)tail=NULL;
        ReleaseSRWLockExclusive(&lock);
        if(active(j))run(j);
        AcquireSRWLockExclusive(&lock);
        struct State *s=findState(j,0);
        if(s&&j->epoch==epoch){
            s->used=GetTickCount64();
            if(j->panel&&j->poll){
                s->reading=0;s->next=s->used+refreshMs(j);
                s->level=j->level;s->flags=j->flags;
                snprintf(s->summary,sizeof(s->summary),"%.79s",j->note);
            }else{
                s->busy=0;
                if(!j->panel)s->next=s->used+refreshMs(j);
                else if(!IS("chat")&&!IS("ad")&&!IS("clip")&&!IS("clipchat")&&!IS("marker")&&!IS("latest"))
                    s->next=0;
                s->until=s->used+(j->panel?3200:8000);
                snprintf(s->text,sizeof(s->text),"%s",*j->note?j->note:"Done");
            }
        }
        ReleaseSRWLockExclusive(&lock);free(j);
    }
    FreeLibraryAndExitThread((HMODULE)arg,0);return 0;
}
static int startWorker(void){
    if(running)return 1;
    HMODULE self=NULL;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&epoch,&self))return 0;
    HANDLE thread=CreateThread(NULL,0,worker,self,0,NULL);
    if(!thread){FreeLibrary(self);return 0;}
    CloseHandle(thread);return running=1;
}
#ifdef MEMBER_PANEL
static void memberSnapshot(StreamPadPanelEvent *event);
#endif
#ifdef IMMEDIATE_ACTIONS
static int immediate(Job *j,unsigned event);
#endif
SP_EXPORT int StreamPadPlugin(StreamPadEvent *e){
    if(!e||e->abi!=1||e->size<sizeof(*e))return 1;
    if(e->event==SP_IDLE||e->event==SP_UNLOAD){
        AcquireSRWLockExclusive(&lock);
        ++epoch;memset(states,0,sizeof(states));
        while(head){Job *next=head->next;free(head);head=next;}
        queued=0;tail=NULL;ReleaseSRWLockExclusive(&lock);shutdownService();return 0;
    }
    if(e->event==SP_LOAD)return 0;
    if(!e->action||!e->value)return 1;
    Job j={.slot=e->slot,.remote=e->remote,.poll=e->event==SP_STATE};
    const char *names[]={"target","value","extra","mode"};
    char *fields[]={j.target,j.value,j.extra,j.mode};
    snprintf(j.action,sizeof(j.action),"%s",e->action);
    unsigned h=2166136261u;
    for(int k=-1;k<4;k++){
        const char *v=k<0?j.action:e->value(e->context,names[k]);
        if(!v)v="";
        if(strlen(v)>4096)return 1;
        if(k>=0)strcpy(fields[k],v);
        do{h=(h^(unsigned char)*v)*16777619u;}while(*v++);
    }
    const char *panel=e->value(e->context,"@panel");
    if(!panel)panel="";
    if(!strncmp(j.action,"desk-",5)&&!*panel){
        strcpy(e->message,"Update Stream Pad to open controls.");return 1;
    }
    j.panel=!!*panel;j.level=-1;j.flags=-1;
#ifdef OBS_SCENE_PANEL
    // The four normal per-job strings are available for the four configured scenes.
    if(eq(j.action,"desk-scenes")&&*e->value(e->context,"@open")){
        j.preview=eq(j.mode,"Preview");
        const char *keys[]={"scene1","scene2","scene3","scene4"};
        for(int i=0;i<4;i++){
            const char *v=e->value(e->context,keys[i]);
            if(!v||strlen(v)>4096)return 1;
            strcpy(fields[i],v);
        }
    }
#endif
    if(j.panel){
        // Panel children share one result, keyed to the exact board revision.
        // The refresh job and a press can coexist without dropping the press.
        h=e->revision^2166136261u;
        for(const char *v=panel;*v;v++)h=(h^(unsigned char)*v)*16777619u;
    }
    j.key=h?h:1;
    int parent=j.panel&&eq(panel,j.action);
#ifdef MEMBER_PANEL
    if(parent&&eq(panel,"desk-room")&&j.poll&&*e->value(e->context,"@open")&&e->size>=sizeof(StreamPadPanelEvent))
        memberSnapshot((StreamPadPanelEvent*)e);
    if(!parent&&eq(panel,"desk-room"))snprintf(j.value,sizeof(j.value),"%s",e->value(e->context,"@level"));
#endif
    const char *error=check(&j);
    if(error){snprintf(e->message,sizeof(e->message),"%s",error);return 1;}
    if(e->event==SP_VALIDATE)return 0;
    if(e->event!=SP_PRESS&&e->event!=SP_HOLD&&!j.poll)return 1;
#ifdef IMMEDIATE_ACTIONS
    int direct=parent?-1:immediate(&j,e->event);
    if(direct>=0){snprintf(e->message,sizeof(e->message),"%s",j.note);return direct;}
#endif
    if(e->event==SP_HOLD){strcpy(e->message,"Tap to run");return 0;}
    unsigned period=refreshMs(&j);
    ULONGLONG now=GetTickCount64();
    AcquireSRWLockExclusive(&lock);
    int opened=parent&&*e->value(e->context,"@open");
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
    if(j.poll&&(!period||!s||now<s->next||s->busy)){ReleaseSRWLockExclusive(&lock);return 0;}
    if(!s||s->busy||queued>=24)error="Busy. Try again in a moment.";
    else{
        Job *copy=malloc(sizeof(j));
        if(!copy||!startWorker()){free(copy);error="Could not start the plugin.";}
        else{
            j.epoch=epoch;*copy=j;
            if(tail)tail->next=copy;else head=copy;
            tail=copy;queued++;s->used=now;
            if(j.panel&&j.poll)s->reading=1;
            else{
                s->busy=1;
                if(!j.poll||!*s->text)strcpy(s->text,"Working...");
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
    if(!j.poll)snprintf(e->message,sizeof(e->message),"%s",error?error:"Queued");
    return !j.poll&&error;
}
#ifndef OFFLINE_PLUGIN
#include "Credentials.h"
#include "Network.h"
#endif
