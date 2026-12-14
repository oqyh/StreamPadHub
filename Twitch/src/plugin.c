// One Twitch integration for broadcast, chat, clips, giveaways and EventSub.
#define IMMEDIATE_ACTIONS
#include "../../Shared/Runtime.h"
#define KEY L"StreamPad/GoldKingZ/Twitch"
typedef struct {char access[SECRET_CAP],client[129],user[24];} Session;
static int login(Job *j,Session *s){
    if(!readSecret(KEY,s->access)){note(j,"Connect");return 0;}
    cJSON *r=http(j,L"id.twitch.tv",L"GET","/oauth2/validate",s->access,"",NULL);
    if(!r)return 0;
    const char *client=str(r,"client_id"),*user=str(r,"user_id");
    int ok=token(client,128)&&digits(user);
    if(ok){strcpy(s->client,client);strcpy(s->user,user);}
    else note(j,"Use user token");
    drop(r);return ok;
}
static cJSON *api(Job *j,Session *s,const WCHAR *verb,const char *path,cJSON *body){
    return http(j,L"api.twitch.tv",verb,path,s->access,s->client,body);
}
static int chat(Job *j,Session *s,const char *message){
    cJSON *q=cJSON_CreateObject();putS(q,"broadcaster_id",s->user);putS(q,"sender_id",s->user);putS(q,"message",message);
    cJSON *r=api(j,s,L"POST","/helix/chat/messages",q);drop(q);
    int ok=flag(first(r,"data"),"is_sent");if(r&&!ok)note(j,"Chat blocked");
    drop(r);return ok;
}
#include "Events.h"
static unsigned refreshMs(Job *j){return IS("desk-events")?1000:IS("desk-chat")?7500:IS("desk-stream")||IS("viewers")||IS("monitor")?30000:0;}
static const char *check(Job *j){
    if((IS("ban")||IS("unban")||IS("monitor"))&&!token(j->target,32))return "Enter the Twitch login without @.";
    if(IS("chat")&&(!*j->value||strlen(j->value)>2000))return "Enter a message of up to 500 characters.";
    if(IS("slow")&&!range(j->value,3,120))return "Slow mode accepts 3 to 120 seconds.";
    if(IS("followers")&&!range(j->value,0,129600))return "Choose 0 to 129600 minutes.";
    if(IS("delay")&&strcmp(j->value,"2")&&strcmp(j->value,"4")&&strcmp(j->value,"6"))return "Choose 2, 4 or 6 seconds.";
    if(IS("ad")&&(!range(j->value,30,180)||atoi(j->value)%30))return "Choose 30 to 180 seconds.";
    if(IS("marker")&&strlen(j->value)>140)return "Use a shorter description.";
    if(IS("ban")&&*j->value&&!range(j->value,0,1209600))return "Enter 0 for a ban or up to 1209600 seconds for a timeout.";
    return NULL;
}
static int settings(Job *j,Session *s){
    const char *name=IS("followers")?"follower_mode":IS("slow")?"slow_mode":IS("subs")?"subscriber_mode":
        IS("unique")?"unique_chat_mode":IS("emotes")?"emote_mode":IS("delay")?"non_moderator_chat_delay":NULL;
    if(!name)return 0;
    char url[192];snprintf(url,sizeof(url),"/helix/chat/settings?broadcaster_id=%s&moderator_id=%s",s->user,s->user);
    if(!eq(j->mode,"Toggle")&&!eq(j->mode,"On")&&!eq(j->mode,"Off")){note(j,"Choose a mode");return 1;}
    int on=eq(j->mode,"On");
    if(eq(j->mode,"Toggle")){
        cJSON *r=api(j,s,L"GET",url,NULL);
        if(!r)return 1;
        cJSON *v=get(first(r,"data"),name);
        if(!cJSON_IsBool(v)){drop(r);note(j,"Check access");return 1;}
        on=!cJSON_IsTrue(v);drop(r);
    }
    cJSON *d=cJSON_CreateObject();putB(d,name,on);
    if(on&&IS("followers"))putN(d,"follower_mode_duration",atoi(j->value));
    if(on&&IS("slow"))putN(d,"slow_mode_wait_time",atoi(j->value));
    if(on&&IS("delay"))putN(d,"non_moderator_chat_delay_duration",atoi(j->value));
    cJSON *r=api(j,s,L"PATCH",url,d);if(r)note(j,on?"On":"Off");drop(r);drop(d);return 1;
}
static void details(Job *j,Session *s){
    if(!*j->target&&!*j->value&&!*j->extra){note(j,"Fill settings");return;}
    cJSON *d=cJSON_CreateObject(),*r=NULL;char path[1600];
    if(*j->target)putS(d,"title",j->target);
    if(*j->value){
        char part[1400];
        if(!urlpart(j->value,part,sizeof(part))){note(j,"Long category");goto done;}
        snprintf(path,sizeof(path),"/helix/games?name=%s",part);
        r=api(j,s,L"GET",path,NULL);if(!r)goto done;
        const char *id=str(first(r,"data"),"id");
        if(!digits(id)){note(j,"No category");goto done;}
        putS(d,"game_id",id);drop(r);r=NULL;
    }
    if(*j->extra){
        cJSON *tags=cJSON_AddArrayToObject(d,"tags");
        char *tag=j->extra;
        while(tag&&*tag){
            char *next=strchr(tag,',');if(next)*next++=0;
            while(*tag==' ')tag++;
            size_t n=strlen(tag);while(n&&tag[n-1]==' ')tag[--n]=0;
            if(!n||strchr(tag,' ')||cJSON_GetArraySize(tags)>=10){note(j,"Check tags");goto done;}
            cJSON_AddItemToArray(tags,cJSON_CreateString(tag));tag=next;
        }
    }
    snprintf(path,sizeof(path),"/helix/channels?broadcaster_id=%s",s->user);
    r=api(j,s,L"PATCH",path,d);
done:
    drop(d);drop(r);
}
static void clips(Job *j,Session *s){
    char path[512],id[181]={0},link[240];cJSON *r=NULL;
    if(IS("latest")){
        // Twitch orders by views. Select the newest timestamp in the recent window.
        FILETIME ft;SYSTEMTIME t;ULARGE_INTEGER val;
        GetSystemTimeAsFileTime(&ft);val.LowPart=ft.dwLowDateTime;val.HighPart=ft.dwHighDateTime;
        val.QuadPart-=864000000000ULL;ft.dwLowDateTime=val.LowPart;ft.dwHighDateTime=val.HighPart;
        FileTimeToSystemTime(&ft,&t);
        snprintf(path,sizeof(path),"/helix/clips?broadcaster_id=%s&first=100&started_at=%04u-%02u-%02uT%02u:%02u:%02uZ",s->user,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
        r=api(j,s,L"GET",path,NULL);if(!r)return;
        const char *newest="";cJSON *clip;
        cJSON_ArrayForEach(clip,get(r,"data"))if(strcmp(str(clip,"created_at"),newest)>0&&token(str(clip,"id"),180)){
            newest=str(clip,"created_at");strcpy(id,str(clip,"id"));
        }
        if(!*id){note(j,"No clips today");drop(r);return;}
    }else{
        snprintf(path,sizeof(path),"/helix/clips?broadcaster_id=%s",s->user);
        r=api(j,s,L"POST",path,NULL);if(!r)return;
        const char *slug=str(first(r,"data"),"id");
        if(!token(slug,180)){drop(r);note(j,"No clip");return;}
        strcpy(id,slug);
    }
    drop(r);snprintf(link,sizeof(link),"https://clips.twitch.tv/%s",id);
    if(IS("latest")){note(j,browser(link)?"Opened":"Open failed");return;}
    if(IS("clipchat")){
        snprintf(path,sizeof(path),"/helix/clips?id=%s",id);
        for(int i=0;i<6&&active(j);i++){
            Sleep(1500);r=api(j,s,L"GET",path,NULL);if(!r)return;
            int ready=eq(str(first(r,"data"),"id"),id);drop(r);
            if(ready){if(chat(j,s,link))note(j,"Shared");return;}
        }
        note(j,"Clip pending");
    }else note(j,"Requested");
}
static void execute(Job *j,Session *s){
    if(IS("desk-chat")){
        char url[192];
        snprintf(url,sizeof(url),"/helix/chat/settings?broadcaster_id=%s&moderator_id=%s",s->user,s->user);
        cJSON *current=api(j,s,L"GET",url,NULL);
        if(!current)return;
        const cJSON *modes=first(current,"data");
        const char *keys[]={"slow_mode","subscriber_mode","follower_mode","emote_mode","unique_chat_mode","non_moderator_chat_delay"};
        int count=0;
        if(cJSON_IsObject(modes)&&cJSON_IsBool(get(modes,"slow_mode"))){
            j->flags=0;
            for(int i=0;i<6;i++)if(flag(modes,keys[i])){j->flags|=1<<i;count++;}
            snprintf(j->note,sizeof(j->note),"%d active",count);
        }else note(j,"Check access");
        drop(current);return;
    }
    if(settings(j,s))return;
    if(IS("chat")){if(chat(j,s,j->value))note(j,"Sent");return;}
    if(IS("details")){details(j,s);return;}
    if(IS("clip")||IS("clipchat")||IS("latest")){clips(j,s);return;}
    if(IS("giveaway")){giveaway(j,s);return;}
    cJSON *r=NULL,*d=cJSON_CreateObject();char path[512];
    if(IS("monitor")||IS("viewers")||IS("desk-stream")){
        if(IS("monitor")&&!j->poll){
            snprintf(path,sizeof(path),"https://www.twitch.tv/%.32s",j->target);
            if(!browser(path))note(j,"Open failed");
        }
        if(IS("monitor"))snprintf(path,sizeof(path),"/helix/streams?user_login=%.32s",j->target);
        else snprintf(path,sizeof(path),"/helix/streams?user_id=%s",s->user);
        r=api(j,s,L"GET",path,NULL);
        if(r){
            cJSON *stream=first(r,"data");
            if(!cJSON_IsArray(get(r,"data"))||(stream&&!cJSON_IsNumber(get(stream,"viewer_count"))))note(j,"Stream status unavailable");
            else if(!stream)note(j,"Offline");
            else if(IS("desk-stream"))snprintf(j->note,sizeof(j->note),"LIVE / %d watching",num(stream,"viewer_count"));
            else snprintf(j->note,sizeof(j->note),"%s%d",IS("monitor")?"LIVE ":"",num(stream,"viewer_count"));
        }
    }else if(IS("ad")){
        putS(d,"broadcaster_id",s->user);putN(d,"length",atoi(j->value));
        r=api(j,s,L"POST","/helix/channels/commercial",d);
    }else if(IS("marker")){
        putS(d,"user_id",s->user);if(*j->value)putS(d,"description",j->value);
        r=api(j,s,L"POST","/helix/streams/markers",d);
    }else if(IS("clear")){
        snprintf(path,sizeof(path),"/helix/moderation/chat?broadcaster_id=%s&moderator_id=%s",s->user,s->user);
        r=api(j,s,L"DELETE",path,NULL);
    }else if(IS("ban")||IS("unban")){
        snprintf(path,sizeof(path),"/helix/users?login=%.32s",j->target);r=api(j,s,L"GET",path,NULL);
        if(!r)goto done;
        const char *id=str(first(r,"data"),"id");
        if(!digits(id)){note(j,"Unknown user");goto done;}
        snprintf(path,sizeof(path),"/helix/moderation/bans?broadcaster_id=%s&moderator_id=%s%s%s",s->user,s->user,IS("unban")?"&user_id=":"",IS("unban")?id:"");
        cJSON *data=cJSON_AddObjectToObject(d,"data");putS(data,"user_id",id);
        if(IS("ban")&&atoi(j->value)>0)putN(data,"duration",atoi(j->value));
        if(*j->extra)putS(data,"reason",j->extra);
        drop(r);r=api(j,s,IS("ban")?L"POST":L"DELETE",path,IS("ban")?d:NULL);
    }else note(j,"Unknown action");
done:
    drop(d);drop(r);
}
static void run(Job *j){
    if(IS("desk-events")){
        AcquireSRWLockShared(&eventsLock);
        j->flags=(events.live?1:0)|(events.open?2:0);
        const char *status=GetTickCount64()<events.until?events.alert:
            events.open?"Open":*events.state?events.state:"Alerts off";
        snprintf(j->note,sizeof(j->note),"%.38s / %d entries",status,events.count);
        ReleaseSRWLockShared(&eventsLock);
        return;
    }
    if(IS("connect")){
        shutdownService();
        account(j,KEY,L"GoldKingZ   |   Twitch",L"Paste a Twitch user access token for your channel. Grant only the scopes listed for your pads in README.md. Renew it here when it expires.");return;
    }
    if(IS("dashboard")){note(j,browser("https://dashboard.twitch.tv/")?"Opened":"Open failed");return;}
    Session s={0};if(login(j,&s))execute(j,&s);SecureZeroMemory(&s,sizeof(s));
}
