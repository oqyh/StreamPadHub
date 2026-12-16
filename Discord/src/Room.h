#pragma once
#include "Rpc.h"
#include "Moderation.h"
static SRWLOCK rosterLock=SRWLOCK_INIT,sessionLock=SRWLOCK_INIT;
static char snapshot[SP_PANEL_CAPACITY];
static unsigned long long validUntil,permissionCheck;
static int canMove;
typedef struct {char id[24];int key;char name[97],picture[36],avatarGuild[24];int defaultAvatar;} Person;
typedef struct {Person people[128];int count;char channel[24],guild[24];} Roster;
static Roster roster;
static unsigned serial;
#ifdef LIVE_SPEAKERS
#include "Speakers.h"
#endif
static void clearMembers(void){
#ifdef LIVE_SPEAKERS
    talkers.count=0;talkers.refresh=0;publishActive(1);
#endif
    AcquireSRWLockExclusive(&rosterLock);*snapshot=0;validUntil=0;ReleaseSRWLockExclusive(&rosterLock);
    memset(&roster,0,sizeof(roster));canMove=0;permissionCheck=0;
}
static void roomStatus(const char *access,const char *message){
    clearMembers();
    cJSON *data=cJSON_CreateObject();putS(data,"access",access);putS(data,"hint",message);
    char *text=cJSON_PrintUnformatted(data);drop(data);
    AcquireSRWLockExclusive(&rosterLock);
    if(text&&strlen(text)<sizeof(snapshot)){
        strcpy(snapshot,text);
        validUntil=GetTickCount64()+(eq(access,"authorizing")?115000:9500);
    }
    ReleaseSRWLockExclusive(&rosterLock);cJSON_free(text);
}
static void memberSnapshot(StreamPadPanelEvent *event){
    AcquireSRWLockShared(&rosterLock);
    if(GetTickCount64()<validUntil&&*snapshot&&event->payload&&event->capacity>strlen(snapshot))strcpy(event->payload,snapshot);
    ReleaseSRWLockShared(&rosterLock);
}
static const char *memberId(const cJSON *v){return str(get(v,"user"),"id");}
static cJSON *findPerson(cJSON *room,const char *id){
    cJSON *v;cJSON_ArrayForEach(v,get(room,"voice_states"))if(eq(memberId(v),id))return v;
    return NULL;
}
static int newNumber(void){
    if(!serial){
        unsigned start=0;BCryptGenRandom(NULL,(PUCHAR)&start,sizeof(start),BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        serial=start%7999998+1;
    }
    serial=serial%7999998+1;return (int)serial;
}
static void shortText(cJSON *o,const char *key,const char *text){
    char label[97];size_t len=strlen(text);
    if(len>96){len=96;while(len&&((unsigned char)text[len]&192)==128)len--;}
    memcpy(label,text,len);label[len]=0;
    for(size_t i=0;i<len;i++)if((unsigned char)label[i]<32)label[i]=' ';
    putS(o,key,label);
}
static void publishRoom(Job *j,cJSON *r){
    const char *channel=str(r,"id"),*guild=str(r,"guild_id");
    if(!snow(channel)||!cJSON_IsArray(get(r,"voice_states"))){
        note(j,cJSON_IsNull(r)?"Join a voice channel in Discord.":"Voice members unavailable.");
        roomStatus("ready",j->note);return;
    }
    if(!eq(channel,roster.channel)||!eq(guild,roster.guild))clearMembers();
    Roster next={0};strcpy(next.channel,channel);if(snow(guild))strcpy(next.guild,guild);
    cJSON *data=cJSON_CreateObject(),*members=cJSON_AddArrayToObject(data,"members"),*v;
    putS(data,"access","ready");shortText(data,"name",*str(r,"name")?str(r,"name"):"Voice room");
    int total=0;
    cJSON_ArrayForEach(v,get(r,"voice_states")){
        const char *id=memberId(v);if(!snow(id))continue;
        ++total;if(next.count>=128)continue;
        Person *member=next.people+next.count++;strcpy(member->id,id);
        for(int i=0;i<roster.count;i++)if(eq(roster.people[i].id,id))member->key=roster.people[i].key;
        if(!member->key)member->key=newNumber();
        cJSON *o=cJSON_CreateObject(),*state=get(v,"voice_state"),*u=get(v,"user");
        cJSON_AddItemToArray(members,o);
        const char *nick=str(v,"nick");
        if(!*nick)nick=str(u,"global_name");
        if(!*nick)nick=str(u,"username");
        shortText(o,"name",*nick?nick:"Member");
#ifdef LIVE_SPEAKERS
        snprintf(member->name,sizeof(member->name),"%s",str(o,"name"));
        readAvatar(member,v,guild);
        avatarFields(o,member);
        putB(o,"talking",speakingIndex(id)>=0);
#endif
        putN(o,"key",member->key);putB(o,"self",eq(id,selfId));
        putB(o,"silent",flag(state,"self_mute")||flag(state,"mute"));
        putB(o,"deaf",flag(state,"self_deaf")||flag(state,"deaf"));
        putB(o,"muted",flag(v,"mute"));putB(o,"bot",flag(u,"bot"));
        int n=cJSON_IsNumber(get(v,"volume"))?num(v,"volume"):100;
        putN(o,"volume",n<0?0:n>200?200:n);
    }
    roster=next;
#ifdef LIVE_SPEAKERS
    publishActive(1);
#endif
    putB(data,"moderate",canMove);putN(data,"count",total);
    cJSON *limit=get(r,"user_limit");
    if(cJSON_IsNumber(limit)&&limit->valueint>0&&limit->valuedouble==limit->valueint)
        putN(data,"userLimit",limit->valueint);
    char *text=cJSON_PrintUnformatted(data);drop(data);
    AcquireSRWLockExclusive(&rosterLock);
    if(text&&strlen(text)<sizeof(snapshot)){strcpy(snapshot,text);validUntil=GetTickCount64()+9500;}
    else *snapshot=0;
    ReleaseSRWLockExclusive(&rosterLock);
    cJSON_free(text);
    snprintf(j->note,sizeof(j->note),"%d in voice%s",total,total>128?" · first 128 shown":"");
    if(*roster.guild&&GetTickCount64()>=permissionCheck){
        canMove=moderation(j,roster.guild,roster.channel,NULL);
        permissionCheck=GetTickCount64()+60000;
    }
}
static void muteRoom(Job *j,cJSON *room){
    const char *channel=str(room,"id");
    cJSON *states=get(room,"voice_states"),*v;
    if(!snow(channel)||!snow(selfId)||!cJSON_IsArray(states)){
        note(j,"Join a Discord voice channel first.");return;
    }
    int members=0,audible=0;
    cJSON_ArrayForEach(v,states){
        const char *id=memberId(v);
        if(!snow(id)||eq(id,selfId))continue;
        if(!cJSON_IsBool(get(v,"mute"))){note(j,"Discord did not report the local mute status.");return;}
        members++;if(!flag(v,"mute"))audible++;
    }
    if(!members){note(j,"No other members to mute.");return;}
    unsigned long long start=GetTickCount64(),checked=start;
    if(start-j->callTime>3500){note(j,"Request expired. Hold the pad again.");return;}
    int mute=audible>0,expected=mute?audible:members,done=0;
    cJSON *latest=NULL;
    cJSON_ArrayForEach(v,states){
        const char *id=memberId(v);
        if(!snow(id)||eq(id,selfId)||flag(v,"mute")==mute)continue;
        if(!active(j)||GetTickCount64()-start>=8000)break;
        if(GetTickCount64()-checked>=400){
            drop(latest);latest=rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL);
            if(!eq(str(latest,"id"),channel))break;
            checked=GetTickCount64();
        }
        if(latest&&!findPerson(latest,id))continue;
        cJSON *args=cJSON_CreateObject();
        if(!args||!putS(args,"user_id",id)||!putB(args,"mute",mute)){drop(args);break;}
        cJSON *reply=rpc(j,"SET_USER_VOICE_SETTINGS",args);
        if(!reply)break;
        drop(reply);done++;
    }
    drop(latest);
#ifdef LIVE_SPEAKERS
    talkers.refresh=0;
#endif
    if(done!=expected)snprintf(j->note,sizeof(j->note),"Updated %d of %d. Check Room Control.",done,expected);
    else note(j,mute?"Everyone muted for you.":"Everyone unmuted for you.");
}
static void roomAction(Job *j){
    if(!ensureRpc(j)){j->flags=-20;roomStatus("retry",j->note);return;}
#ifdef LIVE_SPEAKERS
    if(IS("desk-room")){
        drainSpeakers(j);
        if(pipeHandle==INVALID_HANDLE_VALUE)return;
        if(GetTickCount64()<talkers.refresh)return;
    }
#endif
    cJSON *room=rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL);
    if(!room){roomStatus("retry",j->note);return;}
    if(IS("memberMuteAll")){muteRoom(j,room);drop(room);return;}
    if(IS("desk-room")){
        publishRoom(j,room);
#ifdef LIVE_SPEAKERS
        if(talkers.on||GetTickCount64()>=talkers.retry)trackChannel(j,roster.channel);
        talkers.refresh=GetTickCount64()+1500;
        *j->note=0;
#endif
        drop(room);return;
    }
    int packed=atoi(j->value),key=packed/256,value=packed&255;
    const char *id="";
    for(int i=0;i<roster.count;i++)if(roster.people[i].key==key)id=roster.people[i].id;
    if(!*id||eq(selfId,id)||!eq(roster.channel,str(room,"id"))||!eq(roster.guild,str(room,"guild_id"))||
       !findPerson(room,id)||GetTickCount64()>=validUntil){
        note(j,"The room changed. Select the member again.");drop(room);return;
    }
    if(IS("memberDisconnect")){
        if(flag(get(findPerson(room,id),"user"),"bot")){drop(room);note(j,"Choose a voice member.");return;}
        drop(room);
        if(!canMove||value||!moderation(j,roster.guild,roster.channel,id)){
            note(j,"Disconnect unavailable. Check the room and Move Members access.");
            canMove=0;permissionCheck=0;
        }else note(j,"Disconnected from voice.");
        return;
    }
    drop(room);
    if((IS("memberMute")&&value>1)||value>200){note(j,"Invalid member setting.");return;}
    cJSON *a=cJSON_CreateObject();putS(a,"user_id",id);
    if(IS("memberMute"))putB(a,"mute",value);else putN(a,"volume",value);
    cJSON *r=rpc(j,"SET_USER_VOICE_SETTINGS",a);
    if(r){
#ifdef LIVE_SPEAKERS
        talkers.refresh=0;
#endif
        note(j,IS("memberMute")?(value?"Muted for you":"Unmuted for you"):"Volume updated");drop(r);
    }
}
#ifdef VOICE_FEEDBACK
static int validAppId(const char *id){return snow(id)&&strlen(id)>=15&&strlen(id)<=20;}
static int savedAppId(StreamPadEvent *e){
    char saved[SECRET_CAP]={0};
    *e->message=0;
    if(readSecret(APP_ID_KEY,saved)&&validAppId(saved))strcpy(e->message,saved);
    else if(readSecret(RPC_KEY,saved)){
        char *end=strchr(saved,':');
        if(end){
            *end=0;
            if(validAppId(saved))strcpy(e->message,saved);
        }
    }
    SecureZeroMemory(saved,sizeof(saved));
    return 0;
}
static void setupRoom(Job *j){
    if(j->remote||!j->panel){note(j,"Use Connect Discord on the PC.");return;}
    int forget=eq(j->value,"2");
    int saveOnly=eq(j->value,"3");
    if(!forget&&(!validAppId(j->target)||(!saveOnly&&!eq(j->value,"0")&&!eq(j->value,"1")))){
        note(j,"Enter the numeric Application ID.");return;
    }
    if(!forget&&!writeSecret(APP_ID_KEY,j->target)){
        note(j,"Could not save the ID. Check Windows Credential Manager.");
        SecureZeroMemory(j->target,sizeof(j->target));return;
    }
    resetPipe();retryAfter=0;failures=0;
    AcquireSRWLockExclusive(&lock);
    resetVoice();
    voice.access=2;
    ReleaseSRWLockExclusive(&lock);
    if(saveOnly){
        note(j,"Application ID saved.");
        SecureZeroMemory(j->target,sizeof(j->target));
        roomStatus("missing","Use Connect Discord on the PC.");
        return;
    }
    if(forget){
        int removed=CredDeleteW(RPC_KEY,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
        int erased=CredDeleteW(APP_ID_KEY,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
        removed=removed&&erased;
        note(j,removed?"Discord access and Application ID removed.":"Could not remove saved access or ID.");
        roomStatus(removed?"missing":"retry",j->note);return;
    }
    roomStatus("authorizing","Choose Authorize in Discord if prompted.");
    j->flags=eq(j->value,"1");
    connectDiscord(j);
    SecureZeroMemory(j->target,sizeof(j->target));
    if(!active(j))return;
    if(pipeHandle==INVALID_HANDLE_VALUE){
        AcquireSRWLockExclusive(&lock);
        voice.access=3;
        voice.retryUntil=GetTickCount64()+20000;
        snprintf(voice.notice,sizeof(voice.notice),"%.95s",j->note);voice.noticeUntil=voice.retryUntil;
        ReleaseSRWLockExclusive(&lock);
        roomStatus("retry",j->note);
    }
    else{
        AcquireSRWLockExclusive(&lock);voice.access=1;ReleaseSRWLockExclusive(&lock);
        roomStatus("ready","Connected. Checking your voice channel...");
    }
}
#endif
static void serviceJob(Job *j){
    AcquireSRWLockExclusive(&sessionLock);
    if(!active(j)){ReleaseSRWLockExclusive(&sessionLock);return;}
    if(IS("connect"))setupRoom(j);
    else if(IS("mute")||IS("deafen")||IS("desk-voice"))voiceJob(j);
    else if(!hasRpcAccount()){
        j->flags=-20;
        note(j,"Use Connect Discord on the PC.");
        if(GetTickCount64()<voice.retryUntil)roomStatus("retry",voice.notice);
        else roomStatus("missing",j->note);
    }else roomAction(j);
    if(!active(j)){clearMembers();resetPipe();}
    ReleaseSRWLockExclusive(&sessionLock);
}
static void endSession(void){
    if(TryAcquireSRWLockExclusive(&sessionLock)){
        clearMembers();resetPipe();ReleaseSRWLockExclusive(&sessionLock);
    }else{
        AcquireSRWLockExclusive(&rosterLock);*snapshot=0;ReleaseSRWLockExclusive(&rosterLock);
    }
}
