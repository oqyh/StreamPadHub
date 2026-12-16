"""Exercise actual channel lookups and switches without opening a live call."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
prefix='#define VOICE_FEEDBACK\n'+prefix
src=root/'Discord/src'
room=(src/'Room.h').read_text()
code=r'''
static unsigned long long now=100;
static int denied,calls,clears,wantForce,type,badId,moveTest;
#define GetTickCount64() now
#define CID "123456789012345678"
static int snow(const char*s){return digits(s)&&strlen(s)==18&&*s!='0';}
static int hasRpcAccount(void){return hasCredential;}
static int ensureRpc(Job *j){return hasCredential;}
static void clearMembers(void){++clears;}
static const char *expected;
static cJSON *rpc(Job*j,const char*cmd,cJSON*a){
    ++calls;
    assert(eq(cmd,expected)&&eq(str(a,"channel_id"),CID));
    assert(cJSON_IsTrue(get(a,"force"))==wantForce);
    assert(cJSON_IsTrue(get(a,"navigate"))==eq(cmd,"SELECT_VOICE_CHANNEL"));
    drop(a);
    if(moveTest&&!wantForce){
        if(moveTest==2){note(j,"Denied");return NULL;}
        wantForce=1;j->flags=-5003;note(j,"Already connected");return NULL;
    }
    if(denied){j->flags=-5003;note(j,"Already connected");return NULL;}
    cJSON *reply=cJSON_CreateObject();
    putS(reply,"id",badId?"987654321012345678":CID);
    putS(reply,"name","Night 🎙 \"live\"");
    cJSON_AddNumberToObject(reply,"type",type);return reply;
}
''' + room[room.index('static void shortText'):room.index('static void publishRoom')] + (src/'Channels.h').read_text().replace('#pragma once','')
check('Discord channel names, types, permissions and confirmed voice moves',code,r'''
Job j={.action="channelLookup",.target=CID};
hasCredential=0;channelJob(&j);assert(!calls&&strstr(j.note,"needsAccess"));
hasCredential=1;expected="GET_CHANNEL";
for(int i=0;i<=13;++i){
    type=i;j.flags=-1;channelJob(&j);
    if(i!=0&&i!=2&&i!=5&&i!=13){assert(j.flags!=1);continue;}
    assert(j.flags==1);
    cJSON *r=cJSON_Parse(j.note);
    assert(eq(str(r,"name"),"Night 🎙 \"live\"")&&cJSON_IsTrue(get(r,"voice"))==(i==2||i==13));
    drop(r);
}
badId=1;j.flags=-1;channelJob(&j);assert(j.flags==-1&&strstr(j.note,"unavailable"));
badId=0;
j=(Job){.action="voice",.value="t:" CID,.epoch=1,.key=2,.remote=1,.slot=3};
expected="SELECT_TEXT_CHANNEL";channelJob(&j);
assert(strstr(j.note,"Opened")&&!clears);
strcpy(j.action,"channel");strcpy(j.value,"v:" CID);
expected="SELECT_VOICE_CHANNEL";moveTest=1;channelJob(&j);
assert(strstr(j.note,"Joined")&&clears==1&&wantForce);
moveTest=0;
wantForce=0;badId=1;channelJob(&j);
assert(strstr(j.note,"unconfirmed")&&clears==1);
int before=calls;strcpy(j.value,"v:bad");channelJob(&j);
assert(calls==before&&strstr(j.note,"ID"));
j=(Job){.action="channel",.value="v:" CID,.panel=1,.flags=-1};
moveTest=1;badId=0;channelJob(&j);
assert(calls==before+2&&clears==2&&strstr(j.note,"Joined"));
wantForce=0;moveTest=2;channelJob(&j);assert(calls==before+3&&clears==2);
moveTest=1;denied=1;channelJob(&j);assert(calls==before+5&&clears==2);
moveTest=0;denied=0;wantForce=0;strcpy(j.value,"t:" CID);
expected="SELECT_TEXT_CHANNEL";channelJob(&j);assert(calls==before+6&&clears==2);
''')
