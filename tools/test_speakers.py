"""Test the production speaker queue, snapshots and channel subscriptions using synthetic events."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
src=root/'Discord/src'
speakers=(src/'Speakers.h').read_text().replace('#pragma once','')
room=(src/'Room.h').read_text()
code=r'''
#define AcquireSRWLockExclusive(x)
#define ReleaseSRWLockExclusive(x)
#define AcquireSRWLockShared(x)
#define ReleaseSRWLockShared(x)
#define INVALID_HANDLE_VALUE -1
#define ULONGLONG unsigned long long
#define DWORD unsigned int
#define GetTickCount64() now
#include "SDK/StreamPad.h"
static ULONGLONG now=500,validUntil=8000;
static int pipeHandle=1,subscribed,unsubscribed;
static void resetPipe(void){pipeHandle=-1;}
static int snow(const char *id){return digits(id)&&*id!='0';}
static cJSON *rpc(Job *j,const char *cmd,cJSON *args){
    assert(snow(str(args,"channel_id")));drop(args);
    if(!strncmp(cmd,"SUBSCRIBE.",10))subscribed++;
    else{assert(!strncmp(cmd,"UNSUBSCRIBE.",12));unsubscribed++;}
    return cJSON_CreateObject();
}
static int PeekNamedPipe(int h,DWORD *hdr,int size,DWORD *n,DWORD *all,void *p){*n=0;return 1;}
static int transfer(Job *j,void *body,DWORD size,int wr,ULONGLONG end){assert(0);}
static int frame(Job *j,DWORD op,char *body,DWORD n,ULONGLONG end){assert(0);}
''' + room[room.index('typedef struct {char id[24]'):room.index('static unsigned serial;')] + speakers + r'''
static void event(int start,const char *uid,const char *channel){
    cJSON *e=cJSON_CreateObject(),*data=cJSON_AddObjectToObject(e,"data");
    putS(e,"cmd","DISPATCH");putS(e,"evt",start?"SPEAKING_START":"SPEAKING_STOP");
    putS(data,"user_id",uid);if(channel)putS(data,"channel_id",channel);
    speakingDispatch(e);drop(e);
}
static void expect(const char *s){
    cJSON *list=*recent?cJSON_Parse(recent):cJSON_CreateArray();
    assert(cJSON_IsArray(list)&&cJSON_GetArraySize(list)==strlen(s));
    for(int i=0;s[i];i++)assert(str(cJSON_GetArrayItem(list,i),"name")[0]==s[i]);
    drop(list);
}
'''
check('Speaking order, photos, stops, duplicates, room switches and stale snapshots',code,r'''
Job j={0};
for(int n=0;n<6;n++){
    Person p={0};
    sprintf(p.id,"%llu",((600000000000ULL+n+1)<<22)-1);
    cJSON *v=cJSON_Parse("{\"user\":{\"discriminator\":\"0\",\"avatar\":null}}");
    readAvatar(&p,v,"");
    cJSON *out=cJSON_CreateObject();avatarFields(out,&p);
    assert(get(out,"defaultAvatar")&&num(out,"defaultAvatar")==n&&!get(out,"uid")&&!get(out,"photo"));
    drop(v);drop(out);
}
Person legacy={.id="123456789012345678"};
cJSON *v=cJSON_Parse("{\"user\":{\"discriminator\":\"1234\",\"avatar\":\"bad\"}}");
readAvatar(&legacy,v,"");assert(legacy.defaultAvatar==4&&!*legacy.picture);drop(v);
Person custom={.id="234567890123456789"};
v=cJSON_Parse("{\"user\":{\"avatar\":\"11111111111111111111111111111111\"},\"member\":{\"avatar\":\"a_22222222222222222222222222222222\"}}");
readAvatar(&custom,v,"123456789012345678");
assert(eq(custom.avatarGuild,"123456789012345678")&&eq(custom.picture,"a_22222222222222222222222222222222"));
Person standard={.id="234567890123456789"};readAvatar(&standard,v,"");
assert(!*standard.avatarGuild&&eq(standard.picture,"11111111111111111111111111111111"));drop(v);
for(int i=0;i<11;i++){
    Person *p=roster.people+i;
    sprintf(p->id,"%d",i+1);sprintf(p->name,"%c",'A'+i);p->key=i+8;roster.count++;
}
assert(avatarHash("0123456789abcdef0123456789abcdef"));
assert(avatarHash("a_0123456789abcdef0123456789abcdef"));
assert(!avatarHash("../a.png")&&!avatarHash(""));
strcpy(roster.people[0].picture,"0123456789abcdef0123456789abcdef");
trackChannel(&j,"123");trackChannel(&j,"123");assert(subscribed==2);
event(1,"1",NULL);expect("A");assert(strstr(recent,"photo")&&strstr(recent,"defaultAvatar"));
event(1,"2","123");event(1,"3",NULL);event(1,"4",NULL);expect("DCBA");
event(1,"5",NULL);expect("EDCBA");event(1,"2",NULL);expect("EDCBA");
event(1,"6","777");event(1,"99",NULL);expect("EDCBA");publishActive(1);
event(0,"3",NULL);expect("EDBA");event(0,"5",NULL);expect("DBA");
char out[4096]={0};StreamPadPanelEvent evt={.payload=out,.capacity=sizeof(out)};
speakerSnapshot(&evt);assert(strstr(out,"photo"));now=9000;*out=0;
speakerSnapshot(&evt);assert(!*out);
event(1,"3",NULL);event(1,"5",NULL);
for(int n=6;n<=11;n++)event(1,roster.people[n-1].id,NULL);
expect("KJIHGFECD");event(1,"1",NULL);expect("KJIHGFECD");
event(0,"6",NULL);expect("KJIHGECDB");event(0,"6",NULL);expect("KJIHGECDB");
trackChannel(&j,"456");assert(unsubscribed==2&&subscribed==4);expect("");
event(1,"11","456");expect("K");roster.count--;publishActive(1);expect("");
event(1,"11","456");expect("");roster.count++;publishActive(1);expect("K");
trackChannel(&j,"");assert(unsubscribed==4);forgetSpeakers();expect("");
''')
