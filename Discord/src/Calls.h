#pragma once
#include "CallButtons.h"
static int timelyCall(Job *j){
    if(active(j)&&GetTickCount64()-j->callTime<4000)return 1;
    note(j,"Call changed or request expired. Tap again.");return 0;
}
static int leaveRpc(Job *j){
    if(!hasRpcAccount()||!ensureRpc(j))return 0;
    cJSON *before=rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL);
    if(!before)return 0;
    if(cJSON_IsNull(before)){
        drop(before);note(j,"You are not in a Discord call.");return 1;
    }
    int connected=snow(str(before,"id"));drop(before);
    if(!connected)return 0;
    if(!timelyCall(j))return 1;
    cJSON *args=cJSON_CreateObject();
    if(!args||!cJSON_AddNullToObject(args,"channel_id")){
        drop(args);note(j,"Could not prepare Disconnect.");return 1;
    }
    cJSON *answer=rpc(j,"SELECT_VOICE_CHANNEL",args);
    if(answer){
        if(cJSON_IsNull(answer)){
            clearMembers();note(j,"Disconnected");
        }else note(j,"Discord still reports a voice channel.");
        drop(answer);
    }else if(!*j->note)note(j,"Disconnect could not be verified. Check Discord.");
    return 1;
}
static int mediaRpc(Job *j,int camera){
    if(!hasRpcAccount()||!ensureRpc(j)||!(camera?allowVideo:allowShare))return 0;
    if(!timelyCall(j))return 1;
    cJSON *r=rpc(j,camera?"TOGGLE_VIDEO":"TOGGLE_SCREENSHARE",NULL);
    if(r){
        note(j,camera?"Camera requested. Check Discord.":"Share requested. Check Discord for the picker.");
        drop(r);
    }
    if(!r&&j->flags==-4002){j->flags=0;*j->note=0;return 0;}
    return 1;
}
static void callJob(Job *j){
    if(j->poll||!timelyCall(j))return;
    int wanted=IS("disconnect")?CALL_LEAVE:IS("camera")?VIDEO_SWITCH:SHARE_OPEN;
    if(!j->panel){
        if(!hasRpcAccount()||!ensureRpc(j)){note(j,"Use Connect Discord on the PC.");return;}
        if(wanted==CALL_LEAVE){
            if(!leaveRpc(j))note(j,"Use Connect Discord on the PC.");
            return;
        }
        cJSON *before=rpc(j,"GET_SELECTED_VOICE_CHANNEL",NULL);
        int joined=snow(str(before,"id"));
        int left=cJSON_IsNull(before);
        drop(before);
        if(!joined){note(j,left?"Join a Discord call first.":"Check your call in Discord.");return;}
        if(mediaRpc(j,wanted==VIDEO_SWITCH))return;
    }else if(wanted==CALL_LEAVE?leaveRpc(j):wanted==VIDEO_SWITCH&&mediaRpc(j,1))return;
    if(!timelyCall(j))return;
    HWND w=NULL;EnumWindows(findDiscordWindow,(LPARAM)&w);
    if(j->panel&&!w&&wanted==SHARE_OPEN&&mediaRpc(j,0))return;
    if(!w){note(j,"Open one Discord desktop window and join voice.");return;}
    if(IsIconic(w)){
        ShowWindowAsync(w,SW_SHOWNOACTIVATE);
        for(int i=0;i<12&&IsIconic(w)&&active(j);i++)Sleep(50);
        if(IsIconic(w)){note(j,"Restore Discord and tap again.");return;}
        Sleep(110);
    }
    CallButton b={0};
    int found=findCallButton(w,wanted,&b);
    if(found<0){
        if(j->panel&&found!=-2&&wanted==SHARE_OPEN&&mediaRpc(j,0))return;
        note(j,found==-2?"Multiple call controls found. Close the pop-out and retry.":
            wanted==SHARE_OPEN?"Show Share Your Screen or Stop Streaming in an English Discord call.":
            wanted==VIDEO_SWITCH?"Show camera controls in an English Discord call.":
            "Join voice and show Disconnect in the English Discord desktop app.");
        return;
    }
    RECT r;
    int sent=-1;
    if(discordWindow(w)&&!IsIconic(w)&&currentCallKind(b.el,&r)==b.kind&&timelyCall(j)){
        sent=wanted==SHARE_OPEN?invokeShareButton(b.el):invokeDiscordButton(b.el);
    }
    IUIAutomationElement_Release(b.el);
    if(!timelyCall(j))return;
    if(j->panel&&sent<0&&wanted==SHARE_OPEN&&mediaRpc(j,0))return;
    if(sent<0){note(j,"Discord control unavailable. Open the call in Discord.");return;}
    if(!sent){note(j,"Discord did not confirm the action. Check the call.");return;}
    if(b.kind==SHARE_OPEN){
        if(discordWindow(w))SetForegroundWindow(w);
        note(j,"Choose a source and Go Live in Discord.");return;
    }
    if(b.kind==CALL_LEAVE){
        clearMembers();
        note(j,"Disconnect requested in Discord.");return;
    }
    if(!active(j))return;
    Sleep(220);
    CallButton after={0};
    int result=findCallButton(w,wanted,&after);
    if(result>=0)IUIAutomationElement_Release(after.el);
    if(b.kind==SHARE_STOP)note(j,after.kind==SHARE_OPEN?"Stream stopped":"Stop requested. Check Discord.");
    else if(after.kind==VIDEO_OFF&&b.kind!=VIDEO_OFF)note(j,"Camera on");
    else if(after.kind==VIDEO_ON&&b.kind!=VIDEO_ON)note(j,"Camera off");
    else note(j,"Camera requested. Check your Discord preview.");
}
