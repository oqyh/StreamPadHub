#pragma once
// Tokens stay on the local PC under the current Windows user. The dialog is
// created on the private service thread, away from profile and webview data.
#define SECRET_CAP 2561
static int readSecret(const WCHAR *name,char *out){
    *out=0;PCREDENTIALW c=NULL;
    if(!CredReadW(name,CRED_TYPE_GENERIC,0,&c))return 0;
    DWORD n=c->CredentialBlobSize;
    if(n>0&&n<SECRET_CAP){memcpy(out,c->CredentialBlob,n);out[n]=0;}
    if(n)SecureZeroMemory(c->CredentialBlob,n);
    CredFree(c);return *out!=0;
}
static int writeSecret(const WCHAR *name,const char *secret){
    CREDENTIALW c={0};c.Type=CRED_TYPE_GENERIC;c.TargetName=(LPWSTR)name;
    c.UserName=L"GoldKingZ Stream Pad";c.Persist=CRED_PERSIST_LOCAL_MACHINE;
    c.CredentialBlobSize=(DWORD)strlen(secret);c.CredentialBlob=(LPBYTE)secret;
    return CredWriteW(&c,0)!=0;
}
static LRESULT CALLBACK accountWindow(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_COMMAND&&HIWORD(wp)==BN_CLICKED){
        SetWindowLongPtrW(w,GWLP_USERDATA,LOWORD(wp));return 0;
    }
    if(msg==WM_CLOSE){SetWindowLongPtrW(w,GWLP_USERDATA,IDCANCEL);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
static volatile LONG dialogOpen;
static void account(Job *j,const WCHAR *key,const WCHAR *title,const WCHAR *hint){
    if(j->remote){note(j,"Set up on PC");return;}
    if(InterlockedExchange(&dialogOpen,1)){note(j,"Already open");return;}
    HMODULE mod=NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&dialogOpen,&mod);
    WCHAR name[72];swprintf(name,countof(name),L"StreamPad.Account.%p",(void*)mod);
    WNDCLASSW wc={0};wc.hInstance=mod;wc.lpszClassName=name;wc.lpfnWndProc=accountWindow;
    wc.hCursor=LoadCursorW(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    if(!RegisterClassW(&wc)){note(j,"Window error");InterlockedExchange(&dialogOpen,0);return;}
    HWND w=CreateWindowExW(WS_EX_TOPMOST|WS_EX_DLGMODALFRAME,name,title,
        WS_POPUP|WS_CAPTION|WS_SYSMENU,0,0,492,219,NULL,NULL,mod,NULL);
    if(!w){UnregisterClassW(name,mod);note(j,"Window error");InterlockedExchange(&dialogOpen,0);return;}
    HWND items[5];DWORD all=WS_CHILD|WS_VISIBLE;
    items[0]=CreateWindowW(L"STATIC",hint,all,18,14,446,62,w,NULL,NULL,NULL);
    items[1]=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",all|ES_PASSWORD|WS_TABSTOP|ES_AUTOHSCROLL,18,79,443,26,w,(HMENU)100,NULL,NULL);
    items[2]=CreateWindowW(L"BUTTON",L"Forget",all|WS_TABSTOP,18,127,90,30,w,(HMENU)3,NULL,NULL);
    items[3]=CreateWindowW(L"BUTTON",L"Cancel",all|WS_TABSTOP,267,127,90,30,w,(HMENU)IDCANCEL,NULL,NULL);
    items[4]=CreateWindowW(L"BUTTON",L"Save",all|WS_TABSTOP|BS_DEFPUSHBUTTON,370,127,90,30,w,(HMENU)IDOK,NULL,NULL);
    for(int i=0;i<5;i++)SendMessageW(items[i],WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
    SetWindowPos(w,HWND_TOPMOST,(GetSystemMetrics(SM_CXSCREEN)-492)/2,(GetSystemMetrics(SM_CYSCREEN)-219)/2,0,0,SWP_NOSIZE|SWP_SHOWWINDOW);
    SetForegroundWindow(w);SetFocus(items[1]);
    note(j,"Cancelled");
    ULONGLONG end=GetTickCount64()+180000;
    while(IsWindow(w)&&active(j)&&GetTickCount64()<end){
        MSG m;
        int command=(int)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(command)SetWindowLongPtrW(w,GWLP_USERDATA,0);
        if(!command){
            if(!PeekMessageW(&m,NULL,0,0,PM_REMOVE)){MsgWaitForMultipleObjects(0,NULL,FALSE,200,QS_ALLINPUT);continue;}
            if(m.message==WM_QUIT||(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE))break;
            if(m.message==WM_KEYDOWN&&m.wParam==VK_TAB){
                SetFocus(GetNextDlgTabItem(w,GetFocus(),GetKeyState(VK_SHIFT)<0));continue;
            }
            if(m.message==WM_KEYDOWN&&m.wParam==VK_RETURN)command=GetFocus()==items[1]?IDOK:GetDlgCtrlID(GetFocus());
            else{TranslateMessage(&m);DispatchMessageW(&m);continue;}
        }
        if(command==IDCANCEL)break;
        if(command==3){
            if(MessageBoxW(w,L"Remove this saved credential?",title,MB_YESNO|MB_ICONQUESTION)==IDYES){
                note(j,CredDeleteW(key,CRED_TYPE_GENERIC,0)?"Removed":"No saved key");break;
            }
            continue;
        }
        if(command==IDOK){
            WCHAR input[SECRET_CAP];char secret[SECRET_CAP];
            int len=GetWindowTextLengthW(items[1]);
            GetWindowTextW(items[1],input,SECRET_CAP);
            int ok=len>0&&len<SECRET_CAP&&WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,input,-1,secret,SECRET_CAP,NULL,NULL)>0&&writeSecret(key,secret);
            SecureZeroMemory(input,sizeof(input));SecureZeroMemory(secret,sizeof(secret));
            note(j,ok?"Saved":"Invalid key");break;
        }
    }
    if(IsWindow(w)){SetWindowTextW(items[1],L"");DestroyWindow(w);}
    UnregisterClassW(name,mod);InterlockedExchange(&dialogOpen,0);
}
