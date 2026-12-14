// GoldKingZ plugin SDK. See LICENSE.md. Only used during a build.
// Arguments are the staged plugin.json and a fresh output directory.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include "PackagePaths.h"
#include "vendor/cJSON.h"
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
static int regular(const char *s,int directory){
    DWORD a=GetFileAttributesA(s);
    return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_REPARSE_POINT)&&
           !!(a&FILE_ATTRIBUTE_DIRECTORY)==directory;
}
#define makeDir(path) _mkdir(path)
#else
#include <sys/stat.h>
static int regular(const char *s,int directory){
    struct stat st;
    return lstat(s,&st)==0&&(directory?S_ISDIR(st.st_mode):S_ISREG(st.st_mode));
}
#define makeDir(path) mkdir(path,0755)
#endif
#define MiB (1024u*1024u)
static const char *field(const cJSON *obj,const char *key){
    return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,key));
}
static int listed(const cJSON *extras,const char *name){
    const cJSON *file;
    if(!name||strncmp(name,"images/",7)||!pluginPackagePath(name))return 0;
    cJSON_ArrayForEach(file,extras)if(!strcmp(file->valuestring,name))return 1;
    return 0;
}
static int validImages(const cJSON *m,const cJSON *extras){
    const cJSON *action,*group,*item;
    if(cJSON_HasObjectItem(m,"categoryImage")&&!listed(extras,field(m,"categoryImage")))return 0;
    cJSON_ArrayForEach(action,cJSON_GetObjectItemCaseSensitive(m,"actions")){
        if(cJSON_HasObjectItem(action,"image")&&!listed(extras,field(action,"image")))return 0;
        const cJSON *help=cJSON_GetObjectItemCaseSensitive(action,"help");
        if(cJSON_IsObject(help)&&cJSON_HasObjectItem(help,"image")&&!listed(extras,field(help,"image")))return 0;
    }
    const cJSON *groups=cJSON_GetObjectItemCaseSensitive(m,"imageCategories");
    if(groups&&(!cJSON_IsArray(groups)||cJSON_GetArraySize(groups)>64))return 0;
    int count=0;
    cJSON_ArrayForEach(group,groups){
        const cJSON *pictures=cJSON_GetObjectItemCaseSensitive(group,"images");
        if(!field(group,"name")||!*field(group,"name")||!cJSON_IsArray(pictures))return 0;
        cJSON_ArrayForEach(item,pictures){
            if(++count>128||!field(item,"name")||!*field(item,"name")||!listed(extras,field(item,"file")))return 0;
        }
    }
    return 1;
}
// Match the Hub publisher's image signature checks before staging a file.
static int imageHeader(const char *name,const unsigned char *data,size_t n){
    const char *ext=strrchr(name,'.');
    if(!ext)return 0;
    if(sameLeaf(ext,".gif"))return n>=6&&(!memcmp(data,"GIF87a",6)||!memcmp(data,"GIF89a",6));
    if(sameLeaf(ext,".png"))return n>=8&&!memcmp(data,"\x89PNG\r\n\x1a\n",8);
    if(sameLeaf(ext,".webp"))return n>=12&&!memcmp(data,"RIFF",4)&&!memcmp(data+8,"WEBP",4);
    return (sameLeaf(ext,".jpg")||sameLeaf(ext,".jpeg"))&&n>=3&&!memcmp(data,"\xff\xd8\xff",3);
}
static int copyExtra(const char *name,const char *dir,size_t *remaining){
    char out[1024];unsigned char buffer[32768];
    int n=snprintf(out,sizeof out,"%s/%s",dir,name);
    if(n<1||(size_t)n>=sizeof out||!regular(name,0))return 0;
    FILE *in=fopen(name,"rb");
    if(!in)return 0;
    FILE *dest=fopen(out,"wb");
    int ok=dest!=NULL;
    size_t total=0,limit=pluginImageName(name)?12*MiB:32*MiB;
    while(ok){
        size_t got=fread(buffer,1,sizeof buffer,in);
        if(!got)break;
        if(!total&&pluginImageName(name)&&!imageHeader(name,buffer,got)){
            fprintf(stderr,"The image content does not match its extension: %s\n",name);
            ok=0;break;
        }
        if(got>limit-total||got>*remaining||fwrite(buffer,1,got,dest)!=got){ok=0;break;}
        *remaining-=got;total+=got;
    }
    if(!total||ferror(in))ok=0;
    if(dest&&fclose(dest))ok=0;
    fclose(in);
    return ok;
}
static int package(const cJSON *m,const char *dir){
    const cJSON *extras=cJSON_GetObjectItemCaseSensitive(m,"packageFiles"),*f,*previous;
    if(!cJSON_IsObject(m)||(extras&&!cJSON_IsArray(extras))||cJSON_GetArraySize(extras)>62)return 0;
    int images=0;
    cJSON_ArrayForEach(f,extras){
        const char *name=cJSON_GetStringValue(f);
        if(!pluginPackagePath(name)||sameLeaf(name,"plugin.json")||sameLeaf(name,"StreamPadPlugin.dll")){
            fprintf(stderr,"Invalid package path: %s\n",name?name:"(expected a string)");return 0;
        }
        if(!strncmp(name,"images/",7))images=1;
        else if(pluginImageName(name)){
            fprintf(stderr,"Put %s under images/ and use images/%s in plugin.json.\n",name,name);
            return 0;
        }
        for(previous=extras->child;previous!=f;previous=previous->next)
            if(sameLeaf(previous->valuestring,name))return 0;
    }
    if(!validImages(m,extras)){
        fprintf(stderr,"Check categoryImage, action images, help images and imageCategories against packageFiles.\n");return 0;
    }
    if(images){
        char path[1024];int n=snprintf(path,sizeof path,"%s/images",dir);
        if(n<1||(size_t)n>=sizeof path||!regular("images",1)||makeDir(path))return 0;
    }
    size_t remaining=64*MiB;
    cJSON_ArrayForEach(f,extras){
        if(!copyExtra(f->valuestring,dir,&remaining)){
            fprintf(stderr,"Missing, invalid or oversized package file: %s\n",f->valuestring);return 0;
        }
    }
    return 1;
}
int main(int argc,char **argv){
    if(argc!=3||!regular(argv[1],0)||!regular(argv[2],1))return 1;
    FILE *in=fopen(argv[1],"rb");
    if(!in)return 1;
    char json[65536];size_t n=fread(json,1,sizeof json,in);
    int ok=n>0&&n<sizeof json&&!ferror(in)&&!memchr(json,0,n);fclose(in);
    if(!ok)return 1;
    json[n]=0;
    cJSON *m=cJSON_ParseWithOpts(json,NULL,1);
    ok=package(m,argv[2]);
    cJSON_Delete(m);
    if(!ok)fprintf(stderr,"Check plugin.json and the files listed in packageFiles.\n");
    return ok?0:1;
}
