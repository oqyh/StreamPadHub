#pragma once
#include <ole2.h>
#include <initguid.h>
#include <uiautomationclient.h>

typedef struct {int mute,deaf;} VoicePair;
#define UNKNOWN_PAIR ((VoicePair){-1,-1})
static const WCHAR *voiceNames[]={
    L"Mute",L"Unmute",L"Deafen",L"Undeafen",
    L"Mute (Ctrl+Shift+M)",L"Unmute (Ctrl+Shift+M)",L"Deafen (Ctrl+Shift+D)",L"Undeafen (Ctrl+Shift+D)"
};
static int labelIndex(const WCHAR *name){
    if(name)for(size_t i=0;i<countof(voiceNames);i++)if(!_wcsicmp(name,voiceNames[i]))return i%4;
    return -1;
}
static int ariaState(const WCHAR *s){
    while(s&&*s){
        const WCHAR *end=wcschr(s,L';');size_t n=end?(size_t)(end-s):wcslen(s);
        if((n==12&&!wcsncmp(s,L"checked=true",n))||(n==12&&!wcsncmp(s,L"pressed=true",n)))return 1;
        if((n==13&&!wcsncmp(s,L"checked=false",n))||(n==13&&!wcsncmp(s,L"pressed=false",n)))return 0;
        if(!end)break;
        s=end+1;while(*s==' ')s++;
    }
    return -1;
}
typedef struct {
    int initialized;
    IUIAutomation *api;
    IUIAutomationCondition *names,*callNames;
    IUIAutomationElement *pair[2];
    HWND window;
    int inverseSeen[2];
} Reader;
#ifdef _MSC_VER
static __declspec(thread) Reader reader;
#else
static __thread Reader reader;
#endif
static void clearPair(void){
    for(int i=0;i<2;i++){
        if(reader.pair[i])IUIAutomationElement_Release(reader.pair[i]);
        reader.pair[i]=NULL;reader.inverseSeen[i]=0;
    }
    reader.window=NULL;
}
static void closeReader(void){
    clearPair();
    if(reader.names)IUIAutomationCondition_Release(reader.names);
    if(reader.callNames)IUIAutomationCondition_Release(reader.callNames);
    if(reader.api)IUIAutomation_Release(reader.api);
    if(reader.initialized)CoUninitialize();
    reader=(Reader){0};
}
static int startReader(void){
    if(reader.names)return 1;
    if(FAILED(CoInitializeEx(NULL,COINIT_MULTITHREADED)))return 0;
    reader.initialized=1;
    IUIAutomation2 *v2=NULL;
    if(FAILED(CoCreateInstance(&CLSID_CUIAutomation8,NULL,CLSCTX_INPROC_SERVER,&IID_IUIAutomation2,(void**)&v2))){
        closeReader();return 0;
    }
    IUIAutomation2_put_ConnectionTimeout(v2,700);
    IUIAutomation2_put_TransactionTimeout(v2,900);
    reader.api=(IUIAutomation*)v2;
    IUIAutomationCondition *conditions[countof(voiceNames)]={0};
    int n=0;
    for(size_t i=0;i<countof(voiceNames);i++){
        VARIANT v;VariantInit(&v);V_VT(&v)=VT_BSTR;V_BSTR(&v)=SysAllocString(voiceNames[i]);
        if(!V_BSTR(&v))break;
        HRESULT hr=IUIAutomation_CreatePropertyConditionEx(reader.api,UIA_NamePropertyId,v,PropertyConditionFlags_IgnoreCase,&conditions[n]);
        VariantClear(&v);if(FAILED(hr))break;
        n++;
    }
    if(n==(int)countof(voiceNames))
        IUIAutomation_CreateOrConditionFromNativeArray(reader.api,conditions,n,&reader.names);
    for(int i=0;i<n;i++)IUIAutomationCondition_Release(conditions[i]);
    if(!reader.names){closeReader();return 0;}
    return 1;
}
static int discordWindow(HWND w){
    WCHAR name[64];DWORD pid=0;
    if(!IsWindowVisible(w)||!GetClassNameW(w,name,countof(name))||wcscmp(name,L"Chrome_WidgetWin_1"))return 0;
    GetWindowThreadProcessId(w,&pid);return discordProcess(pid);
}
static BOOL CALLBACK findDiscordWindow(HWND window,LPARAM data){
    if(discordWindow(window)){
        HWND *found=(HWND*)data;
        if(*found){*found=NULL;return FALSE;}
        *found=window;
    }
    return TRUE;
}
static int elementLabel(IUIAutomationElement *el){
    BSTR name=NULL;
    if(FAILED(IUIAutomationElement_get_CurrentName(el,&name)))return -1;
    int label=labelIndex(name);SysFreeString(name);return label;
}
static int discoverPair(void){
    HWND w=NULL;EnumWindows(findDiscordWindow,(LPARAM)&w);
    if(!w||IsIconic(w)||!startReader())return 0;
    IUIAutomationElement *root=NULL;
    if(FAILED(IUIAutomation_ElementFromHandle(reader.api,w,&root))||!root)return 0;
    IUIAutomationElementArray *list=NULL;
    HRESULT hr=IUIAutomationElement_FindAll(root,TreeScope_Descendants,reader.names,&list);
    IUIAutomationElement_Release(root);
    if(FAILED(hr)||!list)return 0;
    int n=0,ambiguous=0;IUIAutomationElementArray_get_Length(list,&n);
    ULONGLONG until=GetTickCount64()+1300;
    if(n<=12)for(int i=0;i<n;i++){
        if(GetTickCount64()>=until){ambiguous=1;break;}
        IUIAutomationElement *el=NULL;CONTROLTYPEID type=0;
        if(FAILED(IUIAutomationElementArray_GetElement(list,i,&el))||!el)continue;
        int k=elementLabel(el);
        IUIAutomationElement_get_CurrentControlType(el,&type);
        if(k>=0&&(type==UIA_ButtonControlTypeId||type==UIA_CheckBoxControlTypeId)){
            if(!reader.pair[k/2]){reader.pair[k/2]=el;continue;}
            ambiguous=1;
        }
        IUIAutomationElement_Release(el);
    }
    IUIAutomationElementArray_Release(list);
    if(ambiguous||!reader.pair[0]||!reader.pair[1]){clearPair();return 0;}
    reader.window=w;return 1;
}
static int interpretSwitch(int label,int value,int *inverseSeen){
    if(label%2){
        if(value==0)return -1;
        *inverseSeen=1;return 1;
    }
    return value<0&&*inverseSeen?0:value;
}
static int readToggleState(IUIAutomationElement *el){
    BSTR props=NULL;
    IUIAutomationElement_get_CurrentAriaProperties(el,&props);
    int value=ariaState(props);SysFreeString(props);
    if(value<0){
        VARIANT v;VariantInit(&v);
        if(SUCCEEDED(IUIAutomationElement_GetCurrentPropertyValueEx(el,UIA_ToggleToggleStatePropertyId,TRUE,&v))
           &&V_VT(&v)==VT_I4&&(V_I4(&v)==0||V_I4(&v)==1))value=(int)V_I4(&v);
        VariantClear(&v);
    }
    return value;
}
static int readSwitch(IUIAutomationElement *el,int label){
    return interpretSwitch(label,readToggleState(el),&reader.inverseSeen[label/2]);
}
static VoicePair desktopVoice(void){
    if(reader.window&&(!discordWindow(reader.window)||IsIconic(reader.window)))clearPair();
    if(!reader.window&&!discoverPair())return UNKNOWN_PAIR;
    int labels[2];RECT r[2];
    for(int i=0;i<2;i++){
        IUIAutomationElement *el=reader.pair[i];BOOL disabled=TRUE;
        labels[i]=elementLabel(el);
        if(labels[i]<0||labels[i]/2!=i||
           FAILED(IUIAutomationElement_get_CurrentIsOffscreen(el,&disabled))||disabled||
           FAILED(IUIAutomationElement_get_CurrentBoundingRectangle(el,&r[i]))||
           r[i].right<=r[i].left||r[i].bottom<=r[i].top){clearPair();return UNKNOWN_PAIR;}
    }
    LONG h=r[0].bottom-r[0].top;
    if(labs(r[0].left-r[1].left)>6*h||r[0].bottom<=r[1].top||r[1].bottom<=r[0].top){
        clearPair();return UNKNOWN_PAIR;
    }
    return (VoicePair){readSwitch(reader.pair[0],labels[0]),readSwitch(reader.pair[1],labels[1])};
}

