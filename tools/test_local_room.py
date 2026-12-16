"""Simulate UI Automation menus. Production local session checks and snapshots."""
from pathlib import Path
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
src=root/'Discord/src'
menu=(src/'MenuReader.h').read_text()
logic=(src/'LocalRoom.h').read_text()
code=r'''
#define LONG int
#define DWORD unsigned
#define AcquireSRWLockExclusive(x)
#define ReleaseSRWLockExclusive(x)
static unsigned long long clockValue=100,validUntil;
#define GetTickCount64() clockValue
static char snapshot[65536];
static struct {char channel[8];} roster;
static int serial;
static int newNumber(void){return ++serial;}
static void clearMembers(void){*roster.channel=0;}
'''+menu[menu.index('typedef struct {LONG'):menu.index('typedef struct {\n    MenuIdentity id;')]+r'''
typedef struct {MenuIdentity id;int percent,muted;} DesktopMenu;
static DesktopMenu shown;
static int calls,failed,open=1;
static int readLocalMenu(DesktopMenu *out){*out=shown;return open;}
static void freeMenu(DesktopMenu *m){}
static int applyLocalMenu(DesktopMenu *m,int mute,int value){
    calls++;
    if(failed)return 0;
    if(mute)shown.muted=value;else shown.percent=value;
    return 1;
}
'''+logic[logic.index('typedef struct'):]
check('Local Discord menu',code,r'''
Job j={.action="desk-room",.panel=1,.epoch=42};
shown=(DesktopMenu){.percent=85,.muted=0};
shown.id.menu.length=shown.id.slider.length=shown.id.mute.length=2;
shown.id.window=3;shown.id.process=8;
localRoom(&j);
assert(strstr(snapshot,"\"desktop\":true")&&strstr(snapshot,"\"moderate\":false")&&strstr(snapshot,"\"volume\":85"));
int key=localSession.key;
strcpy(j.action,"memberVolume");sprintf(j.value,"%d",key*256+100);localRoom(&j);
assert(calls==1&&shown.percent==100&&eq(j.note,"Volume updated"));
strcpy(j.action,"memberMute");sprintf(j.value,"%d",key*256+1);localRoom(&j);
assert(calls==2&&shown.muted==1&&eq(j.note,"Muted for you"));
strcpy(j.action,"memberDisconnect");localRoom(&j);assert(calls==2);
strcpy(j.action,"memberMute");shown.id.menu.values[1]++;localRoom(&j);
assert(!localSession.key&&calls==2&&!strstr(snapshot,"\"volume\""));
strcpy(j.action,"desk-room");localRoom(&j);assert(localSession.key!=key);
key=localSession.key;
strcpy(j.action,"memberVolume");sprintf(j.value,"%d",key*256+201);localRoom(&j);assert(calls==2);
sprintf(j.value,"%d",key*256+144);shown.percent=-1;localRoom(&j);assert(calls==2);
shown.percent=10;failed=1;localRoom(&j);assert(calls==3&&!eq(j.note,"Volume updated"));
clockValue+=6000;localRoom(&j);assert(calls==3);
strcpy(j.action,"desk-room");localRoom(&j);
strcpy(j.action,"memberMute");sprintf(j.value,"%d",localSession.key*256);j.epoch++;localRoom(&j);
assert(calls==3);
open=0;strcpy(j.action,"desk-room");localRoom(&j);
assert(!localSession.key&&strstr(snapshot,"\"members\":[]")&&!strstr(snapshot,"\"key\""));
''')
