#pragma once
typedef struct {
    VoicePair pair;
    int reading,changing,source,readError,cameraDisabled;
    int access,inCall,sharing,video,callKnown;
    ULONGLONG desktopWatch,cameraWatch,cameraDue,cameraExpiry,callWatch,callDue,callExpiry,retryUntil;
    ULONGLONG due,expires,noticeUntil;
    char notice[100];
} VoiceCache;
static VoiceCache voice;
static int cameraBlocked(void){
    AcquireSRWLockShared(&lock);
    int disabled=voice.cameraDisabled&&GetTickCount64()<voice.cameraExpiry;
    ReleaseSRWLockShared(&lock);return disabled;
}
static void resetVoice(void){voice=(VoiceCache){.pair=UNKNOWN_PAIR};}
static int hasRpcAccount(void){
    if(pipeHandle!=INVALID_HANDLE_VALUE)return 1;
    char secret[SECRET_CAP];
    int present=readSecret(RPC_KEY,secret);
    if(present){
        char *end=strchr(secret,':');
        if(end)*end=0;
        present=matchesSavedApp(secret);
    }
    SecureZeroMemory(secret,sizeof(secret));return present;
}
static VoicePair readVoice(Job *j){
    cJSON *d=rpc(j,"GET_VOICE_SETTINGS",NULL);
    VoicePair v=UNKNOWN_PAIR;
    if(cJSON_IsBool(get(d,"mute")))v.mute=flag(d,"mute");
    if(cJSON_IsBool(get(d,"deaf")))v.deaf=flag(d,"deaf");
    if(d&&(v.mute<0||v.deaf<0))note(j,"Discord returned incomplete voice settings.");
    drop(d);return v;
}
static int selectedVoice(VoicePair v,int headphones){return headphones?v.deaf:v.mute;}
static VoicePair changeRpc(Job *j,VoicePair before,int headphones){
    int was=selectedVoice(before,headphones);
    if(was<0||!active(j))return before;
    cJSON *args=cJSON_CreateObject();
    if(!args||!putB(args,headphones?"deaf":"mute",!was)){
        drop(args);note(j,"Could not prepare a voice change.");return before;
    }
    cJSON *result=rpc(j,"SET_VOICE_SETTINGS",args);
    if(!result)return UNKNOWN_PAIR;
    drop(result);
    return readVoice(j);
}
static VoicePair changeDesktop(Job *j,VoicePair before,int headphones){
    int was=selectedVoice(before,headphones);
    int result=-1;
    if(!active(j))return UNKNOWN_PAIR;
    if(!*j->mode)result=toggleDesktop(headphones);
    if(result<0){
        int error=immediate(j,SP_PRESS);
        if(error){if(error<0)note(j,"Use Connect Discord on the PC.");return before;}
    }else if(!result){note(j,"Could not confirm the Discord change.");return UNKNOWN_PAIR;}
    *j->note=0;Sleep(160);
    VoicePair after=desktopVoice();
    if(was>=0&&selectedVoice(after,headphones)==was&&active(j)){
        Sleep(250);after=desktopVoice();
    }
    return after;
}
static int ownMedia(const cJSON *channel,const char *property){
    if(!*selfId||!*str(channel,"id"))return -1;
    const cJSON *rows=get(channel,"voice_states"),*row;
    if(!cJSON_IsArray(rows))return -1;
    cJSON_ArrayForEach(row,rows){
        const cJSON *state=get(row,"voice_state");
        if(!cJSON_IsObject(state))state=row;
        const char *user=str(get(row,"user"),"id"),*id=str(state,"user_id");
        if(!*id)id=str(row,"user_id");
        if((*user&&!eq(user,selfId))||(*id&&!eq(id,selfId))||(!*user&&!*id))continue;
        const cJSON *value=get(state,property);
        if(!value)value=get(row,property);
        return cJSON_IsBool(value)?cJSON_IsTrue(value):-1;
    }
    return -1;
}
static int sharingNow(const VoiceCache *s,ULONGLONG now){
    return s->inCall&&s->sharing==1&&now<s->callExpiry;
}
static void voiceJob(Job *j){
    int headphones=IS("deafen"),rpcMode=hasRpcAccount();
    int access=rpcMode?3:2;
    VoicePair v=UNKNOWN_PAIR;
    if(!j->poll&&GetTickCount64()-j->callTime>=3500){
        AcquireSRWLockExclusive(&lock);
        if(j->epoch==epoch){
            voice.changing&=~(1<<headphones);
            strcpy(voice.notice,"Request expired. Tap again.");
            voice.noticeUntil=GetTickCount64()+3000;
        }
        ReleaseSRWLockExclusive(&lock);return;
    }
    if(rpcMode){
        if(ensureRpc(j)){access=1;*j->note=0;v=readVoice(j);}
    }
    AcquireSRWLockShared(&lock);
    int fallback=j->panel||(j->poll&&GetTickCount64()<voice.desktopWatch);
    ReleaseSRWLockShared(&lock);
    if(fallback&&(!rpcMode||selectedVoice(v,headphones)<0)){
        VoicePair local=desktopVoice();
        if(!rpcMode||selectedVoice(local,headphones)>=0){
            v=local;rpcMode=0;*j->note=0;
        }
    }
    if(!j->poll&&active(j)){
        int timely=GetTickCount64()-j->callTime<3500;
        int was=selectedVoice(v,headphones);
        if(!j->panel&&access!=1)note(j,"Use Connect Discord on the PC.");
        else if(!timely)note(j,"Request expired. Tap again.");
        else{
            v=rpcMode?changeRpc(j,v,headphones):changeDesktop(j,v,headphones);
            int after=selectedVoice(v,headphones);
            if(!*j->note&&after<0)note(j,"State unknown. Open Discord or check RPC access.");
            if(!*j->note&&after==was&&was>=0)note(j,"No change detected. Check Discord settings.");
        }
    }
    ULONGLONG now=GetTickCount64();int probe=0,sampleCall=0,wantVideo=0;
    AcquireSRWLockExclusive(&lock);
    if(j->epoch==epoch){
        wantVideo=now<voice.cameraWatch;
        int sample=j->poll&&(access==1||fallback);
        probe=sample&&wantVideo&&now>=voice.cameraDue;
        sampleCall=sample&&now<voice.callWatch&&now>=voice.callDue;
        voice.access=now<voice.retryUntil?3:access;
        if(j->poll)voice.reading=0;else voice.changing&=~(1<<headphones);
        voice.pair=v;voice.source=rpcMode?1:2;
        int known=v.mute>=0||v.deaf>=0;
        voice.due=now+(!j->poll?280:known?800:3200);
        voice.expires=now+2500;
        if(now>=voice.retryUntil&&(!j->poll||(!known&&*j->note))){
            voice.readError=j->poll;
            snprintf(voice.notice,sizeof(voice.notice),"%.99s",j->note);
            voice.noticeUntil=now+3600;
        }else if(known&&voice.readError)voice.noticeUntil=0;
    }
    ReleaseSRWLockExclusive(&lock);
    if(sampleCall&&active(j)){
        cJSON *channel=access==1?rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL):NULL;
        int present=*str(channel,"id")!=0,known=present||cJSON_IsNull(channel);
        int sharing=ownMedia(channel,"self_stream"),video=ownMedia(channel,"self_video");
        if(!known||(present&&(sharing<0||(wantVideo&&video<0)))){
            int localShare=-1,localVideo=-1;
            int desktop=desktopInCall(&localShare,&localVideo);
            if(!known)known=present=desktop;
            if(sharing<0)sharing=localShare;
            if(video<0)video=localVideo;
        }
        drop(channel);
        AcquireSRWLockExclusive(&lock);
        if(j->epoch==epoch){
            voice.inCall=present;
            voice.callKnown=known;
            voice.sharing=present?sharing:-1;
            voice.video=present?video:-1;
            voice.callDue=GetTickCount64()+760;
            voice.callExpiry=voice.callDue+3300;
        }
        ReleaseSRWLockExclusive(&lock);
    }
    if(probe&&active(j)){
        int available=cameraProbe();
        AcquireSRWLockExclusive(&lock);
        if(j->epoch==epoch){
            voice.cameraDisabled=available==0;
            voice.cameraDue=GetTickCount64()+3500;
            voice.cameraExpiry=voice.cameraDue+5500;
        }
        ReleaseSRWLockExclusive(&lock);
    }
}
static const char *voiceLabel(int state,int headphones){
    if(headphones)return state<0?"Deafen unknown":state?"Deafened":"Undeafened";
    return state<0?"Mic unknown":state?"Mic muted":"Mic unmuted";
}
static void voicePanel(StreamPadEvent *e,VoicePair v,const char *notice,int source,const VoiceCache *s,int setup){
    cJSON *d=cJSON_CreateObject();
    if(v.mute>=0)putB(d,"micMuted",v.mute);
    if(v.deaf>=0)putB(d,"deaf",v.deaf);
    putB(d,"cameraAvailable",!cameraBlocked());
    ULONGLONG now=GetTickCount64();
    putB(d,"inCall",s->inCall&&now<s->callExpiry);
    if(!setup&&sharingNow(s,now))putB(d,"sharing",1);
    putS(d,"access",setup?"authorizing":s->access==1?"ready":s->access==2?"missing":s->access==3?"retry":"checking");
    char summary[100];
    if(v.mute<0&&v.deaf<0)snprintf(summary,sizeof(summary),"%s",
        source==2?"Voice unknown. Show Discord or use Connect Discord.":source?"Voice unknown. Check Discord access.":"Checking Discord...");
    else snprintf(summary,sizeof(summary),"%s / %s / %s",voiceLabel(v.mute,0),voiceLabel(v.deaf,1),source==1?"RPC":"Desktop");
    putS(d,"summary",summary);
    if(*notice)putS(d,"message",notice);
    char *json=cJSON_PrintUnformatted(d);
    if(json&&strlen(json)>=sizeof(e->message)){
        cJSON_free(json);cJSON_DeleteItemFromObject(d,"summary");
        json=cJSON_PrintUnformatted(d);
    }
    if(json&&strlen(json)<sizeof(e->message))strcpy(e->message,json);
    cJSON_free(json);drop(d);
}
static int voiceEvent(Job *j,SpPad *pad){
    StreamPadEvent *e=pad->event;
    ULONGLONG now=GetTickCount64();
    int panel=IS("desk-voice")&&sp_open(pad);
    char result[100]={0};
    sp_set_toggle_state(pad,SP_UNAVAILABLE);
    AcquireSRWLockExclusive(&lock);
    int media=IS("camera")||IS("share")||IS("disconnect");
    if(j->panel||media){
        struct State *state=findState(j,0);
        if(state&&(panel||media)&&(state->busy||now<state->until))
            snprintf(result,sizeof(result),"%.99s",state->text);
        if(state&&!j->poll&&!state->busy)state->until=0;
    }
    j->key=0;
    if(!j->poll){
        int bit=1<<IS("deafen");
        j->callTime=now;
        const char *reason=configuring?"Finish Discord setup on your PC.":
            (voice.changing&bit)?"Waiting for this voice change.":"Discord queue full. Check the desktop app.";
        int ok=!configuring&&!(voice.changing&bit)&&enqueue(j);
        if(ok){voice.changing|=bit;voice.noticeUntil=0;}
        ReleaseSRWLockExclusive(&lock);
        strcpy(e->message,ok?"Checking Discord...":reason);
        return !ok;
    }
    if(j->panel)voice.desktopWatch=now+3500;
    if(panel||IS("camera"))voice.cameraWatch=now+3000;
    if(IS("desk-voice")||IS("mute")||media)voice.callWatch=now+3500;
    if(!configuring&&!voice.reading&&!voice.changing&&now>=voice.due){
        voice.reading=enqueue(j);
        if(!voice.reading)voice.due=now+500;
    }
    int setup=configuring;
    VoiceCache s=voice;
    ReleaseSRWLockExclusive(&lock);
    VoicePair v=now<s.expires?s.pair:UNKNOWN_PAIR;
    const char *notice=setup?"Finish Discord setup on your PC.":s.changing?"Checking Discord...":now<s.noticeUntil?s.notice:"";
    int headphones=IS("deafen");
    int setting=selectedVoice(v,headphones);
    if(!j->panel){
        int ready=!setup&&s.access==1;
        const char *msg=setup?"Finish Connect Discord on the PC.":!s.access?"Checking Discord...":
            !ready?"Use Connect Discord on the PC.":"";
        if(IS("desk-connect")){
            sp_set_toggle_state(pad,ready?SP_ON:s.access?SP_OFF:SP_UNAVAILABLE);
            if(ready)msg="Connected";
        }else if(ready&&media){
            int known=now<s.callExpiry&&s.callKnown;
            if(known&&IS("disconnect"))sp_set_toggle_state(pad,s.inCall);
            if(!known)msg="Checking your Discord call...";
            else if(!s.inCall)msg="Join a Discord call first.";
            else if(IS("camera")){
                if(s.cameraDisabled&&now<s.cameraExpiry)msg="Camera unavailable.";
                else sp_set_toggle_state(pad,s.video);
            }else if(IS("share"))sp_set_toggle_state(pad,s.sharing);
            if(*result)msg=result;
        }else if(ready){
            if(setting>=0&&s.source==1)sp_set_toggle_state(pad,headphones?setting:!setting);
            msg=*notice?notice:voiceLabel(e->state<0?-1:setting,headphones);
        }
        snprintf(e->message,sizeof(e->message),"%s",msg);
        return 0;
    }
    if(setting>=0)sp_set_toggle_state(pad,!setting);
    if(panel)voicePanel(e,v,*result?result:notice,s.source,&s,setup);
    else{
        snprintf(e->message,sizeof(e->message),"%s",*notice&&!s.changing?notice:
            !s.source?"Checking...":voiceLabel(setting,headphones));
        if(!headphones&&!setup&&e->size>=sizeof(StreamPadPanelEvent)){
            StreamPadPanelEvent *x=(StreamPadPanelEvent*)e;
            if(x->payload&&x->capacity>=4&&IS("desk-voice")&&eq(sp_field(pad,"@voiceIndicators"),"1")){
                x->payload[0]='V';
                x->payload[1]=v.deaf<0?'?':v.deaf?'1':'0';
                x->payload[2]=now>=s.callExpiry?'?':sharingNow(&s,now)?'1':'0';
                x->payload[3]=0;
            }else if(x->payload&&x->capacity>=sizeof("sharing")&&sharingNow(&s,now))strcpy(x->payload,"sharing");
        }
    }
    return 0;
}
