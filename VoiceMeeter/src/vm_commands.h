#pragma once
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The same grammar validates a saved field and reads back its numeric mixer
   parameters. A blank field is editable but cannot be triggered. */
#define VM_FIELD_LIMIT 1024
#define VM_ON_EXAMPLE "Strip[3].A2 = 1;Strip[4].A2 = 1"
#define VM_OFF_EXAMPLE "Strip[3].A2 = 0;Strip[4].A2 = 0"
typedef int (*VmReadValue)(const char *name,float *actual);
static inline const char *vmSpace(const char *s){
    while(*s==' '||*s=='\t'||*s=='\r'||*s=='\n')++s;
    return s;
}
static inline int vmIndex(const char **cursor){
    const char *s=*cursor;
    if(*s++!='['||!isdigit((unsigned char)*s))return 0;
    while(isdigit((unsigned char)*s))++s;
    if(*s++!=']')return 0;
    *cursor=s;return 1;
}
static inline int vmPrefix(const char *s,const char *lower){
    for(;*lower;++s,++lower)if(tolower((unsigned char)*s)!=*lower)return 0;
    return 1;
}
/* 1 = all match, 0 = mixed/off, -1 = invalid or unreadable. */
static inline int vmEvaluate(const char *script,VmReadValue readValue){
    if(!script||strlen(script)>VM_FIELD_LIMIT)return -1;
    const char *s=vmSpace(script);int matches=1;
    for(;;){
        const char *start=s;
        if(vmPrefix(s,"strip"))s+=5;
        else if(vmPrefix(s,"bus"))s+=3;
        else return -1;
        if(!vmIndex(&s)||*s!='.')return -1;
        do{
            ++s;if(!isalpha((unsigned char)*s))return -1;
            while(isalnum((unsigned char)*s)||*s=='_')++s;
            while(*s=='[')if(!vmIndex(&s))return -1;
        }while(*s=='.');
        size_t length=(size_t)(s-start);
        char name[160];if(length>=sizeof(name))return -1;
        memcpy(name,start,length);name[length]=0;
        s=vmSpace(s);if(*s++!='=')return -1;
        s=vmSpace(s);const char *number=s;int digits=0;
        if(*s=='+'||*s=='-')++s;
        while(isdigit((unsigned char)*s)){++digits;++s;}
        if(*s=='.'){++s;while(isdigit((unsigned char)*s)){++digits;++s;}}
        if(!digits)return -1;
        char *end=NULL;errno=0;float target=strtof(number,&end);
        if(end!=s||errno==ERANGE||!isfinite(target))return -1;
        if(readValue){
            float actual;if(!readValue(name,&actual)||!isfinite(actual))return -1;
            if(fabsf(actual-target)>0.0001f)matches=0;
        }
        s=vmSpace(s);if(!*s)return matches;
        if(*s++!=';')return -1;
        s=vmSpace(s);if(!*s)return matches;
    }
}
