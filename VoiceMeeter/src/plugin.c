// ABI 1 entry point. The host serializes these callbacks on its device worker.
#include <stdint.h>
#include <stdio.h>
#include "../SDK/StreamPad.h"
#include "vm_commands.h"
#ifndef STREAM_PAD_TEST_DRIVER
#include "vm_remote.h"
#endif

#include "vm_gain.h"

// Ignore a repeat while the mixer still reports the state before the last write.
static struct {
    uint64_t lastWrite;
    int writeSlot,writeFrom;
    unsigned writeRevision;
} pending;

static const char *press(StreamPadEvent *e){
    int id=e->slot; unsigned revision=e->revision;
    const char *check=e->value(e->context,"check");
    if(!*check)return "Enter a Mode 1 Check in Stream Pad.";
    uint64_t now=vmTime();
    if(pollVm(now)<0)return "Open VoiceMeeter on the Stream Pad PC, then try again.";
    int state=vmEvaluate(check,readValue);
    if(state<0)return "VoiceMeeter could not read Mode 1 Check. Verify the strip, bus and parameter names.";
    if(pending.lastWrite&&pending.writeRevision==revision&&pending.writeSlot==id&&state==pending.writeFrom&&now-pending.lastWrite<400)
        return "Waiting for VoiceMeeter to apply the previous press.";
    const char *script=e->value(e->context,state?"off":"on");
    if(!*script)return state?"Enter a Mode 2 Key Press in Stream Pad.":"Enter a Mode 1 Key Press in Stream Pad.";
    if(vmEvaluate(script,readValue)<0)return "VoiceMeeter could not read a Key Press parameter. Check the assignments in Stream Pad.";
    if(!writeValues(script))return "VoiceMeeter could not apply the Key Press.";
    pending.lastWrite=now;pending.writeSlot=id;pending.writeRevision=revision;pending.writeFrom=state;
    e->state=!state;return NULL;
}

SP_EXPORT int StreamPadPlugin(StreamPadEvent *e){
    if(!e||e->abi!=1||e->size<sizeof(*e))return 1;
    if(e->event==SP_UNLOAD||e->event==SP_IDLE){
        vmShutdown();memset(&pending,0,sizeof(pending));return 0;
    }
    if(e->event==SP_LOAD)return 0;
    if(!e->action||!e->value)return 1;
    if(!strcmp(e->action,"gain")){
        const char *issue=gainEvent(e);
        if(issue)snprintf(e->message,sizeof(e->message),"%s",issue);
        return issue!=NULL;
    }
    if(strcmp(e->action,"toggle"))return 1;
    const char *error=NULL;
    if(e->event==SP_VALIDATE){
        const char *keys[]={"check","on","off"};
        for(int i=0;i<3;i++){
            const char *v=e->value(e->context,keys[i]);
            if(*v&&vmEvaluate(v,NULL)<0)error="Use numeric Strip or Bus assignments separated by semicolons, e.g. Strip[3].A2 = 1.";
        }
    }else if(e->event==SP_STATE){
        e->state=-1;
        if(pollVm(vmTime())>=0)e->state=vmEvaluate(e->value(e->context,"check"),readValue);
    }else if(e->event==SP_PRESS||e->event==SP_HOLD){
        error=press(e);
        if(!error)snprintf(e->message,sizeof(e->message),"%s command sent",e->state?"ON":"OFF");
    }else return 1;
    if(error)snprintf(e->message,sizeof(e->message),"%s",error);
    return error!=NULL;
}
