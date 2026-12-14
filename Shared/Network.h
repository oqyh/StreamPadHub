#pragma once
// Hosts are constants in reviewed source. Disable redirects, system credential
// forwarding and cookies. Never return third-party response bodies in badges.
static HINTERNET connection(const WCHAR *host,INTERNET_PORT port,HINTERNET *session){
    *session=WinHttpOpen(L"GoldKingZ-StreamPad/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,NULL,NULL,0);
    if(!*session)return NULL;
    WinHttpSetTimeouts(*session,3000,3500,4000,5000);
    return WinHttpConnect(*session,host,port,0);
}
static HINTERNET request(HINTERNET conn,const WCHAR *method,const WCHAR *path,int tls){
    if(!conn)return NULL;
    HINTERNET r=WinHttpOpenRequest(conn,method,path,NULL,NULL,NULL,tls?WINHTTP_FLAG_SECURE:0);
    DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(r&&!WinHttpSetOption(r,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof(disabled))){WinHttpCloseHandle(r);return NULL;}
    return r;
}
static void closeHttp(HINTERNET h){if(h)WinHttpCloseHandle(h);}
static DWORD statusCode(HINTERNET req){
    DWORD n=sizeof(DWORD),code=0;
    WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&code,&n,NULL);return code;
}
static int headerSafe(const char *s){
    for(;*s;s++)if((unsigned char)*s<33||(unsigned char)*s>126)return 0;
    return 1;
}
static cJSON *httpAuth(const char *scheme,Job *j,const WCHAR *host,const WCHAR *verb,const char *path,const char *access,const char *client,cJSON *payload){
    HINTERNET h=NULL,c=NULL,r=NULL;
    WCHAR wpath[4096],headers[3200];char header[3200];char *body=NULL,*buffer=NULL;DWORD code=0;
    cJSON *out=NULL;
    if(!active(j)||!headerSafe(access)||!headerSafe(client)||!wideText(path,wpath,countof(wpath))){note(j,"Check settings");return NULL;}
    int n=snprintf(header,sizeof(header),"Content-Type: application/json\r\nAuthorization: %s %s\r\n%s%s%s",scheme,access,
                   *client?"Client-Id: ":"",client,*client?"\r\n":"");
    if(n<0||n>=(int)sizeof(header)||!wideText(header,headers,countof(headers)))goto finish;
    c=connection(host,443,&h);r=request(c,verb,wpath,1);if(!r)goto finish;
    if(payload&&!(body=cJSON_PrintUnformatted(payload)))goto finish;
    DWORD len=body?(DWORD)strlen(body):0;
    if(!WinHttpSendRequest(r,headers,(DWORD)-1,body,len,len,0)||!WinHttpReceiveResponse(r,NULL))goto finish;
    code=statusCode(r);
    if(code<200||code>299)goto finish;
    DWORD total=0,got=0,cap=4096;buffer=malloc(cap+1);
    ULONGLONG end=GetTickCount64()+9000;
    while(buffer&&GetTickCount64()<end){
        if(total==cap){
            if(cap>=2097152)break;
            char *more=realloc(buffer,(cap*=2)+1);if(!more)break;buffer=more;
        }
        if(!WinHttpReadData(r,buffer+total,cap-total,&got))break;
        if(!got){
            buffer[total]=0;
            if(total)out=cJSON_ParseWithOpts(buffer,NULL,1);
            else if(wcscmp(verb,L"GET"))out=cJSON_CreateObject();
            if(out&&!cJSON_IsObject(out)&&!cJSON_IsArray(out)){cJSON_Delete(out);out=NULL;}
            break;
        }
        total+=got;
    }
finish:
    SecureZeroMemory(headers,sizeof(headers));SecureZeroMemory(header,sizeof(header));
    free(buffer);cJSON_free(body);closeHttp(r);closeHttp(c);closeHttp(h);
    if(!out){
        if(!code)note(j,"Offline");
        else if(code>=200&&code<300)note(j,"Incomplete reply");
        else if(code==401)note(j,"Renew token");
        else if(code==403)note(j,"No access");
        else if(code==429)note(j,"Rate limited");
        else snprintf(j->note,sizeof(j->note),"HTTP %lu",(unsigned long)code);
    }
    return out;
}
static cJSON *http(Job *j,const WCHAR *host,const WCHAR *verb,const char *path,const char *access,const char *client,cJSON *payload){
    return httpAuth("Bearer",j,host,verb,path,access,client,payload);
}
static int urlpart(const char *in,char *dest,size_t size){
    const char hex[]="0123456789ABCDEF";size_t n=0;
    for(;*in;in++){
        unsigned char v=(unsigned char)*in;
        if(n+4>size)return 0;
        if(isalnum(v)||strchr("._~-",v))dest[n++]=v;
        else{dest[n++]='%';dest[n++]=hex[v>>4];dest[n++]=hex[v&15];}
    }
    dest[n]=0;return 1;
}
static HINTERNET wsOpen(const WCHAR *host,INTERNET_PORT port,int tls,const WCHAR *path,HINTERNET *s,HINTERNET *c){
    *c=connection(host,port,s);HINTERNET r=request(*c,L"GET",path,tls),socket=NULL;
    if(r&&WinHttpSetOption(r,WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,NULL,0)&&
       WinHttpSendRequest(r,NULL,0,NULL,0,0,0)&&WinHttpReceiveResponse(r,NULL)&&statusCode(r)==101)
        socket=WinHttpWebSocketCompleteUpgrade(r,0);
    closeHttp(r);return socket;
}
static int wsSend(HINTERNET socket,cJSON *o){
    char *s=cJSON_PrintUnformatted(o);
    int ok=s&&!WinHttpWebSocketSend(socket,WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,s,(DWORD)strlen(s));
    cJSON_free(s);return ok;
}
static cJSON *wsReceive(HINTERNET socket){
    char *buf=malloc(262145);DWORD n=0,got=0;
    WINHTTP_WEB_SOCKET_BUFFER_TYPE kind;cJSON *out=NULL;
    while(buf&&n<262144&&!WinHttpWebSocketReceive(socket,buf+n,262144-n,&got,&kind)){
        n+=got;
        if(kind==WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE){buf[n]=0;out=cJSON_Parse(buf);break;}
        if(kind!=WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE||!got)break;
    }
    free(buf);return out;
}
