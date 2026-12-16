#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/vm_commands.h"

static int mixerOn,online=1,writes,stops;
static uint64_t clockMs=1000;
static char lastScript[1024];
static int pollVm(uint64_t now){(void)now;return online?0:-1;}
static uint64_t vmTime(void){return clockMs;}
static void vmShutdown(void){stops++;}
static int readValue(const char *name,float *out){
    if(!strcmp(name,"Strip[2].Gain")){*out=-7.25f;return 1;}
    if(!strcmp(name,"Strip[3].Gain")||!strcmp(name,"Bus[1].Gain")){*out=0.0f;return 1;}
    if(strcmp(name,"Strip[2].A2")&&strcmp(name,"Strip[3].A2")&&strcmp(name,"Strip[4].A2"))return 0;
    *out=(float)mixerOn;return 1;
}
static int writeValues(const char *s){writes++;snprintf(lastScript,sizeof(lastScript),"%s",s);return 1;}
#define STREAM_PAD_TEST_DRIVER 1
#include "../src/plugin.c"

static const char *field(const void *ctx,const char *key){
    if(!strcmp(key,"check"))return ctx?(const char *)ctx:VM_ON_EXAMPLE;
    return !strcmp(key,"on")?VM_ON_EXAMPLE:VM_OFF_EXAMPLE;
}
static const char *guideFields(const void *ctx,const char *key){
    (void)ctx;
    return !strcmp(key,"off")?"Strip[2].A2 = 0":"Strip[2].A2 = 1";
}
static const char *gainField(const void *ctx,const char *key){
    return !strcmp(key,"targets")?(const char *)ctx:"Horizontal";
}
static int sendEvent(StreamPadEvent *e,unsigned event){
    e->event=event;e->message[0]=0;return StreamPadPlugin(e);
}
int main(void){
    StreamPadEvent e={.abi=1,.size=sizeof(e),.revision=1,.slot=3};
    assert(StreamPadPlugin(NULL)!=0);
    e.abi=2;assert(sendEvent(&e,SP_LOAD));e.abi=1;
    assert(!sendEvent(&e,SP_LOAD));
    e.action="toggle";assert(sendEvent(&e,SP_VALIDATE));
    e.action="missing";e.value=field;assert(sendEvent(&e,SP_PRESS)&&!writes);
    e.action="toggle";e.value=field;
    assert(sendEvent(&e,SP_DB_WRITE)&&!writes);
    e.context="invalid";assert(sendEvent(&e,SP_VALIDATE)&&*e.message&&!writes);
    e.context=NULL;assert(!sendEvent(&e,SP_VALIDATE));
    assert(!sendEvent(&e,SP_STATE)&&e.state==0&&!writes);
    assert(!sendEvent(&e,SP_PRESS)&&e.state==SP_ON&&!strcmp(lastScript,VM_ON_EXAMPLE));
    assert(!strcmp(e.message,"ON command sent"));
    assert(!sendEvent(&e,SP_STATE)&&e.state==SP_OFF&&writes==1);
    assert(sendEvent(&e,SP_PRESS)&&writes==1);
    mixerOn=1;
    assert(!sendEvent(&e,SP_STATE)&&e.state==1);
    assert(!sendEvent(&e,SP_HOLD)&&e.state==SP_OFF&&!strcmp(lastScript,VM_OFF_EXAMPLE));
    assert(!strcmp(e.message,"OFF command sent"));
    assert(writes==2);
    online=0;assert(!sendEvent(&e,SP_STATE)&&e.state==SP_UNAVAILABLE);
    assert(sendEvent(&e,SP_PRESS)&&*e.message&&writes==2);
    online=1;assert(!sendEvent(&e,SP_IDLE));
    assert(!sendEvent(&e,SP_PRESS)&&writes==3);
    assert(!sendEvent(&e,SP_UNLOAD)&&stops==2);
    e.value=guideFields;e.revision++;mixerOn=0;
    assert(!sendEvent(&e,SP_LOAD)&&!sendEvent(&e,SP_VALIDATE));
    assert(!sendEvent(&e,SP_PRESS)&&e.state==1&&!strcmp(lastScript,"Strip[2].A2 = 1"));
    mixerOn=1;clockMs+=500;
    assert(!sendEvent(&e,SP_PRESS)&&e.state==0&&!strcmp(lastScript,"Strip[2].A2 = 0"));
    assert(!sendEvent(&e,SP_UNLOAD));
    int base=writes;
    e.action="gain";e.value=gainField;e.context="API: Strip[2].Gain = 0.00;Strip[3].Gain;Bus[1].Gain;Strip[2].Gain";
    assert(!sendEvent(&e,SP_LOAD)&&!sendEvent(&e,SP_VALIDATE));
    assert(!sendEvent(&e,SP_PRESS)&&!sendEvent(&e,SP_HOLD)&&writes==base);
    assert(!sendEvent(&e,SP_DB_READ)&&e.state==-725&&writes==base);
    e.state=-125;assert(!sendEvent(&e,SP_DB_WRITE)&&writes==base+1);
    assert(!strcmp(lastScript,"Strip[2].Gain = -1.25;Strip[3].Gain = -1.25;Bus[1].Gain = -1.25"));
    e.context="Strip[2].Gain";
    for(int i=-6000;i<=1200;i++){
        e.state=i;assert(!sendEvent(&e,SP_DB_WRITE)&&e.state==i);
        char expected[80];snprintf(expected,sizeof(expected),"Strip[2].Gain = %.2f",i/100.0);
        assert(!strcmp(lastScript,expected));
    }
    base=writes;
    e.state=1201;assert(sendEvent(&e,SP_DB_WRITE));
    e.state=-6001;assert(sendEvent(&e,SP_DB_WRITE));
    const char *bad[]={"",";","Strip[2].Gain;Strip[3].Mute","Strip[-1].Gain","Bus[4].Gain = x","Strip[1].Gain;;Bus[0].Gain","Strip[7].Gain = 7;command","Strip[2].GainLayer[0]"};
    for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);i++){
        e.context=bad[i];e.state=0;assert(sendEvent(&e,SP_VALIDATE)&&sendEvent(&e,SP_DB_WRITE));
    }
    e.context="Strip[2].Gain;Strip[8].Gain";e.state=0;
    assert(sendEvent(&e,SP_DB_READ)&&e.state==0&&sendEvent(&e,SP_DB_WRITE));
    online=0;e.context="Strip[2].Gain";
    assert(sendEvent(&e,SP_DB_READ)&&sendEvent(&e,SP_DB_WRITE)&&writes==base);
    assert(!sendEvent(&e,SP_UNLOAD));
    puts("Gain read without writes, 7201 levels, linked targets, missing targets, invalid values and mixer offline passed.");
    puts("ABI, validation, state, ON/OFF, repeat suppression, offline, idle and unload passed.");
}
