"""Exercise the production request builders on Linux without credentials, network, keyboard or app access."""
from pathlib import Path
import subprocess,tempfile,json
root=Path(__file__).resolve().parents[1]
shared=root/'Shared'
runtime=(shared/'Runtime.h').read_text()
network=(shared/'Network.h').read_text()
prefix=r'''
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include "SDK/vendor/cJSON.c"
typedef wchar_t WCHAR;
typedef int HINTERNET,HWND;
typedef unsigned ULONG;
typedef union {unsigned long long QuadPart;struct {unsigned LowPart,HighPart;};} ULARGE_INTEGER;
typedef struct {unsigned dwLowDateTime,dwHighDateTime;} FILETIME;
typedef struct {unsigned wYear,wMonth,wDay,wHour,wMinute,wSecond,wMilliseconds;} SYSTEMTIME;
#define GetSystemTimeAsFileTime(p) memset(p,0,sizeof(*(p)))
#define FileTimeToSystemTime(a,p) memset(p,0,sizeof(*(p)))
#define Sleep(ms)
#define OBS_SCENE_PANEL
#define SECRET_CAP 2561
#define SecureZeroMemory(a,n) memset(a,0,n)
#define _stricmp strcasecmp
''' +runtime[runtime.index('#define eq'):runtime.index('static int wideText')]+ runtime[runtime.index('typedef struct Job'):runtime.index('static const char *check')]+network[network.index('static int urlpart'):network.index('static HINTERNET wsOpen')]+r'''
static int active(Job *j){return 1;}
static int browser(const char *url){assert(!strncmp(url,"https://",8));return 1;}
static void account(Job *j,const WCHAR *k,const WCHAR *title,const WCHAR *hint){assert(0);}
static int hasCredential=1;
static int readSecret(const WCHAR *key,char *out){if(!hasCredential)return 0;strcpy(out,"test");return 1;}
static const char *paths[10],*answers[10],*verbs[10];
static int indexNext;
static char *sent;
static void test(const char *path,const char *reply,const char *verb){
    indexNext=0;memset(paths,0,sizeof(paths));paths[0]=path;answers[0]=reply;verbs[0]=verb;
}
static void also(const char *path,const char *reply,const char *verb){
    int i=0;while(paths[i])i++;paths[i]=path;answers[i]=reply;verbs[i]=verb;
}
static cJSON *http(Job *j,const WCHAR *host,const WCHAR *verb,const char *url,const char *secret,const char *client,cJSON *d){
    int i=indexNext++;assert(paths[i]&&strstr(url,paths[i])&&verb[0]==verbs[i][0]&&verb[1]==verbs[i][1]);
    assert(eq(secret,"test"));free(sent);sent=d?cJSON_PrintUnformatted(d):NULL;
    if(!answers[i]){note(j,"Renew token");return NULL;}
    return cJSON_Parse(answers[i]);
}
'''
def check(folder,src,tests):
    with tempfile.TemporaryDirectory() as d:
        out=Path(d)/'case'
        code=prefix+src+'\nint main(void){\n'+tests+'\nfree(sent);return 0;}\n'
        subprocess.run(['gcc','-std=gnu11','-fsanitize=address,undefined','-no-pie','-I',str(shared),'-x','c','-','-lm','-o',out],input=code.encode(),check=True)
        subprocess.run([out],check=True)
    print(folder,'passed')
def source(name):
    code=(root/name/'src/plugin.c').read_text().split('Shared/Runtime.h"')[1]
    assert code.count('SP_PLUGIN_ALL(serviceEvent)')==1
    return code.replace('SP_PLUGIN_ALL(serviceEvent)','')