static int invokeDiscordButton(IUIAutomationElement *el){
    IUIAutomationInvokePattern *invoke=NULL;
    if(FAILED(IUIAutomationElement_GetCurrentPatternAs(el,UIA_InvokePatternId,
        &IID_IUIAutomationInvokePattern,(void**)&invoke))||!invoke)return -1;
    HRESULT hr=IUIAutomationInvokePattern_Invoke(invoke);
    IUIAutomationInvokePattern_Release(invoke);return hr==S_OK?1:0;
}
static int invokeShareButton(IUIAutomationElement *el){
    int sent=invokeDiscordButton(el);
    if(sent>=0)return sent;
    IUIAutomationTogglePattern *pattern=NULL;
    if(FAILED(IUIAutomationElement_GetCurrentPatternAs(el,UIA_TogglePatternId,
        &IID_IUIAutomationTogglePattern,(void**)&pattern))||!pattern)return -1;
    HRESULT hr=IUIAutomationTogglePattern_Toggle(pattern);
    IUIAutomationTogglePattern_Release(pattern);return SUCCEEDED(hr)?1:0;
}
static int toggleDesktop(int which){
    IUIAutomationElement *el=reader.pair[which];BOOL enabled=FALSE;
    if(!el||!reader.window||!discordWindow(reader.window)||
       FAILED(IUIAutomationElement_get_CurrentIsEnabled(el,&enabled))||!enabled)return -1;
    IUIAutomationTogglePattern *pattern=NULL;
    if(FAILED(IUIAutomationElement_GetCurrentPatternAs(el,UIA_TogglePatternId,
        &IID_IUIAutomationTogglePattern,(void**)&pattern))||!pattern)return invokeDiscordButton(el);
    HRESULT hr=IUIAutomationTogglePattern_Toggle(pattern);
    IUIAutomationTogglePattern_Release(pattern);return SUCCEEDED(hr)?1:0;
}
