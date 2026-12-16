"""Run production call selection and routing against simulated UIA and RPC endpoints."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
prefix='#define VOICE_FEEDBACK\n'+prefix
src=root/'Discord/src'
buttons=(src/'CallButtons.h').read_text()
calls=(src/'Calls.h').read_text()
code=r'''
#define _wcsicmp wcscasecmp
#define LPARAM intptr_t
#undef NULL
#define NULL 0
#define SW_SHOWNOACTIVATE 4
typedef struct {long left,top,right,bottom;} RECT;
typedef int IUIAutomationElement;
''' + buttons[buttons.index("enum CallKind"):buttons.index('static int shown')] + r'''
static int client=1,minimized,mutated,writes,front,asked,lookup,cleared,denied;
static unsigned long long now=100;
#define GetTickCount64() now
#define EnumWindows(f,arg) (*(HWND*)(arg)=client)
#define IsIconic(w) minimized
#define ShowWindowAsync(w,mode) (minimized=0)
#define SetForegroundWindow(w) (++front)
#define IUIAutomationElement_Release(el) ((void)(el))

typedef struct {int key;} LocalSession;
static LocalSession localSession;
static const char *before;
static int mode,available=1,invoked,allowShare,allowVideo,media;
static int hasRpcAccount(void){return hasCredential;}
static int ensureRpc(Job *j){return hasCredential;}
static int snow(const char *s){return digits(s)&&*s!='0';}
static void clearMembers(void){cleared++;}
static cJSON *rpc(Job *j,const char *cmd,cJSON *args){
 if(eq(cmd,"TOGGLE_VIDEO")||eq(cmd,"TOGGLE_SCREENSHARE")){
  assert(!args);media++;
  if(denied){note(j,"No reply");return NULL;}
  return cJSON_CreateNull();
 }
 if(eq(cmd,"GET_SELECTED_VOICE_CHANNEL")){assert(!args);return before?cJSON_Parse(before):NULL;}
 assert(eq(cmd,"SELECT_VOICE_CHANNEL")&&cJSON_IsNull(get(args,"channel_id"))&&cJSON_GetArraySize(args)==1);
 drop(args);writes++;
 if(denied){note(j,"Rejected");return NULL;}
 return cJSON_CreateNull();
}
static int findCallButton(HWND w,int wanted,CallButton *out){
 assert(w==1);lookup++;
 if(!available)return -1;
 if(!callMatches(wanted,mode))return -1;
 out->kind=mode;out->el=&mode;return 0;
}
static int currentCallKind(IUIAutomationElement *el,RECT *rect){return mutated?0:*el;}
static int invokeDiscordButton(IUIAutomationElement *el){
 asked++;if(invoked==1){
  if(mode==VIDEO_ON)mode=VIDEO_OFF;
  else if(mode==SHARE_STOP)mode=SHARE_OPEN;
 }
 return invoked;
}
#define invokeShareButton invokeDiscordButton
static int discordWindow(HWND w){return w==client;}
''' + calls[calls.index("static int timelyCall"):]
check("Discord desktop calls",code,r'''
assert(callKind(L"Share your screen")==SHARE_OPEN&&callKind(L"Stop Streaming")==SHARE_STOP);
assert(callKind(L"Disconnect")==CALL_LEAVE&&!callKind(L"Disconnect member")&&!callKind(L"Go Live"));
CallButton ui[]={
 {CALL_LEAVE,{170,10,200,40}},{SHARE_OPEN,{10,45,40,75}},{SELF_MIC,{30,85,60,115}},
 {SELF_DEAF,{70,85,100,115}},{VIDEO_ON,{110,45,140,75}},{SHARE_STOP,{20,2,50,32}},
 {CALL_LEAVE,{600,800,630,830}},{CALL_LEAVE,{140,10,170,40}}
};
assert(selectCallButton(ui,1,CALL_LEAVE)<0&&selectCallButton(ui,2,SHARE_OPEN)<0);
assert(selectCallButton(ui,5,SHARE_OPEN)==1&&selectCallButton(ui,5,VIDEO_SWITCH)==4);
assert(selectCallButton(ui,7,SHARE_OPEN)==5&&selectCallButton(ui,7,CALL_LEAVE)==0);
assert(selectCallButton(ui,8,CALL_LEAVE)==-2);
assert(shareControl(ui,-1,1)==-1&&shareControl(ui,1,0)==0&&shareControl(ui,1,1)==1);
assert(shareControl(ui,5,-1)==1&&shareControl(ui,4,1)==-1);
ui[5].disabled=1;assert(shareControl(ui,5,1)==-1);
Job j={.action="disconnect",.callTime=100};
before="{\"id\":\"123\"}";callJob(&j);
assert(writes==1&&!lookup&&cleared==1&&eq(j.note,"Disconnected"));
denied=1;callJob(&j);assert(writes==2&&!lookup&&eq(j.note,"Rejected"));
before="null";callJob(&j);assert(writes==2&&!lookup&&strstr(j.note,"not in"));
hasCredential=0;invoked=1;mode=CALL_LEAVE;callJob(&j);
assert(!asked&&strstr(j.note,"Connect Discord"));
j.panel=1;callJob(&j);
assert(asked==1&&cleared==2&&strstr(j.note,"Disconnect requested"));
strcpy(j.action,"share");mode=SHARE_OPEN;minimized=1;callJob(&j);
assert(asked==2&&front==1&&!minimized&&strstr(j.note,"Go Live"));
mode=SHARE_STOP;callJob(&j);assert(asked==3&&front==1&&eq(j.note,"Stream stopped"));
strcpy(j.action,"camera");mode=VIDEO_ON;callJob(&j);
assert(asked==4&&eq(j.note,"Camera on"));
mode=VIDEO_ON;mutated=1;callJob(&j);assert(asked==4);
mutated=0;invoked=0;callJob(&j);assert(asked==5&&strstr(j.note,"did not confirm"));
available=0;callJob(&j);assert(asked==5&&strstr(j.note,"English Discord"));
available=1;client=0;callJob(&j);assert(asked==5&&strstr(j.note,"Open one"));
client=1;now+=4500;callJob(&j);assert(asked==5&&strstr(j.note,"expired"));
now=100;j.poll=1;callJob(&j);assert(asked==5);
j.poll=0;hasCredential=1;denied=0;allowVideo=1;
callJob(&j);assert(media==1&&asked==5&&strstr(j.note,"Camera requested"));
denied=1;callJob(&j);assert(media==2&&asked==5&&eq(j.note,"No reply"));
strcpy(j.action,"share");mode=SHARE_OPEN;invoked=1;
callJob(&j);assert(media==2&&asked==6);
allowShare=1;denied=0;mode=SHARE_OPEN;callJob(&j);assert(media==2&&asked==7);
available=0;callJob(&j);assert(media==3&&asked==7&&strstr(j.note,"Share requested"));
available=1;j.panel=0;before="null";callJob(&j);assert(media==3&&asked==7&&strstr(j.note,"Join a Discord"));
before="{\"id\":\"123\"}";callJob(&j);assert(media==4&&asked==7&&strstr(j.note,"Share requested"));
denied=1;callJob(&j);assert(media==5&&asked==7&&eq(j.note,"No reply"));
allowShare=0;callJob(&j);assert(media==5&&asked==8&&strstr(j.note,"Go Live"));
''')
