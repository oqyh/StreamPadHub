#pragma once
// One Discord IPC session on the service worker. Never read a Discord session
// token. Only a user-authorized application access token can be used here.
#define RPC_KEY L"StreamPad/GoldKingZ/DiscordRPC"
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
static void resetPipe(void){
    if(pipeHandle!=INVALID_HANDLE_VALUE)CloseHandle(pipeHandle);
    pipeHandle=INVALID_HANDLE_VALUE;*selfId=0;
}
static int transfer(void *bytes,DWORD size,int writing,ULONGLONG end){
    char *p=bytes;
    while(size){
        ULONGLONG now=GetTickCount64();if(now>=end)return 0;
        OVERLAPPED ov={0};ov.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);if(!ov.hEvent)return 0;
        DWORD done=0;
        BOOL ok=writing?WriteFile(pipeHandle,p,size,&done,&ov):ReadFile(pipeHandle,p,size,&done,&ov);
        if(!ok&&GetLastError()==ERROR_IO_PENDING){
            if(WaitForSingleObject(ov.hEvent,(DWORD)(end-now))!=WAIT_OBJECT_0){
                CancelIoEx(pipeHandle,&ov);GetOverlappedResult(pipeHandle,&ov,&done,TRUE);
            }else ok=GetOverlappedResult(pipeHandle,&ov,&done,FALSE);
        }
        CloseHandle(ov.hEvent);
        if(!ok||!done)return 0;
        size-=done;p+=done;
    }
    return 1;
}
static int frame(DWORD opcode,char *body,DWORD size,ULONGLONG end){
    DWORD header[]={opcode,size};
    return transfer(header,sizeof(header),1,end)&&transfer(body,size,1,end);
}
static cJSON *rpc(Job *j,const char *cmd,cJSON *args){
    char nonce[24];snprintf(nonce,sizeof(nonce),"sp-%u",++sequence);
    cJSON *q=cJSON_CreateObject();
    if(cmd){
        putS(q,"cmd",cmd);putS(q,"nonce",nonce);
        cJSON_AddItemToObject(q,"args",args?args:cJSON_CreateObject());
    }else{drop(q);q=args;}
    char *wire=cJSON_PrintUnformatted(q);
    if(cmd&&eq(cmd,"AUTHENTICATE")){
        char *v=cJSON_GetStringValue(get(args,"access_token"));if(v)SecureZeroMemory(v,strlen(v));
    }
    drop(q);
    ULONGLONG deadline=GetTickCount64()+3200;
    int ok=wire&&active(j)&&frame(cmd?1:0,wire,(DWORD)strlen(wire),deadline);
    if(wire){SecureZeroMemory(wire,strlen(wire));cJSON_free(wire);}
    while(ok&&active(j)){
        DWORD h[2];
        if(!transfer(h,sizeof(h),0,deadline)||h[1]>2097152||h[0]==2)break;
        char *buf=malloc(h[1]+1);if(!buf)break;
        if(!transfer(buf,h[1],0,deadline)){free(buf);break;}
        buf[h[1]]=0;
        if(h[0]==3){ok=frame(4,buf,h[1],deadline);free(buf);continue;}
        cJSON *r=cJSON_Parse(buf);free(buf);if(!r)break;
        if(!cmd&&eq(str(r,"evt"),"READY"))return r;
        if(!cmd||!eq(str(r,"nonce"),nonce)){drop(r);continue;}
        if(eq(str(r,"evt"),"ERROR")){
            int code=num(get(r,"data"),"code");
            snprintf(j->note,sizeof(j->note),"Discord rejected %s (%d). Check access.",cmd,code);
            if(eq(cmd,"AUTHENTICATE")||code==4006)resetPipe();
            drop(r);return NULL;
        }
        cJSON *d=cJSON_DetachItemFromObjectCaseSensitive(r,"data");drop(r);
        if(d)return d;
        break;
    }
    note(j,"Discord connection lost. Reopen the desktop app.");resetPipe();return NULL;
}
static int ensureRpc(Job *j){
    if(pipeHandle!=INVALID_HANDLE_VALUE)return 1;
    char secret[SECRET_CAP]={0};int ok=0;
    if(!readSecret(RPC_KEY,secret)){note(j,"Run Connect Discord on the PC.");return 0;}
    char *token=strchr(secret,':');
    if(token)*token++=0;
    if(!token||!*token||!snow(secret)||!headerSafe(token)){
        note(j,"Use application ID and OAuth token in Connect Discord.");goto done;
    }
    for(int i=0;i<=9;i++){
        WCHAR name[72];swprintf(name,countof(name),L"\\\\.\\pipe\\discord-ipc-%d",i);
        pipeHandle=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
            FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,NULL);
        if(pipeHandle==INVALID_HANDLE_VALUE)continue;
        ULONG pid=0;
        if(GetNamedPipeServerProcessId(pipeHandle,&pid)&&discordProcess(pid))break;
        resetPipe();
    }
    if(pipeHandle==INVALID_HANDLE_VALUE){note(j,"Open Discord desktop first.");goto done;}
    cJSON *q=cJSON_CreateObject();putN(q,"v",1);putS(q,"client_id",secret);
    cJSON *r=rpc(j,NULL,q);if(!r)goto done;drop(r);
    q=cJSON_CreateObject();putS(q,"access_token",token);
    r=rpc(j,"AUTHENTICATE",q);if(!r)goto done;
    const char *id=str(get(r,"user"),"id");
    if(snow(id)&&eq(str(get(r,"application"),"id"),secret)){
        strcpy(selfId,id);note(j,"Discord connected");ok=1;
    }else note(j,"Discord identity unavailable. Check application and scopes.");
    drop(r);
done:
    SecureZeroMemory(secret,sizeof(secret));if(!ok)resetPipe();return ok;
}
static int toggleVoice(Job *j){
    if(!ensureRpc(j))return 0;
    cJSON *r=rpc(j,"GET_VOICE_SETTINGS",NULL);if(!r)return 0;
    const char *field=IS("mute")?"mute":"deaf";
    if(!cJSON_IsBool(get(r,field))){drop(r);note(j,"Voice status unavailable");return 0;}
    int change=!flag(r,field);drop(r);cJSON *a=cJSON_CreateObject();putB(a,field,change);
    r=rpc(j,"SET_VOICE_SETTINGS",a);if(!r)return 0;
    int ok=cJSON_IsBool(get(r,field))&&flag(r,field)==change;
    note(j,ok?(IS("mute")?(change?"Mic muted":"Mic unmuted"):(change?"Deafened":"Undeafened")):"Check voice settings");
    drop(r);return ok;
}
