#include "../../Shared/Runtime.h"

SP_PLUGIN_ALL(serviceEvent)

#define KEY L"StreamPad/GoldKingZ/YouTube"
static void shutdownService(void){}
static unsigned refreshMs(Job *j){return IS("desk-live")?30000:IS("viewers")?60000:0;}
static const char *check(Job *j){
    if(*j->target&&!token(j->target,64))return "Paste only the video ID, without the URL.";
    if((IS("start")||IS("stop"))&&!*j->target)return "Enter a broadcast ID to change its status.";
    if(IS("chat")&&(!*j->value||strlen(j->value)>800))return "Enter a chat message of up to 200 characters.";
    if(IS("ad")&&!range(j->value,1,360))return "Use a duration of 1 to 360 seconds.";
    return NULL;
}
static void run(Job *j){
    if(IS("connect")){account(j,KEY,L"GoldKingZ   |   YouTube Live",L"Paste a YouTube Data API OAuth access token for the channel. Use youtube.force-ssl permissions. Renew it here when it expires.");return;}
    char path[512];
    if(IS("studio")){
        if(*j->target)snprintf(path,sizeof(path),"https://studio.youtube.com/video/%s/livestreaming",j->target);
        else strcpy(path,"https://studio.youtube.com/");
        note(j,browser(path)?"Opened":"Open failed");return;
    }
    char access[SECRET_CAP];if(!readSecret(KEY,access)){note(j,"Connect");return;}
    const WCHAR *host=L"www.googleapis.com";
    cJSON *r=NULL,*out=NULL,*payload=NULL;
    char video[65];
    if(*j->target&&!token(j->target,sizeof(video)-1)){note(j,"Check video ID");goto done;}
    strcpy(video,j->target);
    if(!*video){
        r=http(j,host,L"GET","/youtube/v3/liveBroadcasts?part=snippet&broadcastStatus=active&broadcastType=all&maxResults=2",access,"",NULL);
        if(!r)goto done;
        if(!cJSON_IsArray(get(r,"items"))){note(j,"Broadcast list unavailable");goto done;}
        const char *id=str(first(r,"items"),"id");
        if(cJSON_GetArraySize(get(r,"items"))>1){note(j,"Choose video");goto done;}
        if(!token(id,64)){note(j,"Offline");goto done;}
        strcpy(video,id);drop(r);r=NULL;
    }
    if(IS("chat")||IS("viewers")||IS("desk-live")){
        snprintf(path,sizeof(path),"/youtube/v3/videos?part=liveStreamingDetails&id=%s",video);
        r=http(j,host,L"GET",path,access,"",NULL);if(!r)goto done;
        cJSON *details=get(first(r,"items"),"liveStreamingDetails");
        if(!cJSON_IsObject(details)){note(j,"Check video ID and access");goto done;}
        if(IS("desk-live")){
            const char *v=str(details,"concurrentViewers");
            int live=*str(details,"actualStartTime")&&!*str(details,"actualEndTime");
            j->flags=live?1:0;
            if(live&&digits(v))snprintf(j->note,sizeof(j->note),"LIVE / %.20s watching",v);
            else note(j,live?"LIVE":*str(details,"actualEndTime")?"Ended":"Not live");
            goto done;
        }
        if(IS("viewers")){
            const char *v=str(details,"concurrentViewers");note(j,digits(v)?v:"No count");goto done;
        }
        const char *chat=str(details,"activeLiveChatId");
        if(!*chat){note(j,"Chat offline");goto done;}
        payload=cJSON_CreateObject();cJSON *s=cJSON_AddObjectToObject(payload,"snippet");
        putS(s,"liveChatId",chat);putS(s,"type","textMessageEvent");
        putS(cJSON_AddObjectToObject(s,"textMessageDetails"),"messageText",j->value);
        strcpy(path,"/youtube/v3/liveChat/messages?part=snippet");
    }else if(IS("ad")){
        snprintf(path,sizeof(path),"/youtube/v3/liveBroadcasts/cuepoint?id=%s",video);
        payload=cJSON_CreateObject();putS(payload,"cueType","cueTypeAd");putN(payload,"durationSecs",atoi(j->value));
    }else if(IS("start")||IS("stop")){
        snprintf(path,sizeof(path),"/youtube/v3/liveBroadcasts/transition?part=status&id=%s&broadcastStatus=%s",video,IS("start")?"live":"complete");
    }else{note(j,"Unknown action");goto done;}
    out=http(j,host,L"POST",path,access,"",payload);
    if(out)note(j,IS("chat")?"Sent":"Accepted");
done:
    drop(out);drop(r);drop(payload);SecureZeroMemory(access,sizeof(access));
}
