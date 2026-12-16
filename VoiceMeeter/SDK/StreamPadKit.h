#pragma once

#include "StreamPad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include <errno.h>
#include <math.h>

#define SP_KIT_VERSION 10200
#define SP_KIT_VERSION_TEXT "1.2.0"
enum { SP_UNAVAILABLE=-1, SP_OFF=0, SP_ON=1 };

typedef struct SpPad { StreamPadEvent *event; int error; } SpPad;
typedef struct SpVar {
    struct SpVar *next;
    int slot;
    char action[65],key[65],value[257];
} SpVar;

static SpVar *sp_vars_[128];
static inline const char *sp_field(SpPad *p,const char *key){
    if(!key||!*key)return "";
    const char *v=p->event->value?p->event->value(p->event->context,key):NULL;
    return v?v:"";
}
static inline const char *sp_action(SpPad *p){return p->event->action?p->event->action:"";}
static inline const char *sp_control(SpPad *p){return sp_field(p,"@control");}
static inline int sp_slot(SpPad *p){return p->event->slot;}
static inline int sp_open(SpPad *p){return *sp_field(p,"@open")!=0;}
static inline int sp_reading(SpPad *p){return p->event->event==SP_STATE;}
static inline int sp_pressed(SpPad *p,const char *id){
    return p->event->event==SP_PRESS&&(!id||!strcmp(sp_control(p),id));
}
static inline int sp_held(SpPad *p){return p->event->event==SP_HOLD;}
static inline int sp_input(SpPad *p){return atoi(sp_field(p,"@level"));}

static inline int sp_post(SpPad *p,const char *json){
    unsigned kind=p->event->event;
    return (kind==SP_PRESS||kind==SP_HOLD)&&json&&*json&&p->event->post&&p->event->post(json);
}
static inline void sp_message(SpPad *p,const char *text){
    snprintf(p->event->message,sizeof(p->event->message),"%s",text?text:"");
}
static inline void sp_error(SpPad *p,const char *text){p->error=1;sp_message(p,text);}
static inline unsigned sp_event(SpPad *p){return p->event->event;}
static inline unsigned sp_revision(SpPad *p){return p->event->revision;}
static inline int sp_remote(SpPad *p){return p->event->remote!=0;}
static inline const char *sp_panel(SpPad *p){return sp_field(p,"@panel");}
static inline int sp_is_action(SpPad *p,const char *id){
    return id&&*id&&!strcmp(sp_action(p),id);
}

static inline int sp_triggered(SpPad *p,const char *id){
    if(sp_event(p)!=SP_PRESS||!id||!*id)return 0;
    const char *control=sp_control(p);
    return *control?!strcmp(control,id):sp_is_action(p,id);
}

static inline int sp_set_state(SpPad *p,int state){
    if(!sp_reading(p)||state<SP_UNAVAILABLE)return 0;
    p->event->state=state;return 1;
}

static inline int sp_set_toggle_state(SpPad *p,int state){
    if(!sp_reading(p)||state<SP_UNAVAILABLE||state>SP_ON)return 0;
    p->event->state=state;return 1;
}

static inline int sp_set_result_state(SpPad *p,int state){
    if((sp_event(p)!=SP_PRESS&&sp_event(p)!=SP_HOLD)||state<SP_UNAVAILABLE)return 0;
    p->event->state=state;return 1;
}

static inline int sp_gain_input(SpPad *p,int fallback){
    return sp_event(p)==SP_DB_WRITE?p->event->state:fallback;
}
static inline int sp_set_gain(SpPad *p,int level){
    if((sp_event(p)!=SP_DB_READ&&sp_event(p)!=SP_DB_WRITE)||level< -6000||level>1200)return 0;
    p->event->state=level;return 1;
}

