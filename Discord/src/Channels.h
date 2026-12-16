#pragma once
static void channelInfo(Job *j,cJSON *channel){
    const char *name=str(channel,"name");
    int type=num(channel,"type");
    if(!eq(j->target,str(channel,"id"))||!*name||!cJSON_IsNumber(get(channel,"type"))){
        note(j,"Channel unavailable. Check the ID and your access.");return;
    }
    if(type!=0&&type!=2&&type!=5&&type!=13){
        note(j,"Choose a server text or voice channel.");return;
    }
    cJSON *out=cJSON_CreateObject();
    shortText(out,"name",name);putB(out,"voice",type==2||type==13);
    char *s=cJSON_PrintUnformatted(out);
    if(s&&strlen(s)<sizeof(j->note)){note(j,s);j->flags=1;}
    else note(j,"Channel name could not be read.");
    cJSON_free(s);drop(out);
}
static void channelJob(Job *j){
    int lookup=IS("channelLookup"),voice=IS("voice");
    const char *id=lookup?j->target:j->value;
    if(!lookup&&(!strncmp(id,"v:",2)||!strncmp(id,"t:",2))){voice=id[0]=='v';id+=2;}
    if(!snow(id)){note(j,"Check the channel ID.");return;}
    if(!hasRpcAccount()||!ensureRpc(j)){
        note(j,lookup?"{\"needsAccess\":true}":"Use Connect Discord on the PC.");return;
    }
    if(!active(j))return;
    cJSON *args=cJSON_CreateObject();
    if(!args||!putS(args,"channel_id",id)){drop(args);note(j,"Could not prepare channel.");return;}
    if(!lookup&&voice)putB(args,"navigate",1);
    cJSON *reply=rpc(j,lookup?"GET_CHANNEL":voice?"SELECT_VOICE_CHANNEL":"SELECT_TEXT_CHANNEL",args);
    if(!reply&&!lookup&&voice&&j->flags==-5003&&active(j)){
        j->flags=-1;
        cJSON *move=cJSON_CreateObject();
        if(!move||!putS(move,"channel_id",id)||!putB(move,"navigate",1)||!putB(move,"force",1)){
            drop(move);note(j,"Could not prepare channel move.");return;
        }
        reply=rpc(j,"SELECT_VOICE_CHANNEL",move);
    }
    if(!reply)return;
    if(lookup)channelInfo(j,reply);
    else if(!eq(str(reply,"id"),id))note(j,"Channel change unconfirmed. Check Discord.");
    else {
        if(voice)clearMembers();
        snprintf(j->note,sizeof(j->note),"%s %s",voice?"Joined":"Opened",*str(reply,"name")?str(reply,"name"):"channel");
    }
    drop(reply);
}
