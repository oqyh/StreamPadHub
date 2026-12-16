#pragma once
typedef struct {LONG values[32];ULONG length;} MenuId;
typedef struct {HWND window;DWORD process;MenuId menu,slider,mute;} MenuIdentity;
typedef struct {
    MenuIdentity id;
    IUIAutomationRangeValuePattern *volume;
    IUIAutomationTogglePattern *toggle;
    IUIAutomationInvokePattern *invoke;
    int percent,muted;
} DesktopMenu;
static void freeMenu(DesktopMenu *m){
    if(m->volume)IUIAutomationRangeValuePattern_Release(m->volume);
    if(m->toggle)IUIAutomationTogglePattern_Release(m->toggle);
    if(m->invoke)IUIAutomationInvokePattern_Release(m->invoke);
    *m=(DesktopMenu){0};
}
static int runtimeId(IUIAutomationElement *el,MenuId *id){
    SAFEARRAY *ids=NULL;
    if(FAILED(IUIAutomationElement_GetRuntimeId(el,&ids))||!ids)return 0;
    LONG low=0,high=0;int ok=0;
    if(SafeArrayGetDim(ids)==1&&SafeArrayGetElemsize(ids)==sizeof(LONG)&&
       SUCCEEDED(SafeArrayGetLBound(ids,1,&low))&&SUCCEEDED(SafeArrayGetUBound(ids,1,&high))&&
       low==0&&high>=1&&high<(LONG)countof(id->values)){
        LONG *values=NULL;
        if(SUCCEEDED(SafeArrayAccessData(ids,(void**)&values))){
            id->length=(ULONG)high+1;memcpy(id->values,values,id->length*sizeof(LONG));
            SafeArrayUnaccessData(ids);ok=1;
        }
    }
    SafeArrayDestroy(ids);return ok;
}
static int shown(IUIAutomationElement *el){
    BOOL off=TRUE,enabled=FALSE;RECT rect;
    return SUCCEEDED(IUIAutomationElement_get_CurrentIsOffscreen(el,&off))&&!off&&
        SUCCEEDED(IUIAutomationElement_get_CurrentIsEnabled(el,&enabled))&&enabled&&
        SUCCEEDED(IUIAutomationElement_get_CurrentBoundingRectangle(el,&rect))&&
        rect.right>rect.left&&rect.bottom>rect.top;
}
static IUIAutomationElement *oneType(IUIAutomationElement *root,CONTROLTYPEID type){
    VARIANT v;VariantInit(&v);V_VT(&v)=VT_I4;V_I4(&v)=type;
    IUIAutomationCondition *cond=NULL;
    if(FAILED(IUIAutomation_CreatePropertyCondition(reader.api,UIA_ControlTypePropertyId,v,&cond))||!cond)return NULL;
    IUIAutomationElementArray *rows=NULL;
    HRESULT hr=IUIAutomationElement_FindAll(root,TreeScope_Descendants,cond,&rows);
    IUIAutomationCondition_Release(cond);
    if(FAILED(hr)||!rows)return NULL;
    int count=0;IUIAutomationElement *result=NULL;
    if(SUCCEEDED(IUIAutomationElementArray_get_Length(rows,&count))&&count==1)
        IUIAutomationElementArray_GetElement(rows,0,&result);
    IUIAutomationElementArray_Release(rows);
    if(result&&!shown(result)){IUIAutomationElement_Release(result);return NULL;}
    return result;
}
static int menuLabel(IUIAutomationElement *el,const WCHAR *expected){
    BSTR name=NULL;
    int match=SUCCEEDED(IUIAutomationElement_get_CurrentName(el,&name))&&name&&!_wcsicmp(name,expected);
    SysFreeString(name);return match;
}
static IUIAutomationElement *menuItemByName(IUIAutomationElement *menu,const WCHAR *name,int caption){
    VARIANT v;VariantInit(&v);V_VT(&v)=VT_BSTR;V_BSTR(&v)=SysAllocString(name);
    if(!V_BSTR(&v))return NULL;
    IUIAutomationCondition *cond=NULL;
    HRESULT hr=IUIAutomation_CreatePropertyCondition(reader.api,UIA_NamePropertyId,v,&cond);
    VariantClear(&v);if(FAILED(hr)||!cond)return NULL;
    IUIAutomationElementArray *rows=NULL;
    hr=IUIAutomationElement_FindAll(menu,TreeScope_Descendants,cond,&rows);
    IUIAutomationCondition_Release(cond);
    if(FAILED(hr)||!rows)return NULL;
    int n=0;IUIAutomationElement *result=NULL;
    IUIAutomationElementArray_get_Length(rows,&n);
    if(n>0&&n<=6)for(int i=0;i<n;i++){
        IUIAutomationElement *el=NULL;CONTROLTYPEID type=0;
        if(FAILED(IUIAutomationElementArray_GetElement(rows,i,&el))||!el)continue;
        IUIAutomationElement_get_CurrentControlType(el,&type);
        if((type==UIA_MenuItemControlTypeId||type==UIA_CheckBoxControlTypeId||
            (caption&&(type==UIA_TextControlTypeId||type==UIA_GroupControlTypeId)))&&shown(el)){
            if(!result){result=el;continue;}
            IUIAutomationElement_Release(result);IUIAutomationElement_Release(el);result=NULL;break;
        }
        IUIAutomationElement_Release(el);
    }
    IUIAutomationElementArray_Release(rows);return result;
}
static void readLocalMute(IUIAutomationElement *menu,DesktopMenu *m){
    IUIAutomationElement *el=menuItemByName(menu,L"Mute",0);
    if(!el)return;
    if(!runtimeId(el,&m->id.mute))goto finish;
    if(SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(el,UIA_TogglePatternId,
        &IID_IUIAutomationTogglePattern,(void**)&m->toggle))&&m->toggle){
        enum ToggleState value=ToggleState_Indeterminate;
        if(SUCCEEDED(IUIAutomationTogglePattern_get_CurrentToggleState(m->toggle,&value))&&
           (value==ToggleState_Off||value==ToggleState_On))m->muted=value==ToggleState_On;
    }else{
        BSTR props=NULL;IUIAutomationElement_get_CurrentAriaProperties(el,&props);
        int checked=ariaState(props);SysFreeString(props);
        if(checked>=0&&SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(el,UIA_InvokePatternId,
            &IID_IUIAutomationInvokePattern,(void**)&m->invoke))&&m->invoke)m->muted=checked;
    }
