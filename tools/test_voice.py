"""Exercise the real Discord plugin entry point, RPC state logic and coalescing offline."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
src=root/'Discord/src'
prefix='#define VOICE_FEEDBACK\n'+prefix
uia=(src/'Accessibility.h').read_text()
voice=(src/'Voice.h').read_text()
code=r'''
#include "SDK/StreamPadKit.h"
#define _wcsicmp wcscasecmp
#define VOICE_FEEDBACK
#define RPC_KEY L"rpc"
#define AcquireSRWLockExclusive(x)
#define ReleaseSRWLockExclusive(x)
#define AcquireSRWLockShared(x)
#define ReleaseSRWLockShared(x)
#define WakeConditionVariable(x)
#define INVALID_HANDLE_VALUE -1
typedef unsigned long long ULONGLONG;
static int pipeHandle=-1,cameras=1,joined=0;
static char selfId[24]="42";
static int shareStatus=-1,videoStatus=-1;
static const char *channelReply=NULL;
static int desktopInCall(int *share,int *video){*video=videoStatus;*share=shareStatus;return joined;}
static int savedAppId(StreamPadEvent *e){strcpy(e->message,"123456789012345678");return 0;}
static int cameraProbe(void){return cameras;}
static unsigned epoch=1;
static ULONGLONG now=100;
static ULONGLONG GetTickCount64(void){return now;}
static Job *head,*tail;
static int queued;
static struct State {int busy,reading,level,flags;unsigned long long until,next,used;char text[128],summary[80];} states[1];
static struct State *findState(Job *j,int create){return &states[0];}
static int startWorker(void){return 1;}
static int refreshMs(Job *j){return 0;}
static const char *check(Job *j){return NULL;}
static int ensureRpc(Job *j){return hasCredential;}
static int matchesSavedApp(const char *app){return 1;}
static const char *reply[8];
static int reads,sets,deny,shortcuts,uiWrites,binding=1;
static char want[50];
static cJSON *rpc(Job *j,const char *cmd,cJSON *d){
    if(eq(cmd,"GET_SELECTED_VOICE_CHANNEL"))return cJSON_Parse(channelReply?channelReply:joined?"{\"id\":\"123\"}":"null");
    if(eq(cmd,"GET_VOICE_SETTINGS")){
        assert(!d&&reads<8);const char *s=reply[reads++];
        if(!s){note(j,"Access denied");return NULL;}
        return cJSON_Parse(s);
    }
    assert(eq(cmd,"SET_VOICE_SETTINGS")&&d);
    char *s=cJSON_PrintUnformatted(d);assert(eq(want,s));free(s);drop(d);sets++;
    if(deny){note(j,"Write denied");return NULL;}
    return cJSON_Parse("{\"mute\":false}");
}
static int immediate(Job *j,unsigned event){
    shortcuts++;note(j,"Sent");return 0;
}
''' + uia[uia.index('typedef struct {int mute'):uia.index('typedef struct {\n    int initialized')] + uia[uia.index('static int interpretSwitch'):uia.index('static int readToggleState')] + r'''
static VoicePair visible=UNKNOWN_PAIR;
static int supportsToggle;
static VoicePair desktopVoice(void){return visible;}
static int toggleDesktop(int which){
    if(!supportsToggle)return -1;
    uiWrites++;visible.mute=1;return 1;
}
''' + runtime[runtime.index('static int configuring;'):runtime.index('static CONDITION_VARIABLE wake')] + runtime[runtime.index('static int enqueue'):runtime.index('#ifdef MEMBER_PANEL\nstatic void memberSnapshot')] + voice.replace('#pragma once','') + r'''
static void shutdownService(void){resetVoice();}
''' + runtime[runtime.index('static int dispatchService'):runtime.index('#ifndef OFFLINE_PLUGIN')] + r'''
SP_PLUGIN_ALL(serviceEvent)
static const char *settings(const void *ctx,const char *key){
    if(eq(key,"@voiceIndicators"))return ctx&&eq((const char*)ctx,"badges")?"1":"";
    if(eq(key,"@open"))return ctx&&eq((const char*)ctx,"open")?"yes":"";
    if(eq(key,"@panel"))return ctx?"desk-voice":"";
    if(eq(key,"mode"))return hasCredential&&binding?"F13":"";
    return "";
}
static StreamPadEvent sendVoice(int poll,const char *action,int slot,int panel,int error){
    StreamPadEvent e={.abi=1,.size=sizeof(e),.action=action,.value=settings,.slot=slot,
        .event=poll?SP_STATE:SP_PRESS,.context=panel?"open":NULL};
    assert(StreamPadPlugin(&e)==error);return e;
}
static void checkShare(const char *action,int expected,int mic){
    char payload[SP_VOICE_CAPACITY]={0};
    StreamPadPanelEvent x={.base={.abi=1,.size=sizeof(x),.action=action,.value=settings,.slot=3,
        .event=SP_STATE,.context=eq(action,"desk-voice")?"tile":NULL},.payload=payload,.capacity=sizeof(payload)};
    assert(StreamPadPlugin(&x.base)==0&&x.base.state==mic);
    assert(eq(payload,expected?"sharing":""));
}
static void step(void){
    assert(queued&&head);Job *j=head;head=j->next;if(!head)tail=NULL;queued--;
    assert(!j->key);voiceJob(j);free(j);
}
static void idle(void){
    StreamPadEvent e={.abi=1,.size=sizeof(e),.event=SP_IDLE};
    assert(!StreamPadPlugin(&e)&&!head&&!queued);
}
'''
check("Discord verified voice",code,r'''
assert(ariaState(L"checked=false;hidden=true")==0);
assert(ariaState(L"foo=x; pressed=true")==1);
assert(ariaState(L"checked=mixed")==-1&&ariaState(L"unchecked=true")==-1);
int seen=0;
assert(interpretSwitch(0,-1,&seen)==-1);
assert(interpretSwitch(1,0,&seen)==-1&&!seen);
assert(interpretSwitch(1,-1,&seen)==1&&seen&&interpretSwitch(0,-1,&seen)==0);
assert(interpretSwitch(0,1,&seen)==1&&interpretSwitch(0,0,&seen)==0);
assert(labelIndex(L"Unmute")==1&&labelIndex(L"Undeafen (Ctrl+Shift+D)")==3);
assert(labelIndex(L"Mute user")==-1&&labelIndex(L"Mute channel")==-1);
reply[0]="{\"mute\":false,\"deaf\":false}";
for(int i=0;i<100;i++)assert(sendVoice(1,"mute",i,0,0).state==-1);
assert(queued==1);step();
assert(sendVoice(1,"mute",5,0,0).state==1);
StreamPadEvent p=sendVoice(1,"desk-voice",4,1,0);
assert(strstr(p.message,"\"micMuted\":false")&&strstr(p.message,"\"deaf\":false"));
assert(!queued&&reads==1);
states[0].until=now+500;strcpy(states[0].text,"Choose a source in Discord");
p=sendVoice(1,"desk-voice",4,1,0);assert(strstr(p.message,"Choose a source in Discord")&&strstr(p.message,"micMuted"));
states[0].until=0;
assert(strstr(p.message,"\"access\":\"ready\"")&&strstr(p.message,"\"inCall\":false"));
joined=1;
now+=900;reply[1]="{\"mute\":true,\"deaf\":false}";
sendVoice(1,"deafen",2,0,0);step();
assert(sendVoice(1,"mute",17,0,0).state==0&&sendVoice(1,"deafen",4,0,0).state==0);
reply[2]=reply[0];reply[3]=reply[1];strcpy(want,"{\"mute\":true}");
sendVoice(0,"mute",4,1,0);sendVoice(0,"mute",5,0,1);
assert(queued==1);step();
assert(reads==4&&sets==1&&!shortcuts&&sendVoice(1,"mute",20,0,0).state==0);
reply[4]=reply[1];reply[5]="{\"mute\":true,\"deaf\":true}";
strcpy(want,"{\"deaf\":true}");sendVoice(0,"deafen",4,1,0);step();
assert(sendVoice(1,"deafen",2,0,0).state==1&&sets==2);
reply[6]="{\"mute\":\"false\"}";sendVoice(0,"mute",3,0,0);step();
assert(sendVoice(1,"mute",3,0,0).state==-1&&sets==2&&!shortcuts);
reply[7]=reply[0];deny=1;sendVoice(0,"deafen",2,0,0);step();
assert(reads==8&&sets==3&&!shortcuts&&sendVoice(1,"deafen",2,0,0).state==-1);
idle();reads=0;reply[0]=NULL;sendVoice(0,"mute",4,0,0);step();
assert(sets==3&&!shortcuts&&sendVoice(1,"mute",4,0,0).state==-1);
idle();hasCredential=0;visible=UNKNOWN_PAIR;
sendVoice(0,"mute",6,0,0);step();
p=sendVoice(1,"mute",6,0,0);assert(p.state==-1&&strstr(p.message,"Connect Discord")&&!shortcuts);
idle();
sendVoice(0,"mute",6,1,0);step();p=sendVoice(1,"desk-voice",4,1,0);
assert(shortcuts==1&&!strstr(p.message,"Sent")&&!strstr(p.message,"micMuted")&&p.state==-1);
visible=(VoicePair){0,0};now+=1000;sendVoice(1,"mute",6,1,0);step();
assert(sendVoice(1,"mute",6,1,0).state==1);
sendVoice(0,"mute",6,1,0);step();
assert(shortcuts==2&&sendVoice(1,"mute",6,1,0).state==1);
supportsToggle=1;sendVoice(0,"mute",6,1,0);step();
assert(uiWrites==1&&shortcuts==2&&sendVoice(1,"mute",6,1,0).state==0);
now+=3000;assert(sendVoice(1,"mute",6,1,0).state==-1&&queued==1);
idle();sendVoice(0,"mute",6,1,0);now+=5000;step();
assert(uiWrites==1&&shortcuts==2);idle();
visible=(VoicePair){0,0};
sendVoice(1,"desk-voice",4,1,0);
sendVoice(0,"mute",4,1,0);
sendVoice(0,"deafen",4,1,0);
sendVoice(0,"deafen",4,1,1);
assert(queued==3&&eq(head->action,"mute")&&eq(head->next->action,"deafen")&&tail->poll);
step();assert(voice.changing==2);step();assert(!voice.changing);step();
assert(!queued&&!head&&!tail);idle();
sendVoice(1,"desk-voice",4,1,0);
sendVoice(0,"share",4,1,0);
sendVoice(0,"camera",4,1,0);
sendVoice(0,"disconnect",4,1,0);
p=sendVoice(0,"share",4,1,1);assert(strstr(p.message,"already requested"));
assert(queued==4&&states[0].busy==14&&eq(head->action,"share")&&tail->poll);
Job prior=*head;
finishRequest(head,&states[0]);assert(states[0].busy==10);
finishRequest(head->next,&states[0]);assert(states[0].busy==8);
idle();
sendVoice(0,"share",4,1,0);
finishRequest(&prior,&states[0]);assert(states[0].busy==4);idle();
sendVoice(0,"connect",1,0,0);
p=sendVoice(0,"mute",4,1,1);assert(strstr(p.message,"setup"));
p=sendVoice(0,"camera",4,1,1);assert(strstr(p.message,"setup"));
assert(queued==1&&configuring);finishRequest(head,&states[0]);assert(!configuring);idle();
cameras=0;sendVoice(1,"desk-voice",4,1,0);step();
p=sendVoice(1,"desk-voice",4,1,0);
assert(cameraBlocked()&&strstr(p.message,"\"cameraAvailable\":false"));
assert(strstr(p.message,"\"inCall\":true"));
joined=0;
now+=4100;cameras=1;sendVoice(1,"desk-voice",4,1,0);step();
assert(!cameraBlocked());idle();
hasCredential=1;binding=0;reads=0;reply[0]=NULL;visible=(VoicePair){0,0};
sendVoice(0,"mute",6,1,0);step();
assert(uiWrites==4&&shortcuts==2&&voice.source==2&&voice.pair.mute==1);idle();
hasCredential=1;joined=1;reads=0;
for(int k=0;k<8;k++)reply[k]="{\"mute\":true,\"deaf\":false}";
channelReply="{\"id\":\"77\",\"voice_states\":[{\"user\":{\"id\":\"39\"},\"voice_state\":{\"self_stream\":true}},{\"user\":{\"id\":\"42\"},\"voice_state\":{\"self_stream\":false}}]}";
shareStatus=1;checkShare("desk-voice",0,-1);step();checkShare("desk-voice",0,0);
channelReply="{\"id\":\"77\",\"voice_states\":[{\"user_id\":\"42\",\"self_stream\":true}]}";
now+=1400;checkShare("mute",0,0);step();checkShare("desk-voice",1,0);checkShare("mute",0,0);
char badges[4]={0};
StreamPadPanelEvent x={.base={.abi=1,.size=sizeof(x),.action="desk-voice",.value=settings,.slot=3,
    .event=SP_STATE,.context="badges"},.payload=badges,.capacity=sizeof(badges)};
assert(!StreamPadPlugin(&x.base)&&x.base.state==0&&eq(badges,"V01"));
checkShare("deafen",0,0);p=sendVoice(1,"desk-voice",4,1,0);
assert(strstr(p.message,"\"sharing\":true")&&strstr(p.message,"\"micMuted\":true"));
channelReply="null";now+=1500;sendVoice(1,"mute",2,0,0);step();checkShare("mute",0,0);
channelReply=NULL;hasCredential=0;visible.mute=0;
now+=1500;sendVoice(1,"mute",2,0,0);step();checkShare("desk-voice",1,1);
shareStatus=-1;now+=1500;sendVoice(1,"mute",2,0,0);step();checkShare("desk-voice",0,1);
shareStatus=1;now+=1500;sendVoice(1,"mute",2,0,0);step();checkShare("desk-voice",1,1);
now+=6000;checkShare("mute",0,-1);idle();
StreamPadEvent access={.abi=1,.size=sizeof(access),.event=SP_STATE,.action="savedAppId",.value=settings,.remote=1};
assert(StreamPadPlugin(&access)==1&&!*access.message);
access.remote=0;access.context="open";assert(StreamPadPlugin(&access)==1&&!*access.message);
access.context=NULL;access.event=SP_PRESS;assert(StreamPadPlugin(&access)==1&&!*access.message);
access.event=SP_STATE;assert(!StreamPadPlugin(&access)&&eq(access.message,"123456789012345678")&&!queued);
hasCredential=1;reads=0;cameras=1;channelReply="{\"id\":\"77\",\"voice_states\":[{\"user_id\":\"43\",\"self_stream\":true,\"self_video\":false},{\"user_id\":\"42\",\"self_video\":true,\"self_stream\":false}]}";
for(int i=0;i<100;i++)assert(sendVoice(1,"camera",i,0,0).state==-1);
assert(queued==1);step();
assert(sendVoice(1,"desk-connect",3,0,0).state==1);
assert(sendVoice(1,"camera",5,0,0).state==1&&sendVoice(1,"share",8,0,0).state==0);
assert(sendVoice(1,"disconnect",1,0,0).state==1&&!queued&&reads==1);
channelReply="{\"id\":\"77\",\"voice_states\":[{\"user\":{\"id\":\"42\"},\"voice_state\":{\"self_video\":false,\"self_stream\":true}}]}";
now+=1300;sendVoice(1,"share",8,0,0);step();
assert(sendVoice(1,"camera",5,0,0).state==0&&sendVoice(1,"share",8,0,0).state==1);
channelReply="null";now+=1300;sendVoice(1,"disconnect",5,0,0);step();
assert(sendVoice(1,"camera",5,0,0).state==-1&&sendVoice(1,"share",8,0,0).state==-1);
assert(sendVoice(1,"disconnect",1,0,0).state==0);
channelReply=NULL;shareStatus=1;videoStatus=1;cameras=0;now+=3600;
sendVoice(1,"camera",5,0,0);step();
assert(sendVoice(1,"camera",5,0,0).state==-1&&sendVoice(1,"share",8,0,0).state==1);
idle();hasCredential=0;sendVoice(1,"desk-connect",3,0,0);step();
assert(sendVoice(1,"desk-connect",3,0,0).state==0);
p=sendVoice(1,"camera",8,0,0);assert(p.state==-1&&strstr(p.message,"Connect Discord"));
assert(sendVoice(1,"disconnect",1,0,0).state==-1);idle();
''')
