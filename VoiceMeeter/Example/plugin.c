#include "../SDK/StreamPadKit.h"

static void shortcut(SpPad *pad){
    unsigned event=sp_event(pad);
    if(event==SP_LOAD||event==SP_IDLE||event==SP_UNLOAD)return;
    if(!sp_is_action(pad,"control")){
        sp_error(pad,"Unknown shortcut.");
        return;
    }
    const char *tap=sp_field(pad,"tap");
    int stop=!strcmp(tap,"Stop audio");
    if(!stop&&strcmp(tap,"Toggle virtual pad")){
        sp_error(pad,"Choose a shortcut first.");
        return;
    }
    if(event==SP_VALIDATE)return;
    if(sp_held(pad))stop=!stop;
    const char *command=stop?"{\"op\":\"stop\"}":"{\"op\":\"toggleVirtual\"}";
    if(!sp_post(pad,command))sp_error(pad,"The host could not queue the command.");
}

SP_PLUGIN_ALL(shortcut)
