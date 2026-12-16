#pragma once
#include <time.h>
static ULONGLONG retryAfter;
static unsigned failures;
static char lastFailure[128];
static int allowShare,allowVideo;
static long long expiresAt;
#define BOT_KEY L"StreamPad/GoldKingZ/DiscordModerator"
static HANDLE pipeHandle=INVALID_HANDLE_VALUE;
static unsigned sequence;
static char selfId[24];
static int snow(const char *s){return digits(s)&&*s!='0';}
static int discordProcess(DWORD pid){
    WCHAR path[1024];DWORD size=countof(path);
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return 0;
    int valid=QueryFullProcessImageNameW(process,0,path,&size);CloseHandle(process);
    if(!valid)return 0;
    WCHAR *name=wcsrchr(path,L'\\');if(!name)return 0;name++;
    return !_wcsicmp(name,L"Discord.exe")||!_wcsicmp(name,L"DiscordPTB.exe")||!_wcsicmp(name,L"DiscordCanary.exe");
}
#ifdef LIVE_SPEAKERS
static void forgetSpeakers(void);
static void speakingDispatch(const cJSON *);
#endif
static void resetPipe(void){
#ifdef LIVE_SPEAKERS
    forgetSpeakers();
#endif
    if(pipeHandle!=INVALID_HANDLE_VALUE)CloseHandle(pipeHandle);
    pipeHandle=INVALID_HANDLE_VALUE;*selfId=0;
    allowShare=allowVideo=0;expiresAt=0;
}
static int transfer(Job *j,void *bytes,DWORD size,int writing,ULONGLONG end){
    char *p=bytes;
    while(size){
        ULONGLONG now=GetTickCount64();if(now>=end)return 0;
        OVERLAPPED ov={0};ov.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);if(!ov.hEvent)return 0;
        DWORD done=0;
        BOOL ok=writing?WriteFile(pipeHandle,p,size,&done,&ov):ReadFile(pipeHandle,p,size,&done,&ov);
        if(!ok&&GetLastError()==ERROR_IO_PENDING){
            DWORD wait=WAIT_TIMEOUT;
            while(active(j)&&(now=GetTickCount64())<end){
                wait=WaitForSingleObject(ov.hEvent,(DWORD)(end-now>150?150:end-now));
                if(wait!=WAIT_TIMEOUT)break;
            }
            if(wait!=WAIT_OBJECT_0){
                CancelIoEx(pipeHandle,&ov);GetOverlappedResult(pipeHandle,&ov,&done,TRUE);
            }else ok=GetOverlappedResult(pipeHandle,&ov,&done,FALSE);
        }
        CloseHandle(ov.hEvent);
        if(!ok||!done)return 0;
        size-=done;p+=done;
    }
    return 1;
}
static int frame(Job *j,DWORD opcode,char *body,DWORD size,ULONGLONG end){
    DWORD header[]={opcode,size};
    return transfer(j,header,sizeof(header),1,end)&&transfer(j,body,size,1,end);
}
static cJSON *rpc(Job *j,const char *cmd,cJSON *args){
    char nonce[24];snprintf(nonce,sizeof(nonce),"sp-%u",++sequence);
    cJSON *q=cJSON_CreateObject();
    if(cmd){
        const char *evt=strchr(cmd,'.');
        if(evt&&(!strncmp(cmd,"SUBSCRIBE.",10)||!strncmp(cmd,"UNSUBSCRIBE.",12))){
            putS(q,"cmd",cmd[0]=='S'?"SUBSCRIBE":"UNSUBSCRIBE");putS(q,"evt",evt+1);
        }else putS(q,"cmd",cmd);
        putS(q,"nonce",nonce);
        cJSON_AddItemToObject(q,"args",args?args:cJSON_CreateObject());
    }else{drop(q);q=args;}
    char *wire=cJSON_PrintUnformatted(q);
    if(cmd&&eq(cmd,"AUTHENTICATE")){
        char *v=cJSON_GetStringValue(get(args,"access_token"));if(v)SecureZeroMemory(v,strlen(v));
    }
    drop(q);
    int approving=cmd&&eq(cmd,"AUTHORIZE");
    ULONGLONG deadline=GetTickCount64()+(approving?90000:2400);
    int ok=wire&&active(j)&&frame(j,cmd?1:0,wire,(DWORD)strlen(wire),deadline);
    if(wire){SecureZeroMemory(wire,strlen(wire));cJSON_free(wire);}
    while(ok&&active(j)){
        DWORD h[2];
        if(!transfer(j,h,sizeof(h),0,deadline)||h[1]>2097152||h[0]==2)break;
        char *buf=malloc(h[1]+1);if(!buf)break;
        if(!transfer(j,buf,h[1],0,deadline)){free(buf);break;}
        buf[h[1]]=0;
        if(h[0]==3){ok=frame(j,4,buf,h[1],deadline);free(buf);continue;}
        cJSON *r=cJSON_Parse(buf);SecureZeroMemory(buf,h[1]);free(buf);if(!r)break;
        if(!cmd&&eq(str(r,"evt"),"READY"))return r;
        if(!cmd||!eq(str(r,"nonce"),nonce)){
#ifdef LIVE_SPEAKERS
            speakingDispatch(r);
#endif
            drop(r);continue;
        }
        if(eq(str(r,"evt"),"ERROR")){
            int code=num(get(r,"data"),"code");
            if(code==5003&&eq(cmd,"SELECT_VOICE_CHANNEL"))j->flags=-5003;
            if(code!=4006&&(eq(cmd,"TOGGLE_SCREENSHARE")||eq(cmd,"TOGGLE_VIDEO")))j->flags=-4002;
            if(approving)snprintf(j->note,sizeof(j->note),"Approval declined (%d). Open Connect Discord to check app access.",code);
            else if(eq(cmd,"AUTHENTICATE")||code==4006)note(j,"Discord authorization expired. Use Connect Discord on the PC.");
            else if(eq(cmd,"SET_VOICE_SETTINGS")||eq(cmd,"SET_USER_VOICE_SETTINGS"))
                snprintf(j->note,sizeof(j->note),"Voice change denied (%d). Check permissions and close other Discord controllers.",code);
            else snprintf(j->note,sizeof(j->note),"Discord rejected %s (%d). Check access.",cmd,code);
            if(eq(cmd,"AUTHENTICATE")||code==4006)resetPipe();
            drop(r);return NULL;
        }
        cJSON *d=cJSON_DetachItemFromObjectCaseSensitive(r,"data");drop(r);
        if(d)return d;
        break;
    }
    note(j,approving?"Approval timed out. Open Discord and reconnect.":"Discord stopped responding. Check Discord and try again.");resetPipe();return NULL;
}
static int openDiscord(Job *j,const char *app){
    resetPipe();
    for(int i=0;i<=9;i++){
        WCHAR name[72];swprintf(name,countof(name),L"\\\\.\\pipe\\discord-ipc-%d",i);
        pipeHandle=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
            FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,NULL);
        if(pipeHandle==INVALID_HANDLE_VALUE)continue;
        ULONG pid=0;
        if(GetNamedPipeServerProcessId(pipeHandle,&pid)&&discordProcess(pid))break;
        resetPipe();
    }
    if(pipeHandle==INVALID_HANDLE_VALUE){note(j,"Open Discord desktop first.");return 0;}
    cJSON *q=cJSON_CreateObject();putN(q,"v",1);putS(q,"client_id",app);
    cJSON *r=rpc(j,NULL,q);if(!r)return 0;drop(r);
    return 1;
}
#include "Authorization.h"
