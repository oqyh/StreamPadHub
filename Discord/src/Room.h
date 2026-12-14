#pragma once
#include "Rpc.h"
#include "Moderation.h"
static SRWLOCK rosterLock=SRWLOCK_INIT,sessionLock=SRWLOCK_INIT;
static char snapshot[SP_PANEL_CAPACITY];
static unsigned long long validUntil,permissionCheck;
static int canMove;
typedef struct {char id[24];int key;} Person;
typedef struct {Person people[128];int count;char channel[24],guild[24];} Roster;
static Roster roster;
static unsigned serial;
static void clearMembers(void){
    AcquireSRWLockExclusive(&rosterLock);*snapshot=0;validUntil=0;ReleaseSRWLockExclusive(&rosterLock);
    memset(&roster,0,sizeof(roster));canMove=0;permissionCheck=0;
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
        clearMembers();note(j,cJSON_IsNull(r)?"Join a voice room in Discord.":"Voice members unavailable.");return;
    }
    if(!eq(channel,roster.channel)||!eq(guild,roster.guild))clearMembers();
    Roster next={0};strcpy(next.channel,channel);if(snow(guild))strcpy(next.guild,guild);
    cJSON *data=cJSON_CreateObject(),*members=cJSON_AddArrayToObject(data,"members"),*v;
    shortText(data,"name",*str(r,"name")?str(r,"name"):"Voice room");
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
        if(!*nick)nick=str(u,"global_name");if(!*nick)nick=str(u,"username");
        shortText(o,"name",*nick?nick:"Member");
        putN(o,"key",member->key);putB(o,"self",eq(id,selfId));
        putB(o,"silent",flag(state,"self_mute")||flag(state,"mute"));
        putB(o,"deaf",flag(state,"self_deaf")||flag(state,"deaf"));
        putB(o,"muted",flag(v,"mute"));putB(o,"bot",flag(u,"bot"));
        int n=cJSON_IsNumber(get(v,"volume"))?num(v,"volume"):100;
        putN(o,"volume",n<0?0:n>200?200:n);
    }
    roster=next;
    putB(data,"moderate",canMove);putN(data,"count",total);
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
static void roomAction(Job *j){
    if(!ensureRpc(j)){clearMembers();return;}
    cJSON *room=rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL);
    if(!room){clearMembers();return;}
    if(IS("desk-room")){publishRoom(j,room);drop(room);return;}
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
    if(r){note(j,IS("memberMute")?(value?"Muted for you":"Unmuted for you"):"Volume updated");drop(r);}
}
static void serviceJob(Job *j){
    AcquireSRWLockExclusive(&sessionLock);
    if(!active(j)){ReleaseSRWLockExclusive(&sessionLock);return;}
    if(IS("connect")||IS("moderator")){
        if(j->remote)note(j,"Set up on PC");
        else{
            clearMembers();
            if(IS("connect")){
                resetPipe();
                account(j,RPC_KEY,L"GoldKingZ   |   Connect Discord",L"Application ID:OAuth access token (RPC + identify). Use a Discord-approved app or tester account. Never enter your Discord login token.");
                if(active(j)&&eq(j->note,"Saved"))ensureRpc(j);
            }else account(j,BOT_KEY,L"GoldKingZ   |   Voice moderation",L"Optional dedicated bot token for your server. Requires Move Members. Do not share it. Forget disables disconnect.");
        }
    }else if(IS("mute")||IS("deafen"))toggleVoice(j);
    else roomAction(j);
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
