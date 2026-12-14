// OBS WebSocket v5 on loopback. No remote address is accepted from a profile.
#define OBS_SCENE_PANEL
#include "../../Shared/Runtime.h"
#include <shlobj.h>
#define KEY L"StreamPad/GoldKingZ/OBS"
static void shutdownService(void){}
static unsigned refreshMs(Job *j){return IS("desk-input")||IS("desk-scenes")?1200:IS("desk-studio")?2400:IS("status")?5000:0;}
static const char *check(Job *j){
    if((IS("scene")||IS("preview")||IS("collection")||IS("source")||IS("mute")||
        IS("media")||IS("filter")||IS("transition")||IS("volume"))&&!*j->target)return "Enter the exact name from OBS.";
    if((IS("source")||IS("filter"))&&!*j->value)return "Enter both names from OBS.";
    if(IS("volume")&&!range(j->value,0,100))return "Use 0 to 100 percent.";
    return NULL;
}
static int digest(const char *s,const char *salt,char out[64]){
    BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE h=NULL;BYTE hash[32];DWORD n=64;
    int ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&
       BCryptCreateHash(alg,&h,NULL,0,NULL,0,0)>=0&&
       BCryptHashData(h,(PUCHAR)s,(ULONG)strlen(s),0)>=0&&
       BCryptHashData(h,(PUCHAR)salt,(ULONG)strlen(salt),0)>=0&&
       BCryptFinishHash(h,hash,32,0)>=0&&
       CryptBinaryToStringA(hash,32,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,out,&n);
    if(h)BCryptDestroyHash(h);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    SecureZeroMemory(hash,sizeof(hash));return ok;
}
static int identify(Job *j,HINTERNET ws){
    cJSON *hello=wsReceive(ws),*auth=get(get(hello,"d"),"authentication");
    cJSON *o=cJSON_CreateObject(),*d=cJSON_AddObjectToObject(o,"d");
    putN(o,"op",1);putN(d,"rpcVersion",1);putN(d,"eventSubscriptions",0);
    int ok=cJSON_IsNumber(get(hello,"op"))&&num(hello,"op")==0;
    if(ok&&auth){
        char secret[SECRET_CAP]={0},tmp[64]={0},answer[64]={0};
        ok=readSecret(KEY,secret)&&digest(secret,str(auth,"salt"),tmp)&&digest(tmp,str(auth,"challenge"),answer);
        if(ok)putS(d,"authentication",answer);else note(j,"Set password");
        SecureZeroMemory(secret,sizeof(secret));SecureZeroMemory(tmp,sizeof(tmp));
    }
    drop(hello);cJSON *reply=ok&&wsSend(ws,o)?wsReceive(ws):NULL;
    ok=num(reply,"op")==2;
    if(!ok&&!*j->note)note(j,"Check OBS login");
    drop(o);drop(reply);return ok;
}
// Consumes request data and returns owned response data, including empty successes.
static cJSON *call(Job *j,HINTERNET ws,const char *type,cJSON *data){
    cJSON *o=cJSON_CreateObject(),*d=cJSON_AddObjectToObject(o,"d");
    putN(o,"op",6);putS(d,"requestId","pad");putS(d,"requestType",type);
    if(data)cJSON_AddItemToObject(d,"requestData",data);
    cJSON *r=active(j)&&wsSend(ws,o)?wsReceive(ws):NULL;drop(o);
    cJSON *body=get(r,"d"),*status=get(body,"requestStatus"),*result=NULL;
    if(num(r,"op")==7&&eq(str(body,"requestId"),"pad")&&flag(status,"result")){
        result=cJSON_DetachItemFromObjectCaseSensitive(body,"responseData");
        if(!result)result=cJSON_CreateObject();
    }else if(!r)note(j,"OBS offline");
    else snprintf(j->note,sizeof(j->note),"OBS %d",num(status,"code"));
    drop(r);return result;
}
static void execute(Job *j,HINTERNET ws){
    const char *type=NULL;
    cJSON *d=cJSON_CreateObject(),*r=NULL;
    if(IS("desk-scenes")){
        r=call(j,ws,"GetSceneList",NULL);if(!r)goto done;
        const char *scene=str(r,j->preview?"currentPreviewSceneName":"currentProgramSceneName");
        const char *names[]={j->target,j->value,j->extra,j->mode};
        j->flags=0;
        if(*scene)for(int i=0;i<4;i++)if(eq(scene,names[i]))j->flags|=1<<i;
        note(j,j->preview?(*scene?"Preview":"Enable Studio Mode in OBS"):"Program");
        goto done;
    }else if(IS("desk-input")){
        if(!*j->target){note(j,"Choose an input");goto done;}
        putS(d,"inputName",j->target);
        r=call(j,ws,"GetInputVolume",cJSON_Duplicate(d,1));
        if(!r)goto done;
        const cJSON *v=get(r,"inputVolumeMul");
        if(!cJSON_IsNumber(v)){note(j,"No audio level");goto done;}
        double volume=v->valuedouble;drop(r);
        r=call(j,ws,"GetInputMute",cJSON_Duplicate(d,1));if(!r)goto done;
        j->level=volume>=1.0?100:volume<=0?0:(int)(volume*100+.5);
        if(!cJSON_IsBool(get(r,"inputMuted"))){note(j,"Mute state unavailable");goto done;}
        j->flags=flag(r,"inputMuted")?1:0;
        note(j,j->flags?"Muted":volume>1?"Above 100%":"Sound on");goto done;
    }else if(IS("desk-studio")){
        r=call(j,ws,"GetStreamStatus",NULL);if(!r)goto done;
        if(!cJSON_IsBool(get(r,"outputActive"))){note(j,"Status unavailable");goto done;}
        int flags=flag(r,"outputActive");drop(r);
        r=call(j,ws,"GetRecordStatus",NULL);if(!r)goto done;
        if(!cJSON_IsBool(get(r,"outputActive"))){note(j,"Status unavailable");goto done;}
        if(flag(r,"outputActive"))flags|=2;
        if(flag(r,"outputPaused"))flags|=4;
        drop(r);r=call(j,ws,"GetReplayBufferStatus",NULL);if(!r)goto done;
        if(!cJSON_IsBool(get(r,"outputActive"))){note(j,"Status unavailable");goto done;}
        if(flag(r,"outputActive"))flags|=8;
        j->flags=flags;
        snprintf(j->note,sizeof(j->note),"%s%s",flags&1?"LIVE":"Offline",flags&4?" / Paused":flags&2?" / REC":"");
        goto done;
    }else if(IS("record"))type="ToggleRecord";
    else if(IS("pause"))type="ToggleRecordPause";
    else if(IS("stream"))type="ToggleStream";
    else if(IS("replay"))type="ToggleReplayBuffer";
    else if(IS("save"))type="SaveReplayBuffer";
    else if(IS("take"))type="TriggerStudioModeTransition";
    else if(IS("chapter")){type="CreateRecordChapter";if(*j->target)putS(d,"chapterName",j->target);}
    else if(IS("scene")||IS("preview")){
        type=IS("scene")?"SetCurrentProgramScene":"SetCurrentPreviewScene";putS(d,"sceneName",j->target);
    }else if(IS("collection")){type="SetCurrentSceneCollection";putS(d,"sceneCollectionName",j->target);}
    else if(IS("transition")){type="SetCurrentSceneTransition";putS(d,"transitionName",j->target);}
    else if(IS("mute")){type="ToggleInputMute";putS(d,"inputName",j->target);}
    else if(IS("volume")){
        type="SetInputVolume";putS(d,"inputName",j->target);putN(d,"inputVolumeMul",atoi(j->value)/100.0);
    }else if(IS("media")){
        const char *actions[]={"PLAY","PAUSE","STOP","RESTART","NEXT","PREVIOUS"};
        for(int i=0;i<6;i++)if(eq(actions[i],j->mode)){
            char a[68];snprintf(a,sizeof(a),"OBS_WEBSOCKET_MEDIA_INPUT_ACTION_%s",actions[i]);
            type="TriggerMediaInputAction";putS(d,"inputName",j->target);putS(d,"mediaAction",a);
        }
    }else if(IS("studio")){
        r=call(j,ws,"GetStudioModeEnabled",NULL);if(!r)goto done;
        if(!cJSON_IsBool(get(r,"studioModeEnabled"))){note(j,"Studio state unavailable");goto done;}
        type="SetStudioModeEnabled";putB(d,"studioModeEnabled",!flag(r,"studioModeEnabled"));
    }else if(IS("source")||IS("filter")){
        if(IS("source")){
            cJSON *q=cJSON_CreateObject();putS(q,"sceneName",j->target);putS(q,"sourceName",j->value);
            r=call(j,ws,"GetSceneItemId",q);if(!r)goto done;
            if(!cJSON_IsNumber(get(r,"sceneItemId"))||num(r,"sceneItemId")<0){note(j,"Scene item unavailable");goto done;}
            putS(d,"sceneName",j->target);putN(d,"sceneItemId",num(r,"sceneItemId"));drop(r);
        }else{putS(d,"sourceName",j->target);putS(d,"filterName",j->value);}
        r=call(j,ws,IS("source")?"GetSceneItemEnabled":"GetSourceFilter",cJSON_Duplicate(d,1));
        if(!r)goto done;
        const char *field=IS("source")?"sceneItemEnabled":"filterEnabled";
        if(!cJSON_IsBool(get(r,field))){note(j,"State unavailable");goto done;}
        type=IS("source")?"SetSceneItemEnabled":"SetSourceFilterEnabled";
        putB(d,field,!flag(r,field));
    }else if(IS("screenshot")){
        WCHAR pictures[MAX_PATH];char dir[1024],path[1280];SYSTEMTIME t;GetLocalTime(&t);
        if(FAILED(SHGetFolderPathW(NULL,CSIDL_MYPICTURES|CSIDL_FLAG_CREATE,NULL,0,pictures))||
          !WideCharToMultiByte(CP_UTF8,0,pictures,-1,dir,sizeof(dir),NULL,NULL)){note(j,"No Pictures");goto done;}
        snprintf(path,sizeof(path),"%s\\StreamPad-%04d%02d%02d-%02d%02d%02d-%03d.png",dir,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
        if(!*j->target){r=call(j,ws,"GetCurrentProgramScene",NULL);if(!r)goto done;}
        type="SaveSourceScreenshot";putS(d,"sourceName",*j->target?j->target:str(r,"currentProgramSceneName"));
        putS(d,"imageFormat","png");putS(d,"imageFilePath",path);
    }else if(IS("status")){
        r=call(j,ws,eq(j->mode,"Record")?"GetRecordStatus":eq(j->mode,"Replay")?"GetReplayBufferStatus":"GetStreamStatus",NULL);
        if(r&&!cJSON_IsBool(get(r,"outputActive")))note(j,"Status unavailable");
        else if(r)note(j,flag(r,"outputPaused")?"Paused":!flag(r,"outputActive")?"Off":eq(j->mode,"Stream")?"LIVE":"On");
        goto done;
    }
    if(!type){note(j,"Check settings");goto done;}
    drop(r);r=call(j,ws,type,d);d=NULL;
    if(r){
        if(get(r,"outputActive"))note(j,flag(r,"outputActive")?"On":"Off");
        if(get(r,"inputMuted"))note(j,flag(r,"inputMuted")?"Muted":"Sound on");
        if(get(r,"outputPaused"))note(j,flag(r,"outputPaused")?"Paused":"Recording");
    }
done:
    drop(r);drop(d);
}
static void run(Job *j){
    if(IS("connect")){account(j,KEY,L"GoldKingZ   |   OBS Studio",L"Enable WebSocket Server in OBS under Tools. Paste the password for localhost on port 4455. Leave this pad unused if authentication is disabled.");return;}
    HINTERNET h=NULL,c=NULL,ws=wsOpen(L"127.0.0.1",4455,0,L"/",&h,&c);
    if(!ws)note(j,"OBS offline");
    else if(identify(j,ws))execute(j,ws);
    closeHttp(ws);closeHttp(c);closeHttp(h);
}
