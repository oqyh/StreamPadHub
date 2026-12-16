#pragma once
enum CallKind { CALL_NONE, CALL_LEAVE, SHARE_OPEN, SHARE_STOP, VIDEO_ON, VIDEO_OFF, VIDEO_SWITCH, SELF_MIC, SELF_DEAF };
static const struct {const WCHAR *name;int kind;} callNames[]={
    {L"Disconnect",CALL_LEAVE},{L"Leave Call",CALL_LEAVE},{L"End Call",CALL_LEAVE},
    {L"Disconnect from Voice",CALL_LEAVE},{L"Disconnect from Voice Channel",CALL_LEAVE},
    {L"Share Your Screen",SHARE_OPEN},{L"Share Screen",SHARE_OPEN},{L"Screen Share",SHARE_OPEN},
    {L"Share Screen (Ctrl+Shift+E)",SHARE_OPEN},
    {L"Share your screen (Ctrl + Shift + E)",SHARE_OPEN},{L"Start Sharing Your Screen",SHARE_OPEN},
    {L"Share your screen (Ctrl+Shift+S)",SHARE_OPEN},{L"Start Screen Share",SHARE_OPEN},{L"Share your screen (Ctrl+Shift+E)",SHARE_OPEN},
    {L"Stop Sharing (Ctrl+Shift+E)",SHARE_STOP},{L"Stop Streaming (Ctrl+Shift+E)",SHARE_STOP},
    {L"Stop Screen Sharing",SHARE_STOP},{L"Stop Streaming",SHARE_STOP},{L"Stop Sharing",SHARE_STOP},{L"Stop Screen Share",SHARE_STOP},
    {L"Stop Sharing Your Screen",SHARE_STOP},{L"Stop Sharing Screen",SHARE_STOP},
    {L"Stop Screen Sharing (Ctrl+Shift+E)",SHARE_STOP},{L"Stop Sharing Your Screen (Ctrl+Shift+E)",SHARE_STOP},
    {L"Turn On Camera",VIDEO_ON},{L"Turn Off Camera",VIDEO_OFF},
    {L"Turn On Video",VIDEO_ON},{L"Turn Off Video",VIDEO_OFF},
    {L"Start Video",VIDEO_ON},{L"Stop Video",VIDEO_OFF},{L"Toggle Camera",VIDEO_SWITCH},
    {L"Camera",VIDEO_SWITCH},{L"Video",VIDEO_SWITCH},
    {L"Mute",SELF_MIC},{L"Unmute",SELF_MIC},{L"Mute (Ctrl+Shift+M)",SELF_MIC},{L"Unmute (Ctrl+Shift+M)",SELF_MIC},
    {L"Deafen",SELF_DEAF},{L"Undeafen",SELF_DEAF},{L"Deafen (Ctrl+Shift+D)",SELF_DEAF},{L"Undeafen (Ctrl+Shift+D)",SELF_DEAF}
};
typedef struct {int kind;RECT rect;IUIAutomationElement *el;int disabled;} CallButton;
static int callKind(const WCHAR *name){
    if(name)for(size_t i=0;i<countof(callNames);i++)
        if(!_wcsicmp(callNames[i].name,name))return callNames[i].kind;
    return CALL_NONE;
}
static int callMatches(int wanted,int kind){
    if(wanted==CALL_LEAVE)return kind==CALL_LEAVE;
    if(wanted==SHARE_OPEN)return kind==SHARE_OPEN||kind==SHARE_STOP;
    return wanted==VIDEO_SWITCH&&(kind==VIDEO_ON||kind==VIDEO_OFF||kind==VIDEO_SWITCH);
}
static int neighbors(const CallButton *a,const CallButton *b){
    long h=a->rect.bottom-a->rect.top;
    long other=b->rect.bottom-b->rect.top;
    if(h<other)h=other;
    return h>0&&h<=240&&labs(a->rect.left-b->rect.left)<=h*17&&labs(a->rect.top-b->rect.top)<=h*7;
}
static int selectCallButton(CallButton *items,int n,int wanted){
    int best=-1,score=0;
    for(int i=0;i<n;i++){
        if(!callMatches(wanted,items[i].kind))continue;
        int mic=0,deaf=0,leave=0,media=0;
        for(int k=0;k<n;k++)if(neighbors(items+i,items+k)){
            int t=items[k].kind;
            if(t==SELF_MIC)mic=1;
            if(t==SELF_DEAF)deaf=1;
            if(t==CALL_LEAVE)leave=1;
            if(callMatches(SHARE_OPEN,t)||callMatches(VIDEO_SWITCH,t))media=1;
        }
        int pairedMedia=0;
        if(wanted==SHARE_OPEN)for(int k=0;k<n;k++)
            if(callMatches(VIDEO_SWITCH,items[k].kind)&&neighbors(items+i,items+k))pairedMedia=1;
        if(!leave||(!media&&!(mic&&deaf))||(!mic&&!deaf&&!pairedMedia))continue;
        int rank=1+mic+deaf+(items[i].kind==SHARE_STOP?3:0);
        if(rank==score)best=-2;
        else if(rank>score){score=rank;best=i;}
    }
    return best;
}
static int shareControl(const CallButton *items,int index,int pressed){
    if(index<0||items[index].disabled)return -1;
    if(items[index].kind==SHARE_STOP)return 1;
    return items[index].kind==SHARE_OPEN?(pressed==1):-1;
}
static int shown(IUIAutomationElement *el,int *disabled){
    BOOL off=TRUE,enabled=FALSE;RECT rect;
    if(FAILED(IUIAutomationElement_get_CurrentIsEnabled(el,&enabled)))return 0;
    *disabled=!enabled;
    return SUCCEEDED(IUIAutomationElement_get_CurrentIsOffscreen(el,&off))&&!off&&
        SUCCEEDED(IUIAutomationElement_get_CurrentBoundingRectangle(el,&rect))&&
        rect.right>rect.left&&rect.bottom>rect.top;
}
static int currentCallKindRead(IUIAutomationElement *el,RECT *r,int *disabled){
    CONTROLTYPEID type=0;
    if(FAILED(IUIAutomationElement_get_CurrentControlType(el,&type))||
       (type!=UIA_ButtonControlTypeId&&type!=UIA_SplitButtonControlTypeId&&type!=UIA_CheckBoxControlTypeId)||
       !shown(el,disabled)||FAILED(IUIAutomationElement_get_CurrentBoundingRectangle(el,r)))return CALL_NONE;
    BSTR name=NULL;
    if(FAILED(IUIAutomationElement_get_CurrentName(el,&name)))return CALL_NONE;
    int kind=callKind(name);SysFreeString(name);
    return kind;
}
static int currentCallKind(IUIAutomationElement *el,RECT *r){
    int disabled=0,kind=currentCallKindRead(el,r,&disabled);
    return disabled?CALL_NONE:kind;
}
static IUIAutomationCondition *callCondition(void){
    IUIAutomationCondition *terms[countof(callNames)]={0},*result=NULL;
    int n=0;
    for(size_t i=0;i<countof(callNames);i++){
        VARIANT v;VariantInit(&v);V_VT(&v)=VT_BSTR;V_BSTR(&v)=SysAllocString(callNames[i].name);
        if(!V_BSTR(&v))break;
        HRESULT hr=IUIAutomation_CreatePropertyConditionEx(reader.api,UIA_NamePropertyId,v,PropertyConditionFlags_IgnoreCase,&terms[n]);
        VariantClear(&v);if(FAILED(hr)||!terms[n])break;
        n++;
    }
    if(n==(int)countof(terms))IUIAutomation_CreateOrConditionFromNativeArray(reader.api,terms,n,&result);
    for(int i=0;i<n;i++)IUIAutomationCondition_Release(terms[i]);
    return result;
}
static int scanCallButtons(HWND w,int wanted,CallButton *out,int *sharing,int *video){
    IUIAutomationElement *root=NULL;
    if(!discordWindow(w)||IsIconic(w)||!startReader()||
       FAILED(IUIAutomation_ElementFromHandle(reader.api,w,&root))||!root)return -1;
    if(!reader.callNames)reader.callNames=callCondition();
    IUIAutomationElementArray *list=NULL;
    if(reader.callNames)IUIAutomationElement_FindAll(root,TreeScope_Descendants,reader.callNames,&list);
    IUIAutomationElement_Release(root);
    if(!list)return -1;
    CallButton items[48]={0};int count=0,n=0;
    if(SUCCEEDED(IUIAutomationElementArray_get_Length(list,&count))&&count<=(int)countof(items)){
        ULONGLONG until=GetTickCount64()+1800;
        for(int i=0;i<count;i++){
            if(GetTickCount64()>=until){
                for(int k=0;k<n;k++)IUIAutomationElement_Release(items[k].el);
                IUIAutomationElementArray_Release(list);return -1;
            }
            IUIAutomationElement *el=NULL;
            if(FAILED(IUIAutomationElementArray_GetElement(list,i,&el))||!el)continue;
            int kind=currentCallKindRead(el,&items[n].rect,&items[n].disabled);
            if(!kind){IUIAutomationElement_Release(el);continue;}
            items[n].kind=kind;items[n++].el=el;
        }
    }
    IUIAutomationElementArray_Release(list);
    int selected=selectCallButton(items,n,wanted);
    if(sharing&&selected>=0&&!items[selected].disabled){
        int index=selectCallButton(items,n,SHARE_OPEN);
        if(index>=0&&neighbors(items+selected,items+index)){
            int pressed=items[index].kind==SHARE_OPEN?readToggleState(items[index].el):-1;
            *sharing=shareControl(items,index,pressed);
        }
    }
    if(video&&selected>=0&&!items[selected].disabled){
        int index=selectCallButton(items,n,VIDEO_SWITCH);
        if(index>=0&&neighbors(items+selected,items+index)&&!items[index].disabled){
            int kind=items[index].kind;
            *video=kind==VIDEO_OFF?1:kind==VIDEO_ON?0:readToggleState(items[index].el);
        }
    }
    if(selected>=0)*out=items[selected];
    for(int i=0;i<n;i++)if(i!=selected)IUIAutomationElement_Release(items[i].el);
    return selected;
}


static int findCallButton(HWND w,int wanted,CallButton *out){
    return scanCallButtons(w,wanted,out,NULL,NULL);
}
static int desktopInCall(int *sharing,int *video){
    HWND w=NULL;EnumWindows(findDiscordWindow,(LPARAM)&w);
    CallButton leave={0};
    *sharing=*video=-1;
    if(!w||IsIconic(w)||scanCallButtons(w,CALL_LEAVE,&leave,sharing,video)<0)return 0;
    int enabled=!leave.disabled;IUIAutomationElement_Release(leave.el);return enabled;
}
