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
    int slot,remote,poll;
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
static struct State {int slot,busy;unsigned key;ULONGLONG next,until,used;char text[128];} states[256];
static struct State *findState(Job *j,int create){
    struct State *old=NULL;
    for(size_t i=0;i<countof(states);i++){
        struct State *s=states+i;
        if(s->key==j->key&&s->slot==j->slot)return s;
        if(!s->busy&&(!old||s->used<old->used))old=s;
    }
    if(!create||!old)return NULL;
    *old=(struct State){.slot=j->slot,.key=j->key};return old;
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
            s->busy=0;s->used=GetTickCount64();s->next=s->used+refreshMs(j);
            s->until=s->used+8000;snprintf(s->text,sizeof(s->text),"%s",*j->note?j->note:"Done");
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
    j.key=h?h:1;
    const char *error=check(&j);
    if(error){snprintf(e->message,sizeof(e->message),"%s",error);return 1;}
    if(e->event==SP_VALIDATE)return 0;
    if(e->event!=SP_PRESS&&e->event!=SP_HOLD&&!j.poll)return 1;
#ifdef IMMEDIATE_ACTIONS
    int direct=immediate(&j,e->event);
    if(direct>=0){snprintf(e->message,sizeof(e->message),"%s",j.note);return direct;}
#endif
    if(e->event==SP_HOLD){strcpy(e->message,"Tap to run");return 0;}
    unsigned period=refreshMs(&j);
    ULONGLONG now=GetTickCount64();
    AcquireSRWLockExclusive(&lock);
    struct State *s=findState(&j,!j.poll||period);
    if(j.poll&&s&&(s->busy||period||now<s->until))snprintf(e->message,sizeof(e->message),"%s",s->text);
    if(j.poll&&(!period||!s||now<s->next||s->busy)){ReleaseSRWLockExclusive(&lock);return 0;}
    if(!s||s->busy||queued>=24)error="Busy. Try again in a moment.";
    else{
        Job *copy=malloc(sizeof(j));
        if(!copy||!startWorker()){free(copy);error="Could not start the plugin.";}
        else{
            j.epoch=epoch;*copy=j;
            if(tail)tail->next=copy;else head=copy;
            tail=copy;queued++;s->busy=1;s->used=now;
            if(!j.poll||!*s->text)strcpy(s->text,"Working...");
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