check('YouTube',source('YouTube'),r'''
Job j={.action="chat",.target="live123",.value="quote\" & 🌟"};
test("/videos?part=liveStreamingDetails&id=live123","{\"items\":[{\"liveStreamingDetails\":{\"activeLiveChatId\":\"C\"}}]}","GET");
also("/liveChat/messages?part=snippet","{}","POST");run(&j);
assert(indexNext==2&&eq(j.note,"Sent")&&strstr(sent,"quote\\\" & 🌟"));
strcpy(j.action,"desk-live");test("/videos?part=liveStreamingDetails&id=live123","{\"items\":[{\"liveStreamingDetails\":{\"actualStartTime\":\"2026\",\"concurrentViewers\":\"42\"}}]}","GET");
run(&j);assert(j.flags==1&&eq(j.note,"LIVE / 42 watching"));
strcpy(j.action,"start");test("broadcastStatus=live","{}","POST");run(&j);assert(eq(j.note,"Accepted"));
strcpy(j.action,"stop");test("broadcastStatus=complete","{}","POST");run(&j);
strcpy(j.target,"abc&other=1");assert(check(&j));
j=(Job){.action="viewers"};
test("broadcastStatus=active","{\"items\":[{\"id\":\"one\"},{\"id\":\"two\"}]}","GET");run(&j);assert(eq(j.note,"Choose video"));
test("broadcastStatus=active",NULL,"GET");run(&j);assert(eq(j.note,"Renew token"));
j=(Job){.action="desk-live",.target="live123",.flags=-1};
test("liveStreamingDetails","{\"items\":[]}","GET");run(&j);assert(j.flags==-1&&strstr(j.note,"access"));
memset(j.target,'x',65);assert(check(&j));test("never",NULL,"GET");run(&j);assert(!indexNext);
hasCredential=0;run(&j);assert(!indexNext&&eq(j.note,"Connect"));
''')
kick=source('Kick')
kick=kick[:kick.index('static int sendCommand')]+'static void moderation(Job *j){assert(0);}\n'+kick[kick.index('static cJSON *ttsEnabled'):]
check('Kick',kick,r'''
Job j={.action="tts",.mode="Toggle"};
test("/tts/settings","{\"data\":{\"tts_enabled\":true}}","GET");also("/tts/settings","{}","PATCH");run(&j);
assert(indexNext==2&&strstr(sent,"\"tts_enabled\":false")&&eq(j.note,"TTS off"));
j=(Job){.action="desk-speech",.level=-1,.flags=-1};
test("/tts/settings","{\"data\":{\"tts_enabled\":true,\"global_tts_volume\":0.32}}","GET");run(&j);
assert(j.level==32&&j.flags==1);
j=(Job){.action="clip",.target="12345",.value="45"};
test("/public/v1/chat","{\"data\":{\"is_sent\":true}}","POST");run(&j);
assert(strstr(sent,"!clip 45")&&strstr(sent,"12345")&&eq(j.note,"Sent"));
strcpy(j.value,"-1");assert(check(&j));
j=(Job){.action="tts",.mode="Toggle"};
test("/tts/settings",NULL,"GET");run(&j);assert(indexNext==1&&eq(j.note,"Renew token"));
test("/tts/settings","{}","GET");run(&j);assert(indexNext==1&&eq(j.note,"Use On or Off"));
j=(Job){.action="tts",.mode="On"};
test("/tts/settings","{\"tts_enabled\":false}","PATCH");run(&j);assert(eq(j.note,"Check speech settings"));
j=(Job){.action="volume",.value="43"};
test("/tts/settings","{}","PATCH");run(&j);assert(strstr(sent,"0.43"));
hasCredential=0;test("never",NULL,"GET");run(&j);assert(!indexNext&&eq(j.note,"Connect bot"));
strcpy(j.action,"chat");run(&j);assert(!indexNext&&eq(j.note,"Connect Kick"));
''')
tw=source('Twitch').replace('#include "Events.h"',r'''
#define AcquireSRWLockShared(x) ((void)0)
#define ReleaseSRWLockShared(x) ((void)0)
#define GetTickCount64() 100
static struct {int live,open,until,count;char state[32],alert[32];} events;
static void shutdownService(void){}
static void giveaway(Job *j,Session *s){assert(0);}
''')
check('Twitch',tw,r'''
Session s={.user="42",.access="test",.client="client"};
Job j={.action="slow",.mode="Toggle",.value="11"};
test("/helix/chat/settings?broadcaster_id=42&moderator_id=42","{\"data\":[{\"slow_mode\":false}]}","GET");
also("/helix/chat/settings","{}","PATCH");execute(&j,&s);assert(indexNext==2&&strstr(sent,"slow_mode_wait_time\":11")&&eq(j.note,"On"));
j=(Job){.action="desk-chat",.flags=-1};
test("/helix/chat/settings","{\"data\":[{\"slow_mode\":false,\"unique_chat_mode\":true,\"subscriber_mode\":true,\"non_moderator_chat_delay\":true}]}","GET");
execute(&j,&s);assert(j.flags==50&&eq(j.note,"3 active"));
events.live=events.open=1;events.count=42;j=(Job){.action="desk-events"};run(&j);
assert(j.flags==3&&strstr(j.note,"42 entries"));
j=(Job){.action="details",.target="Stream",.value="Arts & Crafts",.extra="Music, Creative"};
test("games?name=Arts%20%26%20Crafts","{\"data\":[{\"id\":\"45\"}]}","GET");also("channels?broadcaster_id=42","{}","PATCH");
execute(&j,&s);assert(strstr(sent,"Creative")&&strstr(sent,"game_id\":\"45"));
j=(Job){.action="clipchat"};test("clips?broadcaster_id=42","{\"data\":[{\"id\":\"Found-Clip\"}]}","POST");
also("clips?id=Found-Clip","{\"data\":[{\"id\":\"Found-Clip\"}]}","GET");also("chat/messages","{\"data\":[{\"is_sent\":true}]}","POST");
execute(&j,&s);assert(strstr(sent,"https://clips.twitch.tv/Found-Clip")&&eq(j.note,"Shared"));
j=(Job){.action="monitor",.target="test",.poll=1};
test("streams?user_login=test","{\"data\":[{\"viewer_count\":210}]}","GET");execute(&j,&s);assert(eq(j.note,"LIVE 210"));
test("streams?user_login=test","{}","GET");execute(&j,&s);assert(strstr(j.note,"unavailable"));
j=(Job){.action="slow",.mode="Toggle",.value="10"};
test("chat/settings","{\"data\":[{}]}","GET");execute(&j,&s);assert(indexNext==1&&eq(j.note,"Check access"));
test("chat/settings",NULL,"GET");execute(&j,&s);assert(indexNext==1&&eq(j.note,"Renew token"));
j=(Job){.action="chat",.value="hello"};
test("chat/messages","{\"data\":[{\"is_sent\":false}]}","POST");execute(&j,&s);assert(eq(j.note,"Chat blocked"));
test("oauth2/validate","{}","GET");run(&j);assert(indexNext==1&&eq(j.note,"Use user token"));
hasCredential=0;test("never",NULL,"GET");run(&j);assert(!indexNext&&eq(j.note,"Connect"));
''')
obs=source('OBSStudio')
obs=r'''
#define MAX_PATH 260
#define SHGetFolderPathW(a,b,c,d,e) 1
#define FAILED(x) (x)
#define WideCharToMultiByte(a,b,c,d,e,f,g,h) 0
#define GetLocalTime(t) memset(t,0,sizeof(*(t)))
static cJSON *call(Job *j,HINTERNET ws,const char *type,cJSON *body){
    int i=indexNext++;assert(eq(paths[i],type));free(sent);
    sent=body?cJSON_PrintUnformatted(body):NULL;drop(body);
    return cJSON_Parse(answers[i]);
}
'''+obs[obs.index('static void execute('):obs.index('static void run(')]
check('OBS Studio',obs,r'''
Job j={.action="source",.target="Main",.value="Camera"};
test("GetSceneItemId","{\"sceneItemId\":4}","");also("GetSceneItemEnabled","{\"sceneItemEnabled\":false}","");also("SetSceneItemEnabled","{}","");
execute(&j,1);assert(indexNext==3&&strstr(sent,"sceneItemEnabled\":true")&&strstr(sent,"sceneItemId\":4"));
j=(Job){.action="desk-scenes",.preview=1,.target="Live",.value="Break"};
test("GetSceneList","{\"currentProgramSceneName\":\"Live\",\"currentPreviewSceneName\":\"Break\"}","");
execute(&j,1);assert(j.flags==2&&eq(j.note,"Preview"));
j=(Job){.action="desk-input",.target="Mic"};test("GetInputVolume","{\"inputVolumeMul\":0.572}","");also("GetInputMute","{\"inputMuted\":true}","");
execute(&j,1);assert(indexNext==2&&j.flags==1&&j.level==57);
j=(Job){.action="desk-studio"};test("GetStreamStatus","{\"outputActive\":true}","");also("GetRecordStatus","{\"outputActive\":true,\"outputPaused\":true}","");also("GetReplayBufferStatus","{\"outputActive\":false}","");
execute(&j,1);assert(j.flags==7&&eq(j.note,"LIVE / Paused"));
j=(Job){.action="media",.mode="RESTART",.target="Intro"};test("TriggerMediaInputAction","{}","");execute(&j,1);
assert(strstr(sent,"OBS_WEBSOCKET_MEDIA_INPUT_ACTION_RESTART"));
j=(Job){.action="status",.mode="Record"};test("GetRecordStatus","{\"outputActive\":true,\"outputPaused\":true}","");
execute(&j,1);assert(eq(j.note,"Paused"));
j=(Job){.action="studio"};
test("GetStudioModeEnabled","{}","");execute(&j,1);assert(indexNext==1&&strstr(j.note,"unavailable"));
j=(Job){.action="source",.target="Main",.value="Camera"};
test("GetSceneItemId","{\"sceneItemId\":4}","");also("GetSceneItemEnabled","{}","");
execute(&j,1);assert(indexNext==2&&strstr(j.note,"unavailable"));
test("GetSceneItemId","{}","");execute(&j,1);assert(indexNext==1&&strstr(j.note,"unavailable"));
j=(Job){.action="desk-input",.target="Mic",.flags=-1};
test("GetInputVolume","{\"inputVolumeMul\":0.6}","");also("GetInputMute","{}","");
execute(&j,1);assert(j.flags==-1&&strstr(j.note,"unavailable"));
''')
for name in ('YouTube','Kick','Discord','OBSStudio','Twitch'):
    m=json.loads((root/name/'plugin.json').read_text())
    src=source(name)
    if name=='Twitch':src+=(root/name/'src/Events.h').read_text()
    for a in m['actions']:
        assert a['image'] in m['packageFiles']
        if a.get('controls'):continue
        keys={'target','value','extra','mode'}
        if name=='Discord':keys|={'leave_mode','join_mode'}
        assert all(f['key'] in keys for f in a.get('fields',[]))
        if name!='Discord':assert f'IS("{a["id"]}")' in src,a
print('Service manifests and action routes passed.')
