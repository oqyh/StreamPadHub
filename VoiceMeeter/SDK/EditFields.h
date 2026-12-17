#pragma once
#include <string.h>
typedef struct {const char *id,*values,*labels;} SpEditPreset;
#define SP_CHOICES(key,values,labels) {key,values,labels},
static const SpEditPreset spEditPresets[]={
#include "Choices.js"
    {NULL,NULL,NULL}
};
#undef SP_CHOICES

static inline const char *spEditString(const cJSON *f,const char *key){
    const char *s=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(f,key));
    return s?s:"";
}
static inline int spEditChoices(cJSON *f,const char *key,const char *list){
    cJSON *prior=cJSON_GetObjectItemCaseSensitive(f,key);
    if(prior&&!cJSON_IsArray(prior))return 0;
    cJSON *a=prior?prior:cJSON_AddArrayToObject(f,key);
    if(!a)return 0;
    char text[128];int i=0;
    while(*list){
        size_t n=strcspn(list,"|");
        if(n>=sizeof(text))return 0;
        memcpy(text,list,n);text[n]=0;
        if(prior){
            const char *s=cJSON_GetStringValue(cJSON_GetArrayItem(a,i));
            if(!s||strcmp(s,text))return 0;
        }else{
            cJSON *v=cJSON_CreateString(text);
            if(!v||!cJSON_AddItemToArray(a,v)){cJSON_Delete(v);return 0;}
        }
        list+=n;if(*list)list++;i++;
    }
    return cJSON_GetArraySize(a)==i;
}
static inline int spEditValid(cJSON *f){
    const char *type=spEditString(f,"type"),*preset=spEditString(f,"preset");
    int text=!*type||!strcmp(type,"text"),select=!strcmp(type,"select");
    int multi=!strcmp(type,"multiline"),number=!strcmp(type,"number");
    const char *flags[]={"readOnly","copyable","masked","recordKeys","color"};
    for(size_t i=0;i<sizeof(flags)/sizeof(flags[0]);i++){
        const cJSON *v=cJSON_GetObjectItemCaseSensitive(f,flags[i]);
        if(v&&!cJSON_IsBool(v))return 0;
    }
    int locked=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f,"readOnly"));
    int keys=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f,"recordKeys"));
    int mask=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f,"masked"));
    int color=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f,"color"));
    int picker=cJSON_GetObjectItemCaseSensitive(f,"picker")!=NULL;
    if((locked||cJSON_GetObjectItemCaseSensitive(f,"enableIf"))&&!strcmp(type,"indicator"))return 0;
    if(cJSON_GetObjectItemCaseSensitive(f,"menu")){
        const char *menu=spEditString(f,"menu");
        if(!text||keys||mask||color||picker)return 0;
        if(strcmp(menu,"audioOutput")&&strcmp(menu,"effect")&&strcmp(menu,"speed")&&strcmp(menu,"font"))return 0;
    }
    if((keys||mask||color||picker)&&(!text||keys+mask+color+picker>1))return 0;
    if(keys&&locked)return 0;
    if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f,"copyable"))&&((!text&&!multi&&!number)||mask))return 0;
    if(cJSON_GetObjectItemCaseSensitive(f,"editLabel")){
        const char *label=spEditString(f,"editLabel");
        if(!locked||!*label||strlen(label)>120)return 0;
    }
    if(picker){
        const char *kind=spEditString(f,"picker");
        if(strcmp(kind,"file")&&strcmp(kind,"audio")&&strcmp(kind,"folder")&&strcmp(kind,"application"))return 0;
    }
    if(color){
        const char *s=spEditString(f,"default");
        if(*s!='#'||strlen(s)!=7||strspn(s+1,"0123456789abcdefABCDEF")!=6)return 0;
    }
    if(cJSON_GetObjectItemCaseSensitive(f,"preset")){
        if(!select)return 0;
        const SpEditPreset *p=spEditPresets;
        while(p->id&&strcmp(p->id,preset))p++;
        if(!p->id||!spEditChoices(f,"choices",p->values)||!spEditChoices(f,"choiceLabels",p->labels))return 0;
    }
    const cJSON *labels=cJSON_GetObjectItemCaseSensitive(f,"choiceLabels"),*label;
    if(labels){
        const cJSON *choices=cJSON_GetObjectItemCaseSensitive(f,"choices");
        if(!select||!cJSON_IsArray(labels)||!cJSON_IsArray(choices)||cJSON_GetArraySize(labels)!=cJSON_GetArraySize(choices))return 0;
        cJSON_ArrayForEach(label,labels)if(!cJSON_IsString(label)||!*label->valuestring||strlen(label->valuestring)>512)return 0;
    }
    return 1;
}
