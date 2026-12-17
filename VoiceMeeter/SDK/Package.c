#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include "PackagePaths.h"
#include "vendor/cJSON.h"
#include "EditFields.h"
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
static int invalid(const char *format,...){
    va_list args;
    fputs("plugin.json - ",stderr);
    va_start(args,format);vfprintf(stderr,format,args);va_end(args);
    fputc('\n',stderr);
    return 0;
}
static int token(const char *s){
    return s&&*s&&*s!='.'&&strlen(s)<=64&&!strstr(s,"..")&&
           strspn(s,"abcdefghijklmnopqrstuvwxyz0123456789._-")==strlen(s);
}
static int unique(const cJSON *list,const cJSON *item,const char *key,const char *id){
    const cJSON *previous;
    cJSON_ArrayForEach(previous,list){
        if(previous==item)break;
        const char *other=field(previous,key);
        if(other&&!strcmp(other,id))return 0;
    }
    return 1;
}
static int textFits(const cJSON *obj,const char *key,size_t max){
    const char *s=field(obj,key);
    return s&&*s&&strlen(s)<=max;
}
static int image(const cJSON *extras,const char *where,const char *key,const char *path){
    if(listed(extras,path))return 1;
    return invalid("%s %s must use an images/ path listed in packageFiles. Got %s.",
                   where,key,path?path:"a missing or non-string value");
}
static int validStateList(const cJSON *images,const cJSON *extras,const char *action){
    if(!images->child)return invalid("Action '%s' needs a nonempty stateImages array.",action);
    const cJSON *item;
    int index=0;
    cJSON_ArrayForEach(item,images){
        const cJSON *id=cJSON_GetObjectItemCaseSensitive(item,"id");
        if(!cJSON_IsObject(item)||!cJSON_IsNumber(id)||id->valuedouble!=id->valueint||id->valueint< -1)
            return invalid("Action '%s' needs an integer stateImages[%d].id from -1 to 2147483647.",action,index);
        for(const cJSON *prev=images->child;prev!=item;prev=prev->next)
            if(cJSON_GetObjectItemCaseSensitive(prev,"id")->valueint==id->valueint)
                return invalid("Action '%s' has duplicate stateImages id %d.",action,id->valueint);
        const char *name=field(item,"label");
        if(!name||strlen(name)>160||!name[strspn(name," ")])
            return invalid("Action '%s' needs a nonblank stateImages[%d].label of 1-160 UTF-8 bytes.",action,index);
        for(const unsigned char *c=(const unsigned char *)name;*c;c++)
            if(*c<32||*c==127)
                return invalid("Action '%s' has a control character in stateImages[%d].label.",action,index);
        if(!listed(extras,field(item,"image")))
            return invalid("Action '%s' needs an images/ path listed in packageFiles for stateImages[%d].image.",action,index);
        index++;
    }
    return 1;
}
static int validStates(const cJSON *a,const cJSON *extras,const char *id){
    const cJSON *images=cJSON_GetObjectItemCaseSensitive(a,"stateImages");
    if(!images)return 1;
    if(!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(a,"toggle")))
        return invalid("Action '%s' needs \"toggle\": true to use stateImages.",id);
    if(cJSON_IsArray(images))return validStateList(images,extras,id);
    if(!cJSON_IsObject(images))return invalid("Action '%s' needs a stateImages array or a legacy object.",id);
    if(!textFits(images,"label",80))
        return invalid("Action '%s' needs a stateImages.label of 1-80 UTF-8 bytes.",id);
    return image(extras,id,"stateImages.on",field(images,"on"))&&
           image(extras,id,"stateImages.off",field(images,"off"))&&
           (!cJSON_GetObjectItemCaseSensitive(images,"unavailable")||
            image(extras,id,"stateImages.unavailable",field(images,"unavailable")));
}
static int validFields(const cJSON *a,const char *id){
    const cJSON *fields=cJSON_GetObjectItemCaseSensitive(a,"fields");
    cJSON *f;
    if(!fields)return 1;
    if(!cJSON_IsArray(fields)||cJSON_GetArraySize(fields)>32)
        return invalid("Action '%s' needs a fields array with at most 32 entries.",id);
    cJSON_ArrayForEach(f,fields){
        const char *key=field(f,"key"),*type=field(f,"type");
        if(!token(key)||!unique(fields,f,"key",key))
            return invalid("Action '%s' has a missing, invalid or duplicate field key '%s'.",id,key?key:"");
        if(!spEditValid(f))return invalid("Action '%s' field '%s' has invalid editor options.",id,key);
        if(!textFits(f,"label",65535))
            return invalid("Action '%s' field '%s' needs a label.",id,key);
        if(cJSON_GetObjectItemCaseSensitive(f,"default")&&(!field(f,"default")||strlen(field(f,"default"))>4096))
            return invalid("Action '%s' field '%s' needs a string default of at most 4096 UTF-8 bytes.",id,key);
        if(type&&!strcmp(type,"select")){
            const cJSON *choices=cJSON_GetObjectItemCaseSensitive(f,"choices"),*choice;
            if(!cJSON_IsArray(choices)||!choices->child)
                return invalid("Action '%s' select '%s' needs at least one entry in choices.",id,key);
            cJSON_ArrayForEach(choice,choices)
                if(!cJSON_IsString(choice)||strlen(choice->valuestring)>4096)
                    return invalid("Action '%s' select '%s' needs string choices of at most 4096 UTF-8 bytes.",id,key);
        }
    }
    return 1;
}
static int validActions(const cJSON *m,const cJSON *extras){
    const cJSON *actions=cJSON_GetObjectItemCaseSensitive(m,"actions"),*a;
    if(!cJSON_IsArray(actions)||!actions->child||cJSON_GetArraySize(actions)>96)
        return invalid("Use an actions array with 1-96 entries.");
    int index=0;
    cJSON_ArrayForEach(a,actions){
        const char *id=field(a,"id");
        ++index;
        if(!token(id))return invalid("Action %d needs a valid lowercase id (1-64 bytes).",index);
        if(!unique(actions,a,"id",id))return invalid("Duplicate action id '%s'. Give each action a unique id.",id);
        if(!textFits(a,"name",160))return invalid("Action '%s' needs a name of 1-160 UTF-8 bytes.",id);
        const char *flags[]={"toggle","holdHotkey","momentary","liveStatus","singleAction",NULL};
        for(int i=0;flags[i];i++){
            const cJSON *value=cJSON_GetObjectItemCaseSensitive(a,flags[i]);
            if(value&&!cJSON_IsBool(value))return invalid("Action '%s' needs a boolean %s (true or false).",id,flags[i]);
        }
        const cJSON *help=cJSON_GetObjectItemCaseSensitive(a,"help");
        if(cJSON_GetObjectItemCaseSensitive(a,"image")&&!image(extras,id,"image",field(a,"image")))return 0;
        if(cJSON_GetObjectItemCaseSensitive(help,"image")&&!image(extras,id,"help.image",field(help,"image")))return 0;
        if(!validStates(a,extras,id)||!validFields(a,id))return 0;
    }
    return 1;
}
static int validImages(const cJSON *m,const cJSON *extras){
    const cJSON *group,*item;
    if(cJSON_GetObjectItemCaseSensitive(m,"categoryImage")&&!image(extras,"Plugin","categoryImage",field(m,"categoryImage")))return 0;
    const cJSON *groups=cJSON_GetObjectItemCaseSensitive(m,"imageCategories");
    if(groups&&(!cJSON_IsArray(groups)||cJSON_GetArraySize(groups)>64))
        return invalid("Use an imageCategories array with up to 64 groups.");
    int count=0;
    cJSON_ArrayForEach(group,groups){
        const cJSON *pictures=cJSON_GetObjectItemCaseSensitive(group,"images");
        if(!textFits(group,"name",256)||!cJSON_IsArray(pictures))
            return invalid("Each image category needs a name of 1-256 UTF-8 bytes and an images array.");
        cJSON_ArrayForEach(item,pictures){
            if(++count>128||!textFits(item,"name",512))
                return invalid("Use up to 128 images with names of 1-512 UTF-8 bytes.");
            if(!image(extras,field(item,"name"),"file",field(item,"file")))return 0;
        }
    }
    return 1;
}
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
    const cJSON *abi=cJSON_GetObjectItemCaseSensitive(m,"abi");
    if(!cJSON_IsObject(m))return invalid("The root must be a JSON object.");
    if(!cJSON_IsNumber(abi)||abi->valuedouble!=1)return invalid("Use \"abi\": 1.");
    if(!token(field(m,"id")))return invalid("Use a unique lowercase plugin id of 1-64 bytes, such as example.light.");
    if(!textFits(m,"name",120))return invalid("Add a plugin name of 1-120 UTF-8 bytes.");
    if((extras&&!cJSON_IsArray(extras))||cJSON_GetArraySize(extras)>62)
        return invalid("Use a packageFiles array with at most 62 extra files.");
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
            if(sameLeaf(previous->valuestring,name))return invalid("Duplicate packageFiles path '%s'.",name);
    }
    if(!validActions(m,extras)||!validImages(m,extras))return 0;
    if(images){
        char path[1024];int n=snprintf(path,sizeof path,"%s/images",dir);
        if(n<1||(size_t)n>=sizeof path||!regular("images",1)||makeDir(path))
            return invalid("Check the source images/ folder and the output directory.");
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

    for(size_t i=0;ok&&i<n;i++)if(json[i]=='\\'){
        ++i;
        if(i+5<=n&&!memcmp(json+i,"u0000",5))ok=0;
    }
    if(!ok){invalid("Use a UTF-8 JSON file of 1-65535 bytes without embedded NUL characters.");return 1;}
    json[n]=0;
    const char *end=NULL;
    cJSON *m=cJSON_ParseWithOpts(json,&end,1);
    if(!m){
        int line=1;
        for(const char *p=json;end&&p<end;p++)if(*p=='\n')line++;
        invalid("Invalid JSON near line %d.",line);
        return 1;
    }
    ok=package(m,argv[2]);
    cJSON_Delete(m);
    return ok?0:1;
}
