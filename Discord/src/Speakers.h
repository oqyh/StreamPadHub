#pragma once
static struct {
    char channel[24],active[128][24];
    int count,on;
    ULONGLONG retry,refresh;
} talkers;
static char recent[4096];

static int avatarHash(const char *hash){
    if(!strncmp(hash,"a_",2))hash+=2;
    return strlen(hash)==32&&strspn(hash,"0123456789abcdefABCDEF")==32;
}
static void readAvatar(Person *m,const cJSON *v,const char *guild){
    const cJSON *user=get(v,"user");
    const char *disc=str(user,"discriminator"),*hash=str(get(v,"member"),"avatar");
    int legacy=digits(disc)&&strlen(disc)<=4?atoi(disc):0;
    m->defaultAvatar=legacy?legacy%5:(int)((strtoull(m->id,NULL,10)>>22)%6);
    if(!avatarHash(hash))hash=str(get(v,"guild_member"),"avatar");
    if(!avatarHash(hash))hash=str(v,"guild_avatar");
    if(snow(guild)&&avatarHash(hash))strcpy(m->avatarGuild,guild);
    else hash=str(user,"avatar");
    if(avatarHash(hash))strcpy(m->picture,hash);
}
static void avatarFields(cJSON *out,const Person *m){
    putN(out,"defaultAvatar",m->defaultAvatar);
    if(!*m->picture)return;
    if(*m->avatarGuild)putS(out,"avatarGuild",m->avatarGuild);
    putS(out,"uid",m->id);putS(out,"photo",m->picture);
}
static int speakingIndex(const char *id){
    for(int i=0;i<talkers.count;i++)if(eq(talkers.active[i],id))return i;
    return -1;
}
static void publishActive(int freshRoster){
    cJSON *a=cJSON_CreateArray();
    int used=0;
    for(int i=0;i<talkers.count;i++){
        if(!freshRoster&&used>=SP_SPEAKER_LIMIT)break;
        for(int k=0;k<roster.count;k++){
            Person *p=roster.people+k;
            if(!eq(talkers.active[i],p->id))continue;
            if(used<SP_SPEAKER_LIMIT){
                cJSON *o=cJSON_CreateObject();cJSON_AddItemToArray(a,o);
                putN(o,"key",p->key);putS(o,"name",p->name);avatarFields(o,p);
            }
            if(freshRoster&&i!=used)strcpy(talkers.active[used],p->id);
            used++;break;
        }
    }
    if(freshRoster)talkers.count=used;
    char *json=used?cJSON_PrintUnformatted(a):NULL;drop(a);
    AcquireSRWLockExclusive(&rosterLock);
    if(json&&strlen(json)<sizeof(recent))strcpy(recent,json);else *recent=0;
    ReleaseSRWLockExclusive(&rosterLock);
    cJSON_free(json);
}
static void forgetSpeakers(void){
    memset(&talkers,0,sizeof(talkers));
    AcquireSRWLockExclusive(&rosterLock);*recent=0;ReleaseSRWLockExclusive(&rosterLock);
}
static void speakingDispatch(const cJSON *event){
    const char *evt=str(event,"evt");
    if(!*talkers.channel||!eq(str(event,"cmd"),"DISPATCH")||
        (!eq(evt,"SPEAKING_START")&&!eq(evt,"SPEAKING_STOP")))return;
    const cJSON *data=get(event,"data");
    const char *id=str(data,"user_id"),*channel=str(data,"channel_id");
    if(!snow(id)||(*channel&&!eq(channel,talkers.channel)))return;
    int i=speakingIndex(id),start=eq(evt,"SPEAKING_START");
    if((i>=0)==start)return;
    if(i>=0){
        if(i+1<talkers.count)memmove(talkers.active[i],talkers.active[i+1],(talkers.count-i-1)*24);
        talkers.count--;
    }
    if(start){
        if(talkers.count==128)talkers.count--;
        memmove(talkers.active[1],talkers.active[0],talkers.count*24);
        strcpy(talkers.active[0],id);talkers.count++;
    }
    publishActive(0);
}
#ifndef SPEAKER_TEST
static void speakerSnapshot(StreamPadPanelEvent *e){
    AcquireSRWLockShared(&rosterLock);
    if(GetTickCount64()<validUntil&&*recent&&e->payload&&e->capacity>strlen(recent))strcpy(e->payload,recent);
    ReleaseSRWLockShared(&rosterLock);
}
static void trackChannel(Job *j,const char *id){
    if(eq(talkers.channel,id)&&(talkers.on||!*id||GetTickCount64()<talkers.retry))return;
    const char *names[]={"SPEAKING_START","SPEAKING_STOP"};
    if(*talkers.channel){
        char old[24];strcpy(old,talkers.channel);forgetSpeakers();
        for(int i=0;i<2&&pipeHandle!=INVALID_HANDLE_VALUE;i++){
            cJSON *a=cJSON_CreateObject();putS(a,"channel_id",old);
            cJSON *r=rpc(j,i?"UNSUBSCRIBE.SPEAKING_STOP":"UNSUBSCRIBE.SPEAKING_START",a);
            if(!r){resetPipe();return;}drop(r);
        }
    }
    if(!snow(id)||pipeHandle==INVALID_HANDLE_VALUE)return;
    strcpy(talkers.channel,id);
    for(int i=0;i<2;i++){
        cJSON *a=cJSON_CreateObject();putS(a,"channel_id",id);
        char cmd[48];snprintf(cmd,sizeof(cmd),"SUBSCRIBE.%s",names[i]);
        cJSON *r=rpc(j,cmd,a);
        if(!r){
            if(i&&pipeHandle!=INVALID_HANDLE_VALUE){
                a=cJSON_CreateObject();putS(a,"channel_id",id);
                drop(rpc(j,"UNSUBSCRIBE.SPEAKING_START",a));
            }
            forgetSpeakers();talkers.retry=GetTickCount64()+30000;return;
        }
        drop(r);
    }
    talkers.on=1;
}
static void drainSpeakers(Job *j){
    for(int k=0;k<64&&active(j)&&talkers.on&&pipeHandle!=INVALID_HANDLE_VALUE;k++){
        DWORD h[2],n=0,available=0;
        if(!PeekNamedPipe(pipeHandle,h,sizeof(h),&n,&available,NULL)){resetPipe();break;}
        if(n<sizeof(h))break;
        if(h[1]>2097152||h[0]==2){resetPipe();break;}
        if(available<sizeof(h)+h[1])break;
        ULONGLONG end=GetTickCount64()+350;
        char *body=malloc(h[1]+1);if(!body)break;
        if(!transfer(j,h,sizeof(h),0,end)||!transfer(j,body,h[1],0,end)){free(body);resetPipe();break;}
        body[h[1]]=0;
        if(h[0]==3){if(!frame(j,4,body,h[1],end))resetPipe();}
        else if(h[0]==1){cJSON *event=cJSON_Parse(body);if(event)speakingDispatch(event);drop(event);}
        free(body);
    }
}
#endif
