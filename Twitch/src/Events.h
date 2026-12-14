#pragma once
// EventSub uses its own connection and lifetime. Only user-initiated listening
// creates subscriptions. No chat history is saved to profiles or disk.
static SRWLOCK eventsLock=SRWLOCK_INIT;
static struct {
    unsigned generation;
    int live,chat,open,count,all;
    ULONGLONG until,lastPage;
    char state[48],alert[64],entries[4096][33];
} events;
static void shutdownService(void){
    AcquireSRWLockExclusive(&eventsLock);
    ++events.generation;events.live=events.chat=events.open=events.count=0;
    events.until=events.lastPage=0;events.state[0]=events.alert[0]=0;
    SecureZeroMemory(events.entries,sizeof(events.entries));
    ReleaseSRWLockExclusive(&eventsLock);
}
static int listening(unsigned id){
    AcquireSRWLockShared(&eventsLock);int live=events.live&&id==events.generation;
    ReleaseSRWLockShared(&eventsLock);return live;
}
static void receiveEvent(unsigned id,cJSON *payload){
    const char *kind=str(get(payload,"subscription"),"type");
    cJSON *event=get(payload,"event");const char *alert=NULL;
    AcquireSRWLockExclusive(&eventsLock);
    if(events.generation!=id)goto done;
    if(eq(kind,"channel.chat.message")){
        const char *msg=str(get(event,"message"),"text"),*user=str(event,"chatter_user_login");
        if(!_stricmp(msg,"!page")&&GetTickCount64()-events.lastPage>10000){alert="Page";events.lastPage=GetTickCount64();}
        if(events.open&&!_stricmp(msg,"!join")&&token(user,32)&&events.count<4096){
            for(int i=0;i<events.count;i++)if(!_stricmp(user,events.entries[i]))goto done;
            strcpy(events.entries[events.count++],user);
        }
    }else if(eq(kind,"channel.follow"))alert="Follow";
    else if(eq(kind,"channel.subscribe"))alert="Sub";
    else if(eq(kind,"channel.cheer"))alert="Bits";
    else if(eq(kind,"channel.channel_points_custom_reward_redemption.add"))alert="Reward";
    if(alert){strcpy(events.alert,alert);events.until=GetTickCount64()+8000;}
done:
    ReleaseSRWLockExclusive(&eventsLock);
}
static int subscribe(Job *j,Session *s,const char *session,const char *type){
    cJSON *q=cJSON_CreateObject(),*cond=cJSON_AddObjectToObject(q,"condition"),*transport=cJSON_AddObjectToObject(q,"transport");
    putS(q,"type",type);putS(q,"version",eq(type,"channel.follow")?"2":"1");
    putS(cond,"broadcaster_user_id",s->user);
    if(eq(type,"channel.follow"))putS(cond,"moderator_user_id",s->user);
    if(eq(type,"channel.chat.message"))putS(cond,"user_id",s->user);
    putS(transport,"method","websocket");putS(transport,"session_id",session);
    cJSON *r=api(j,s,L"POST","/helix/eventsub/subscriptions",q);int ok=r&&first(r,"data");
    drop(q);drop(r);return ok;
}
typedef struct {HMODULE self;unsigned id,epoch;int all;} Watch;
static DWORD WINAPI listener(void *arg){
    Watch w=*(Watch*)arg;free(arg);
    Job job={.epoch=w.epoch};Session s={0};
    HINTERNET h=NULL,c=NULL,ws=NULL;
    cJSON *welcome=NULL;
    if(!login(&job,&s))goto done;
    ws=wsOpen(L"eventsub.wss.twitch.tv",443,1,L"/ws?keepalive_timeout_seconds=10",&h,&c);
    if(!ws)goto done;
    DWORD timeout=18000;WinHttpSetOption(ws,WINHTTP_OPTION_RECEIVE_TIMEOUT,&timeout,sizeof(timeout));
    welcome=wsReceive(ws);
    const char *session=str(get(get(welcome,"payload"),"session"),"id");
    if(!*session)goto done;
    const char *types[]={"channel.chat.message","channel.follow","channel.subscribe","channel.cheer","channel.channel_points_custom_reward_redemption.add"};
    int total=w.all?5:1,ok=0,chatReady=0;
    for(int i=0;i<total&&listening(w.id);i++){
        if(subscribe(&job,&s,session,types[i])){ok++;if(!i)chatReady=1;}
    }
    if(!ok)goto done;
    AcquireSRWLockExclusive(&eventsLock);
    if(w.id==events.generation){
        events.chat=chatReady;
        snprintf(events.state,sizeof(events.state),"Live %d/%d",ok,total);
    }
    ReleaseSRWLockExclusive(&eventsLock);
    note(&job,"Reconnect");
    while(listening(w.id)){
        cJSON *m=wsReceive(ws);if(!m)break;
        const char *type=str(get(m,"metadata"),"message_type");
        if(eq(type,"notification"))receiveEvent(w.id,get(m,"payload"));
        int reset=eq(type,"session_reconnect")||eq(type,"revocation");
        drop(m);if(reset)break;
    }
done:
    drop(welcome);closeHttp(ws);closeHttp(c);closeHttp(h);SecureZeroMemory(&s,sizeof(s));
    AcquireSRWLockExclusive(&eventsLock);
    if(w.id==events.generation){
        events.live=events.chat=events.open=0;
        snprintf(events.state,sizeof(events.state),"%.46s",*job.note?job.note:"Reconnect");
    }
    ReleaseSRWLockExclusive(&eventsLock);
    FreeLibraryAndExitThread(w.self,0);return 0;
}
static int immediate(Job *j,unsigned event){
    if(!IS("pager")&&!IS("entries"))return -1;
    AcquireSRWLockExclusive(&eventsLock);
    int ok=1;
    if(IS("entries")){
        snprintf(j->note,sizeof(j->note),"%d joined",events.count);
    }else if(event!=SP_PRESS){
        note(j,GetTickCount64()<events.until?events.alert:*events.state?events.state:"Start alerts");
    }else if(events.live){
        events.generation++;events.live=events.chat=events.open=0;events.until=0;
        strcpy(events.state,"Stopped");note(j,"Stopped");
    }else{
        Watch *w=calloc(1,sizeof(*w));ok=0;
        if(w&&GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&events,&w->self)){
            w->all=eq(j->mode,"All");w->id=++events.generation;w->epoch=epoch;
            events.live=1;events.until=0;strcpy(events.state,"Starting...");
            HANDLE t=CreateThread(NULL,0,listener,w,0,NULL);
            if(t){ok=1;CloseHandle(t);}
            else{FreeLibrary(w->self);events.live=0;strcpy(events.state,"Retry");}
        }
        if(!ok)free(w);
        note(j,ok?"Starting alerts":"Cannot listen");
    }
    ReleaseSRWLockExclusive(&eventsLock);return !ok;
}
static void giveaway(Job *j,Session *s){
    char message[128]={0};unsigned gen;
    AcquireSRWLockExclusive(&eventsLock);gen=events.generation;
    if(eq(j->mode,"Open")){
        if(!events.live||!events.chat)note(j,"Start chat alerts");
        else if(events.open)note(j,"Already open");
        else{
            events.count=0;events.open=1;strcpy(message,"Giveaway open! Type !join to enter.");
        }
    }else if(eq(j->mode,"Close")){
        events.open=0;note(j,"Closed");
    }else if(eq(j->mode,"Draw")){
        if(!events.count)note(j,"No entries");
        else{
            ULONG random=0,bound=UINT32_MAX-(UINT32_MAX%(unsigned)events.count);
            do{
                if(BCryptGenRandom(NULL,(PUCHAR)&random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0){
                    note(j,"Retry");break;
                }
            }while(random>=bound);
            if(!*j->note){
                events.open=0;int index=random%events.count;
                snprintf(message,sizeof(message),"Congratulations @%s! You won the giveaway.",events.entries[index]);
                snprintf(j->note,sizeof(j->note),"@%s",events.entries[index]);
                events.count--;if(index!=events.count)memcpy(events.entries[index],events.entries[events.count],33);
            }
        }
    }
    ReleaseSRWLockExclusive(&eventsLock);
    if(*message&&!chat(j,s,message)&&eq(j->mode,"Open")){
        AcquireSRWLockExclusive(&eventsLock);if(gen==events.generation)events.open=0;ReleaseSRWLockExclusive(&eventsLock);
    }
}
