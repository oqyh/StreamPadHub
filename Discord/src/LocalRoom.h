#pragma once
#include "MenuReader.h"
typedef struct {MenuIdentity id;int key;unsigned epoch;unsigned long long expires;} LocalSession;
static LocalSession localSession;
static int sameMenuId(const MenuId *a,const MenuId *b){
    return a->length==b->length&&a->length<=countof(a->values)&&
           !memcmp(a->values,b->values,a->length*sizeof(a->values[0]));
}
static int sameMenu(const MenuIdentity *a,const MenuIdentity *b){
    return a->window==b->window&&a->process==b->process&&a->menu.length&&a->slider.length&&
        sameMenuId(&a->menu,&b->menu)&&sameMenuId(&a->slider,&b->slider)&&sameMenuId(&a->mute,&b->mute);
}
static int localCurrent(const Job *j,const DesktopMenu *menu){
    return localSession.key&&j->epoch==localSession.epoch&&GetTickCount64()<localSession.expires&&
           sameMenu(&localSession.id,&menu->id);
}
static void localSnapshot(Job *j,DesktopMenu *menu){
    if(!active(j))return;
    if(!menu)localSession=(LocalSession){0};
    else if(!localCurrent(j,menu))localSession=(LocalSession){.id=menu->id,.key=newNumber(),.epoch=j->epoch};
    localSession.expires=GetTickCount64()+4200;
    cJSON *data=cJSON_CreateObject(),*members=cJSON_AddArrayToObject(data,"members");
    putB(data,"desktop",1);putS(data,"name","Discord on this PC");putB(data,"moderate",0);
    if(menu){
        cJSON *m=cJSON_CreateObject();cJSON_AddItemToArray(members,m);
        putS(m,"name","Selected in Discord");putN(m,"key",localSession.key);
        if(menu->percent>=0)putN(m,"volume",menu->percent);
        if(menu->muted>=0)putB(m,"muted",menu->muted);
    }
    char *text=cJSON_PrintUnformatted(data);drop(data);
    AcquireSRWLockExclusive(&rosterLock);
    if(text&&strlen(text)<sizeof(snapshot)){strcpy(snapshot,text);validUntil=localSession.expires;}
    else{*snapshot=0;validUntil=0;}
    ReleaseSRWLockExclusive(&rosterLock);cJSON_free(text);
}
static void localRoom(Job *j){
    if(*roster.channel)clearMembers();
    DesktopMenu m;
    if(IS("memberDisconnect")){note(j,"Moderation needs a connected account.");return;}
    if(!IS("desk-room")&&!IS("memberMute")&&!IS("memberVolume")){note(j,"Unknown control.");return;}
    if(!readLocalMenu(&m)){
        localSnapshot(j,NULL);
        note(j,IS("desk-room")?"Use one visible English Discord window.":"Open the member menu again in Discord.");return;
    }
    if(IS("desk-room")){
        localSnapshot(j,&m);freeMenu(&m);note(j,"Keep the member menu open in Discord.");return;
    }
    int packed=atoi(j->value),key=packed/256,value=packed&255,mute=IS("memberMute");
    if(!active(j)||!localCurrent(j,&m)||key!=localSession.key){
        freeMenu(&m);localSnapshot(j,NULL);note(j,"The Discord menu changed. Select again.");return;
    }
    if((mute&&(value>1||m.muted<0))||(!mute&&(value>200||m.percent<0))){
        freeMenu(&m);note(j,"Use this control in Discord.");return;
    }
    int applied=applyLocalMenu(&m,mute,value);freeMenu(&m);
    if(applied)Sleep(110);
    if(!active(j))return;
    if(!readLocalMenu(&m)){
        localSnapshot(j,NULL);note(j,"Menu closed. Check the result in Discord.");return;
    }
    int confirmed=applied&&localCurrent(j,&m)&&(mute?m.muted:m.percent)==value;
    localSnapshot(j,&m);freeMenu(&m);
    note(j,confirmed?(mute?(value?"Muted for you":"Unmuted for you"):"Volume updated"):"Check the result in Discord.");
}