finish:
    IUIAutomationElement_Release(el);
}
static int readLocalMenu(DesktopMenu *m){
    *m=(DesktopMenu){.percent=-1,.muted=-1};
    HWND w=NULL;EnumWindows(findDiscordWindow,(LPARAM)&w);
    if(!w||IsIconic(w)||!startReader())return 0;
    m->id.window=w;GetWindowThreadProcessId(w,&m->id.process);
    IUIAutomationElement *root=NULL,*menu=NULL,*slider=NULL,*group=NULL;
    int found=0;
    if(FAILED(IUIAutomation_ElementFromHandle(reader.api,w,&root))||!root)goto finish;
    menu=oneType(root,UIA_MenuControlTypeId);
    if(!menu||!runtimeId(menu,&m->id.menu))goto finish;
    slider=oneType(menu,UIA_SliderControlTypeId);
    if(!slider||!runtimeId(slider,&m->id.slider))goto finish;
    if(!menuLabel(slider,L"User Volume")){
        group=menuItemByName(menu,L"User Volume",1);if(!group)goto finish;
        IUIAutomationElement *inner=oneType(group,UIA_SliderControlTypeId);BOOL same=FALSE;
        if(inner){IUIAutomation_CompareElements(reader.api,slider,inner,&same);IUIAutomationElement_Release(inner);}
        if(!same&&!(menuLabel(slider,L"")||menuLabel(slider,L"Volume")))goto finish;
    }
    if(SUCCEEDED(IUIAutomationElement_GetCurrentPatternAs(slider,UIA_RangeValuePatternId,
        &IID_IUIAutomationRangeValuePattern,(void**)&m->volume))&&m->volume){
        double low,high,value;BOOL ro=TRUE;
        if(SUCCEEDED(IUIAutomationRangeValuePattern_get_CurrentIsReadOnly(m->volume,&ro))&&!ro&&
           SUCCEEDED(IUIAutomationRangeValuePattern_get_CurrentMinimum(m->volume,&low))&&low==0&&
           SUCCEEDED(IUIAutomationRangeValuePattern_get_CurrentMaximum(m->volume,&high))&&high==200&&
           SUCCEEDED(IUIAutomationRangeValuePattern_get_CurrentValue(m->volume,&value))&&value>=0&&value<=200)
            m->percent=(int)(value+.5);
    }
    readLocalMute(menu,m);found=m->percent>=0||m->muted>=0;
finish:
    if(slider)IUIAutomationElement_Release(slider);
    if(group)IUIAutomationElement_Release(group);
    if(menu)IUIAutomationElement_Release(menu);
    if(root)IUIAutomationElement_Release(root);
    if(!found)freeMenu(m);
    return found;
}
static int applyLocalMenu(DesktopMenu *m,int isMute,int value){
    if(!discordWindow(m->id.window)||IsIconic(m->id.window))return 0;
    if(!isMute)return m->percent>=0&&m->volume&&SUCCEEDED(IUIAutomationRangeValuePattern_SetValue(m->volume,(double)value));
    if(m->muted<0)return 0;
    if(m->muted==value)return 1;
    if(m->toggle)return SUCCEEDED(IUIAutomationTogglePattern_Toggle(m->toggle));
    return m->invoke&&SUCCEEDED(IUIAutomationInvokePattern_Invoke(m->invoke));
}
