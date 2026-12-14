#pragma once
// Voice disconnect only. Check both principals, the channel and both live
// voice states immediately before sending the one allowed member edit.
#define VOICE_MOVE (1ULL<<24)
#define VOICE_JOIN (1ULL<<20)
#define SEE_ROOM   (1ULL<<10)
static int hasRole(const cJSON *member,const char *id){
    const cJSON *r;
    cJSON_ArrayForEach(r,get(member,"roles"))if(cJSON_IsString(r)&&eq(r->valuestring,id))return 1;
    return 0;
}
static unsigned long long mask(const cJSON *v,const char *key){return strtoull(str(v,key),NULL,10);}
static int mayMove(const cJSON *guild,const cJSON *channel,const cJSON *member,const char *id){
    if(!snow(id)||!eq(id,str(get(member,"user"),"id"))||!cJSON_IsArray(get(member,"roles"))||
       !cJSON_IsArray(get(guild,"roles"))||!cJSON_IsArray(get(channel,"permission_overwrites"))||
       !eq(str(guild,"id"),str(channel,"guild_id")))return 0;
    if(eq(id,str(guild,"owner_id")))return 1;
    if(*str(member,"communication_disabled_until"))return 0;
    unsigned long long bits=0,allow[3]={0},deny[3]={0};
    const cJSON *v;
    cJSON_ArrayForEach(v,get(guild,"roles")){
        const char *r=str(v,"id");
        if(eq(r,str(guild,"id"))||hasRole(member,r))bits|=mask(v,"permissions");
    }
    if(bits&8)return 1;
    cJSON_ArrayForEach(v,get(channel,"permission_overwrites")){
        const char *r=str(v,"id");
        int group=num(v,"type")==1?(eq(r,id)?2:-1):eq(r,str(guild,"id"))?0:hasRole(member,r)?1:-1;
        if(group>=0){allow[group]|=mask(v,"allow");deny[group]|=mask(v,"deny");}
    }
    for(int i=0;i<3;i++)bits=(bits&~deny[i])|allow[i];
    return (bits&(VOICE_MOVE|VOICE_JOIN|SEE_ROOM))==(VOICE_MOVE|VOICE_JOIN|SEE_ROOM);
}
static int moderation(Job *j,const char *guild,const char *channel,const char *target){
    if(!snow(guild)||!snow(channel)||!snow(selfId)||(target&&(!snow(target)||eq(target,selfId))))return 0;
    char bot[SECRET_CAP]={0},auth[SECRET_CAP]={0},path[192];
    cJSON *me=NULL,*app=NULL,*g=NULL,*c=NULL,*a=NULL,*b=NULL,*from=NULL,*to=NULL,*reply=NULL;
    int allowed=0;
    if(!readSecret(BOT_KEY,bot)||!readSecret(RPC_KEY,auth))goto end;
    char *access=strchr(auth,':');if(!access)goto end;
    me=http(j,L"discord.com",L"GET","/api/v10/users/@me",access+1,"",NULL);
    if(!me||!eq(str(me,"id"),selfId))goto end;
#define BOTGET(path) httpAuth("Bot",j,L"discord.com",L"GET",path,bot,"",NULL)
    app=BOTGET("/api/v10/users/@me");
    const char *botId=str(app,"id");
    if(!snow(botId)||!flag(app,"bot")||(target&&eq(target,botId)))goto end;
    snprintf(path,sizeof(path),"/api/v10/guilds/%s",guild);g=BOTGET(path);
    if(!g||!eq(str(g,"id"),guild)||(target&&eq(target,str(g,"owner_id"))))goto end;
    snprintf(path,sizeof(path),"/api/v10/channels/%s",channel);c=BOTGET(path);
    if(!c||!eq(str(c,"id"),channel))goto end;
    snprintf(path,sizeof(path),"/api/v10/guilds/%s/members/%s",guild,selfId);a=BOTGET(path);
    if(!mayMove(g,c,a,selfId))goto end;
    snprintf(path,sizeof(path),"/api/v10/guilds/%s/members/%s",guild,botId);b=BOTGET(path);
    if(!mayMove(g,c,b,botId))goto end;
    if(!target){allowed=1;goto end;}
    snprintf(path,sizeof(path),"/api/v10/guilds/%s/voice-states/%s",guild,selfId);from=BOTGET(path);
    if(!eq(channel,str(from,"channel_id"))||!eq(selfId,str(from,"user_id")))goto end;
    snprintf(path,sizeof(path),"/api/v10/guilds/%s/voice-states/%s",guild,target);to=BOTGET(path);
    if(!eq(channel,str(to,"channel_id"))||!eq(target,str(to,"user_id"))||!active(j))goto end;
    snprintf(path,sizeof(path),"/api/v10/guilds/%s/members/%s",guild,target);
    cJSON *patch=cJSON_CreateObject();
    if(patch&&cJSON_AddNullToObject(patch,"channel_id"))
        reply=httpAuth("Bot",j,L"discord.com",L"PATCH",path,bot,"",patch);
    drop(patch);allowed=reply!=NULL;
#undef BOTGET
end:
    drop(me);drop(app);drop(g);drop(c);drop(a);drop(b);drop(from);drop(to);drop(reply);
    SecureZeroMemory(auth,sizeof(auth));SecureZeroMemory(bot,sizeof(bot));return allowed;
}
