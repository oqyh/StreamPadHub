// Exercise the real plugin entry point without Windows or a running mixer.
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../src/vm_commands.h"

static int mixerOn,online=1,writes,stops;
static uint64_t clockMs=1000;
static const char *lastScript;
static int pollVm(uint64_t now){(void)now;return online?0:-1;}
static uint64_t vmTime(void){return clockMs;}
static void vmShutdown(void){stops++;}
static int readValue(const char *name,float *out){
    if(strcmp(name,"Strip[3].A2")&&strcmp(name,"Strip[4].A2"))return 0;
    *out=(float)mixerOn;return 1;
}
static int writeValues(const char *s){writes++;lastScript=s;return 1;}
#define STREAM_PAD_TEST_DRIVER 1
#include "../src/plugin.c"

static const char *field(const void *ctx,const char *key){
    if(!strcmp(key,"check"))return ctx?(const char *)ctx:VM_ON_EXAMPLE;
    return !strcmp(key,"on")?VM_ON_EXAMPLE:VM_OFF_EXAMPLE;
}
static int sendEvent(StreamPadEvent *e,unsigned event){
    e->event=event;e->message[0]=0;return StreamPadPlugin(e);
}
int main(void){
    StreamPadEvent e={.abi=1,.size=sizeof(e),.revision=1,.slot=3};
    assert(StreamPadPlugin(NULL)!=0);
    e.abi=2;assert(sendEvent(&e,SP_LOAD));e.abi=1;
    assert(!sendEvent(&e,SP_LOAD));
    e.action="toggle";e.value=field;
    e.context="invalid";assert(sendEvent(&e,SP_VALIDATE)&&*e.message&&!writes);
    e.context=NULL;assert(!sendEvent(&e,SP_VALIDATE));
    assert(!sendEvent(&e,SP_STATE)&&e.state==0&&!writes);
    assert(!sendEvent(&e,SP_PRESS)&&e.state==1&&!strcmp(lastScript,VM_ON_EXAMPLE));
    assert(sendEvent(&e,SP_PRESS)&&writes==1);
    mixerOn=1;
    assert(!sendEvent(&e,SP_STATE)&&e.state==1);
    assert(!sendEvent(&e,SP_HOLD)&&e.state==0&&!strcmp(lastScript,VM_OFF_EXAMPLE));
    assert(writes==2);
    online=0;assert(!sendEvent(&e,SP_STATE)&&e.state==-1);
    assert(sendEvent(&e,SP_PRESS)&&*e.message&&writes==2);
    online=1;assert(!sendEvent(&e,SP_IDLE));
    assert(!sendEvent(&e,SP_PRESS)&&writes==3);
    assert(!sendEvent(&e,SP_UNLOAD)&&stops==2);
    puts("ABI, validation, state, ON/OFF, repeat suppression, offline, idle and unload passed.");
}
