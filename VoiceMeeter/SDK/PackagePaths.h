#pragma once
// GoldKingZ · Stream Pad plugin SDK. See LICENSE.md in the SDK folder.
#include <string.h>
#include <ctype.h>
static int sameLeaf(const char *a,const char *b){
    while(*a&&*b&&tolower((unsigned char)*a)==tolower((unsigned char)*b)){a++;b++;}
    return !*a&&!*b;
}
static int pluginLeaf(const char *s){
    size_t n=strlen(s);
    if(!n||n>110||s[0]=='.'||s[0]==' '||s[n-1]=='.'||s[n-1]==' '||
       strspn(s,"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz ._-")!=n)return 0;
    char stem[12]={0};size_t len=strcspn(s,".");
    while(len&&s[len-1]==' ')--len;
    if(len<sizeof(stem)){
        for(size_t i=0;i<len;i++)stem[i]=(char)tolower((unsigned char)s[i]);
        if(!strcmp(stem,"con")||!strcmp(stem,"prn")||!strcmp(stem,"aux")||!strcmp(stem,"nul")||
           (len==4&&(!strncmp(stem,"com",3)||!strncmp(stem,"lpt",3))&&isdigit((unsigned char)stem[3])))return 0;
    }
    return 1;
}
static int pluginImageName(const char *name){
    const char *ext=strrchr(name,'.');
    return ext&&(sameLeaf(ext,".png")||sameLeaf(ext,".gif")||sameLeaf(ext,".webp")||
                 sameLeaf(ext,".jpg")||sameLeaf(ext,".jpeg"));
}
// Legacy files at the root remain valid. Only a single images/ component
// and an image filename are accepted below the package root.
static int pluginPackagePath(const char *s){
    if(!s||!*s)return 0;
    if(!strncmp(s,"images/",7))return pluginLeaf(s+7)&&pluginImageName(s+7);
    return pluginLeaf(s)&&!sameLeaf(s,"images");
}