static inline SpVar **sp_bucket_(SpPad *p,int shared){
    return &sp_vars_[shared?127:(unsigned)sp_slot(p)%127];
}
static inline SpVar *sp_find_(SpPad *p,const char *key,int shared,int create){
    const int slot=shared?-1:sp_slot(p);
    const char *action=shared?"":sp_action(p);
    if(!key||!*key||strlen(key)>64||(!shared&&slot<0)||strlen(action)>64)return NULL;
    SpVar **head=sp_bucket_(p,shared);
    int count=0;
    for(SpVar *v=*head;v;v=v->next){
        if(v->slot!=slot||strcmp(v->action,action))continue;
        if(!strcmp(v->key,key))return v;
        count++;
    }
    if(!create||count>=32)return NULL;
    SpVar *v=(SpVar*)calloc(1,sizeof(*v));
    if(!v)return NULL;
    v->slot=slot;strcpy(v->action,action);strcpy(v->key,key);
    v->next=*head;*head=v;return v;
}
static inline void sp_clear_(void){
    for(size_t i=0;i<sizeof(sp_vars_)/sizeof(sp_vars_[0]);i++)while(sp_vars_[i]){
        SpVar *v=sp_vars_[i];sp_vars_[i]=v->next;free(v);
    }
}
static inline int sp_writable_(SpPad *p){
    unsigned event=sp_event(p);
    return event==SP_PRESS||event==SP_HOLD||event==SP_DB_WRITE||event==SP_LOAD;
}
static inline int sp_put_(SpPad *p,const char *key,const char *value,int shared){
    if(!sp_writable_(p)||!value||strlen(value)>256)return 0;
    SpVar *v=sp_find_(p,key,shared,1);
    if(!v)return 0;
    memmove(v->value,value,strlen(value)+1);return 1;
}
static inline int sp_remove_(SpPad *p,const char *key,int shared){
    if(!sp_writable_(p))return 0;
    SpVar *value=sp_find_(p,key,shared,0);
    if(!value)return 0;
    SpVar **link=sp_bucket_(p,shared);
    while(*link!=value)link=&(*link)->next;
    *link=value->next;free(value);return 1;
}

static inline const char *sp_get_text(SpPad *p,const char *key,const char *fallback){
    SpVar *v=sp_find_(p,key,0,0);
    if(v)return v->value;
    const char *s=sp_field(p,key);
    return *s?s:fallback;
}
static inline const char *sp_shared_get_text(SpPad *p,const char *key,const char *fallback){
    SpVar *v=sp_find_(p,key,1,0);
    return v?v->value:fallback;
}
static inline int sp_int_(const char *s,int fallback){
    char *end=NULL;errno=0;long n=strtol(s,&end,10);
    return !*s||*end||errno||n<INT_MIN||n>INT_MAX?fallback:(int)n;
}
static inline double sp_number_(const char *s,double fallback){
    char *end=NULL;errno=0;double n=strtod(s,&end);
    return !*s||*end||errno||!isfinite(n)?fallback:n;
}
static inline int sp_bool_(const char *s,int fallback){
    if(!strcmp(s,"true")||!strcmp(s,"1"))return 1;
    if(!strcmp(s,"false")||!strcmp(s,"0"))return 0;
    return fallback;
}
static inline int sp_put_int_(SpPad *p,const char *key,int n,int shared){
    char s[32];snprintf(s,sizeof(s),"%d",n);return sp_put_(p,key,s,shared);
}
static inline int sp_put_number_(SpPad *p,const char *key,double n,int shared){
    if(!isfinite(n))return 0;
    char s[48];snprintf(s,sizeof(s),"%.17g",n);return sp_put_(p,key,s,shared);
}

static inline int sp_get_int(SpPad *p,const char *key,int fallback){
    return sp_int_(sp_get_text(p,key,""),fallback);
}
static inline double sp_get_number(SpPad *p,const char *key,double fallback){
    return sp_number_(sp_get_text(p,key,""),fallback);
}
static inline int sp_get_bool(SpPad *p,const char *key,int fallback){
    return sp_bool_(sp_get_text(p,key,""),fallback);
}
static inline int sp_set_text(SpPad *p,const char *key,const char *s){return sp_put_(p,key,s,0);}
static inline int sp_set_bool(SpPad *p,const char *key,int yes){return sp_put_(p,key,yes?"true":"false",0);}
static inline int sp_set_int(SpPad *p,const char *key,int n){return sp_put_int_(p,key,n,0);}
static inline int sp_set_number(SpPad *p,const char *key,double n){return sp_put_number_(p,key,n,0);}
static inline int sp_unset(SpPad *p,const char *key){return sp_remove_(p,key,0);}

