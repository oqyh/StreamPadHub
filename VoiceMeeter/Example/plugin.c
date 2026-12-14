#include "../SDK/StreamPad.h"
#include <stdio.h>
#include <string.h>

/* No threads, timers, allocations or third-party dependencies. */
SP_EXPORT int StreamPadPlugin(StreamPadEvent *e){
    if(!e||e->abi!=1||e->size<sizeof(*e))return 1;
    if(e->event==SP_LOAD||e->event==SP_IDLE||e->event==SP_UNLOAD)return 0;
    if(!e->action||strcmp(e->action,"control")||!e->value)return 1;
    const char *tap=e->value(e->context,"tap");
    int stop=!strcmp(tap,"Stop audio");
    if(!stop&&strcmp(tap,"Toggle virtual pad")){
        snprintf(e->message,sizeof(e->message),"Choose a shortcut first.");
        return 1;
    }
    if(e->event==SP_VALIDATE)return 0;
    if(e->event!=SP_HOLD&&e->event!=SP_PRESS)return 1;
    if(e->event==SP_HOLD)stop=!stop;
    if(!e->post||!e->post(stop?"{\"op\":\"stop\"}":"{\"op\":\"toggleVirtual\"}")){
        snprintf(e->message,sizeof(e->message),"The host could not queue the command.");
        return 1;
    }
    return 0;
}
