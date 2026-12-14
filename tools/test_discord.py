"""Run the production Discord key/parser, room and permission logic against synthetic IPC and REST replies."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
src=root/'Discord/src'
plugin=(src/'plugin.c').read_text()
room=(src/'Room.h').read_text()
rpc=(src/'Rpc.h').read_text()
prefix=prefix.replace('strcpy(out,"test")','strcpy(out,*key==L\'r\'?"42:test":"test")')
code=r'''
#define VK_F12 123
#define VK_CONTROL 17
#define VK_MENU 18
#define VK_LWIN 91
#define VK_DELETE 46
#define VK_NUMPAD0 96
#define VK_F24 135
#define SP_PANEL_CAPACITY 65536
#define RPC_KEY L"rpc"
#define BOT_KEY L"bot"
#define SRWLOCK int
#define SRWLOCK_INIT 0
#define AcquireSRWLockExclusive(x)
#define ReleaseSRWLockExclusive(x)
#define AcquireSRWLockShared(x)
#define ReleaseSRWLockShared(x)
#define BCryptGenRandom(a,b,c,d)
typedef struct {char *payload;unsigned capacity;} StreamPadPanelEvent;
static unsigned long long now=20;
#define GetTickCount64() now
static char selfId[]="11";
static const char *current;
static int writes;
static int ensureRpc(Job *j){return hasCredential;}
static cJSON *rpc(Job *j,const char *cmd,cJSON *arg){
    if(eq(cmd,"GET_SELECTED_VOICE_CHANNEL"))return cJSON_Parse(current);
    assert(eq(cmd,"SET_USER_VOICE_SETTINGS")&&eq(str(arg,"user_id"),"22"));
    ++writes;
    if(writes==1)assert(num(arg,"volume")==143);
    else assert(flag(arg,"mute"));
    return arg;
}
static int deny,departed,disconnects;
static cJSON *httpAuth(const char *scheme,Job *j,const WCHAR *host,const WCHAR *verb,const char *path,const char *secret,const char *client,cJSON *body){
    assert(eq(scheme,"Bot")&&eq(secret,"test"));
    if(!wcscmp(verb,L"PATCH")){
        assert(eq(path,"/api/v10/guilds/33/members/22"));
        assert(!deny&&!departed&&cJSON_IsNull(get(body,"channel_id"))&&cJSON_GetArraySize(body)==1);
        ++disconnects;return cJSON_CreateObject();
    }
    assert(!wcscmp(verb,L"GET"));
    if(strstr(path,"users/@me"))return cJSON_Parse("{\"id\":\"44\",\"bot\":true}");
    if(strstr(path,"members/11"))return cJSON_Parse("{\"user\":{\"id\":\"11\"},\"roles\":[]}");
    if(strstr(path,"members/44"))return cJSON_Parse("{\"user\":{\"id\":\"44\"},\"roles\":[]}");
    if(strstr(path,"voice-states/11"))return cJSON_Parse("{\"channel_id\":\"55\",\"user_id\":\"11\"}");
    if(strstr(path,"voice-states/22"))return cJSON_Parse(departed?"{\"channel_id\":\"66\",\"user_id\":\"22\"}":"{\"channel_id\":\"55\",\"user_id\":\"22\"}");
    if(strstr(path,"channels/66"))return NULL;
    if(strstr(path,"channels/55")){
        cJSON *o=cJSON_Parse("{\"guild_id\":\"33\",\"id\":\"55\",\"permission_overwrites\":[]}");
        if(deny){
            cJSON *v=cJSON_CreateObject();putS(v,"id",deny==1?"11":"44");putN(v,"type",1);putS(v,"deny","16777216");
            cJSON_AddItemToArray(get(o,"permission_overwrites"),v);
        }
        return o;
    }
    assert(eq(path,"/api/v10/guilds/33"));
    return cJSON_Parse("{\"id\":\"33\",\"owner_id\":\"99\",\"roles\":[{\"id\":\"33\",\"permissions\":\"17826816\"}]}");
}
static void auth(void){test("users/@me","{\"id\":\"11\"}","GET");}
'''
code+=rpc[rpc.index('static int snow'):rpc.index('static int discordProcess')]
code+=(src/'Keys.h').read_text().replace('#pragma once','')
code+=plugin[plugin.index('static int localKey'):plugin.index('static int runningDiscord')]
code+=(src/'Moderation.h').read_text().replace('#pragma once','')
code+=room[room.index('static SRWLOCK'):room.index('static void serviceJob')]
code+=r'''
#define VK_PRIOR 33
#define VK_DOWN 40
#define VK_INSERT 45
#define VK_DIVIDE 111
#define VK_SNAPSHOT 44
#define SP_STATE 1
#define SP_HOLD 2
#define SP_PRESS 3
#define INPUT_KEYBOARD 1
#define KEYEVENTF_KEYUP 2
#define KEYEVENTF_EXTENDEDKEY 1
#define MapVirtualKeyW(k,m) (k)
#define GetAsyncKeyState(k) 0
#define GetModuleHandleExW(a,b,c) 1
#define CreateThread(a,b,c,d,e,f) ((void*)1)
#define CloseHandle(h) 1
#define FreeLibrary(h)
#define GetWindowThreadProcessId(h,p) (*(p)=focused)
#define discordProcess(x) (x)
#define runningDiscord() opened
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef unsigned long long ULONGLONG;
typedef void *HANDLE,*HMODULE;
typedef struct {int type;struct {WORD wVk,wScan;int dwFlags;} ki;} INPUT;
static int opened,focused,delivered[32],nkeys,partial;
static unsigned SendInput(unsigned n,INPUT *k,int size){
    if(partial){n=partial;partial=0;}
    for(int i=0;i<n;i++)delivered[nkeys++]=(k[i].ki.dwFlags&KEYEVENTF_KEYUP)?-k[i].ki.wVk:k[i].ki.wVk;
    return n;
}
'''
code+=plugin[plugin.index('static unsigned heldCount'):plugin.index('static void shutdownService')]
code+=plugin[plugin.index('static int sendKeys'):plugin.index('static void run(Job')]

check('Discord',code,r'''
int keys[5];
assert(validChord("Ctrl+Alt+M",keys)==3&&keys[0]==17&&keys[2]=='M');
assert(validChord("F13",keys)==1&&!validChord("Win+A",keys)&&!validChord("Ctrl+Ctrl+M",keys));
assert(!validChord("M",keys)&&!validChord("Ctrl+Alt+Delete",keys));
Job mic={.action="mute"};
assert(immediate(&mic,SP_PRESS)==-1&&!nkeys);
assert(immediate(&mic,SP_STATE)==-1&&!nkeys);
hasCredential=0;
assert(immediate(&mic,SP_PRESS)==1&&!nkeys&&strstr(mic.note,"Focus Discord"));
focused=opened=1;assert(!immediate(&mic,SP_PRESS)&&nkeys==6);
assert(delivered[0]==17&&delivered[1]==16&&delivered[2]=='M'&&delivered[3]==-'M'&&delivered[4]==-16&&delivered[5]==-17);
focused=0;strcpy(mic.mode,"F13");assert(!immediate(&mic,SP_PRESS)&&nkeys==8);
assert(delivered[6]==124&&delivered[7]==-124);
opened=0;assert(immediate(&mic,SP_PRESS)==1&&nkeys==8);
Job hold={.action="talk",.mode="Ctrl+Alt+P",.slot=4};
opened=1;assert(!immediate(&hold,SP_PRESS)&&heldCount==3);
assert(!immediate(&hold,SP_PRESS)&&nkeys==11);
assert(!immediate(&hold,SP_HOLD)&&!heldCount&&nkeys==14);
assert(delivered[11]==-'P'&&delivered[12]==-18&&delivered[13]==-17);
partial=2;assert(immediate(&hold,SP_PRESS)==1&&!heldCount&&nkeys==18);
assert(delivered[16]==-18&&delivered[17]==-17);
hasCredential=1;
Job j={.action="desk-room",.panel=1};assert(!check(&j));
current="{\"id\":\"55\",\"name\":\"Studio\",\"guild_id\":\"33\",\"voice_states\":[{\"user\":{\"id\":\"11\"}},{\"user\":{\"id\":\"22\",\"username\":\"Guest\"},\"volume\":132}]}";
auth();roomAction(&j);
assert(roster.count==2&&canMove);
roomAction(&j);
char data[65536]={0};StreamPadPanelEvent view={data,sizeof(data)};
memberSnapshot(&view);
assert(strstr(data,"Guest")&&strstr(data,"\"volume\":132")&&strstr(data,"\"moderate\":true")&&!strstr(data,"\"id\":"));
int key=roster.people[1].key;
strcpy(j.action,"memberVolume");sprintf(j.value,"%d",key*256+143);assert(!check(&j));roomAction(&j);
strcpy(j.action,"memberMute");sprintf(j.value,"%d",key*256+1);roomAction(&j);assert(writes==2);
sprintf(j.value,"%d",roster.people[0].key*256);roomAction(&j);assert(writes==2);
strcpy(j.action,"memberDisconnect");sprintf(j.value,"%d",key*256);
auth();roomAction(&j);assert(disconnects==1);
for(deny=1;deny<=2;deny++){canMove=1;auth();roomAction(&j);assert(!canMove&&disconnects==1);}
deny=0;departed=1;canMove=1;auth();roomAction(&j);assert(!canMove&&disconnects==1);
current="{\"id\":\"66\",\"guild_id\":\"33\",\"voice_states\":[{\"user\":{\"id\":\"22\"}}]}";
strcpy(j.action,"memberMute");roomAction(&j);assert(writes==2&&strstr(j.note,"room changed"));
strcpy(j.action,"desk-room");auth();roomAction(&j);assert(roster.people[0].key!=key);
now+=10000;*data=0;memberSnapshot(&view);assert(!*data);
strcpy(j.action,"memberMute");sprintf(j.value,"%d",roster.people[0].key*256);roomAction(&j);assert(writes==2);
hasCredential=0;roomAction(&j);assert(!roster.count&&!*snapshot);
''')