static inline int sp_shared_get_int(SpPad *p,const char *key,int fallback){
    return sp_int_(sp_shared_get_text(p,key,""),fallback);
}
static inline double sp_shared_get_number(SpPad *p,const char *key,double fallback){
    return sp_number_(sp_shared_get_text(p,key,""),fallback);
}
static inline int sp_shared_get_bool(SpPad *p,const char *key,int fallback){
    return sp_bool_(sp_shared_get_text(p,key,""),fallback);
}
static inline int sp_shared_set_text(SpPad *p,const char *key,const char *s){return sp_put_(p,key,s,1);}
static inline int sp_shared_set_bool(SpPad *p,const char *key,int yes){return sp_put_(p,key,yes?"true":"false",1);}
static inline int sp_shared_set_int(SpPad *p,const char *key,int n){return sp_put_int_(p,key,n,1);}
static inline int sp_shared_set_number(SpPad *p,const char *key,double n){return sp_put_number_(p,key,n,1);}
static inline int sp_shared_unset(SpPad *p,const char *key){return sp_remove_(p,key,1);}

static inline int sp_present_(SpPad *p,const char *id,const char *property,const char *value){
    if(!sp_reading(p)||p->event->size<sizeof(StreamPadUIEvent)||strcmp(sp_field(p,"@uiVersion"),"1"))return 0;
    StreamPadUIEvent *e=(StreamPadUIEvent*)p->event;
    return e->present&&e->present(e->view,id,property,value);
}
static inline int sp_set_status(SpPad *p,const char *text){return sp_present_(p,"","summary",text);}

static inline int sp_set_title(SpPad *p,const char *text){
    if(!text||!*text||strlen(text)>120)return 0;
    for(const unsigned char *c=(const unsigned char*)text;*c;c++)
        if(*c<32||*c==127)return 0;
    return sp_present_(p,"","title",text);
}
static inline int sp_set_progress(SpPad *p,int percent){
    if(percent<0||percent>100)return 0;
    char s[4];snprintf(s,sizeof(s),"%d",percent);
    return sp_present_(p,"","progress",s);
}
static inline int sp_set_accent(SpPad *p,const char *color){
    return color&&color[0]=='#'&&strlen(color)==7&&strspn(color+1,"0123456789ABCDEFabcdef")==6&&
           sp_present_(p,"","accent",color);
}
static inline int sp_statusf(SpPad *p,const char *format,...){
    char s[121];va_list args;va_start(args,format);
    int n=vsnprintf(s,sizeof(s),format,args);va_end(args);
    return n>=0&&n<(int)sizeof(s)&&sp_set_status(p,s);
}
static inline int sp_set_indicator(SpPad *p,const char *id,int on){return sp_present_(p,id,"indicator",on?"1":"0");}
static inline int sp_set_enabled(SpPad *p,const char *id,int on){return sp_present_(p,id,"disabled",on?"0":"1");}
static inline int sp_set_active(SpPad *p,const char *id,int on){return sp_present_(p,id,"active",on?"1":"0");}
static inline int sp_set_label(SpPad *p,const char *id,const char *label){return sp_present_(p,id,"label",label);}
static inline int sp_set_value(SpPad *p,const char *id,int n){
    char s[32];snprintf(s,sizeof(s),"%d",n);return sp_present_(p,id,"value",s);
}
static inline int sp_dispatch_(StreamPadEvent *e,void (*handler)(SpPad*)){
    if(!e||e->abi!=1||e->size<sizeof(*e))return 1;
    if(e->event==SP_IDLE||e->event==SP_UNLOAD){sp_clear_();return 0;}
    if(e->event==SP_LOAD||e->event==SP_VALIDATE)return 0;
    if(e->event!=SP_STATE&&e->event!=SP_PRESS&&e->event!=SP_HOLD)return 1;
    SpPad p={e,0};handler(&p);return p.error;
}
#define SP_PLUGIN(handler) SP_EXPORT int StreamPadPlugin(StreamPadEvent *event){return sp_dispatch_(event,handler);}

static inline int sp_dispatch_all_(StreamPadEvent *e,void (*handler)(SpPad*)){
    if(!e||e->abi!=1||e->size<sizeof(*e)||e->event<SP_LOAD||e->event>SP_DB_WRITE)return 1;
    const unsigned kind=e->event;
    SpPad p={e,0};handler(&p);
    if(kind==SP_IDLE||kind==SP_UNLOAD||(kind==SP_LOAD&&p.error))sp_clear_();
    return p.error;
}
#define SP_PLUGIN_ALL(handler) SP_EXPORT int StreamPadPlugin(StreamPadEvent *event){return sp_dispatch_all_(event,handler);}
