#pragma once
static void b64url32(const unsigned char bytes[32],char out[44]){
    static const char abc[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    unsigned acc=0,n=0,bits=0;
    for(int i=0;i<32;i++){
        acc=(acc<<8)|bytes[i];bits+=8;
        while(bits>=6){bits-=6;out[n++]=abc[(acc>>bits)&63];}
    }
    out[n++]=abc[(acc<<(6-bits))&63];out[n]=0;
}
static int proof(char verifier[44],char challenge[44]){
    unsigned char raw[32]={0};
    BCRYPT_ALG_HANDLE alg=NULL;
    int ok=BCryptGenRandom(NULL,raw,sizeof(raw),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0;
    if(ok){
        b64url32(raw,verifier);
        ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)==0&&
           BCryptHash(alg,NULL,0,(PUCHAR)verifier,43,raw,sizeof(raw))==0;
        if(ok)b64url32(raw,challenge);
    }
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    SecureZeroMemory(raw,sizeof(raw));return ok;
}
static cJSON *postGrant(Job *j,char *form){
    HINTERNET h=NULL,c=connection(L"discord.com",443,&h);
    HINTERNET r=request(c,L"POST",L"/api/v10/oauth2/token",1);
    char body[16385]={0};DWORD n=0,got=0,len=(DWORD)strlen(form),code=0;
    cJSON *out=NULL;
    note(j,"Could not reach Discord. Check your connection.");
    if(!r||!active(j)||!WinHttpSendRequest(r,L"Content-Type: application/x-www-form-urlencoded\r\n",
          (DWORD)-1,form,len,len,0)||!WinHttpReceiveResponse(r,NULL))goto end;
    code=statusCode(r);
    if(code!=200){
        if(code==429)note(j,"Discord rate limit. Wait before connecting again.");
        else if(IS("connect"))snprintf(j->note,sizeof(j->note),"Discord refused login (%lu). Check the http://localhost redirect and app permissions.",(unsigned long)code);
        else note(j,"Use Connect Discord on the PC. Public Client is needed for automatic renewal.");
        goto end;
    }
    note(j,"Incomplete Discord authorization response.");
    ULONGLONG until=GetTickCount64()+7000;
    while(active(j)&&GetTickCount64()<until&&n<sizeof(body)-1){
        if(!WinHttpReadData(r,body+n,(DWORD)sizeof(body)-1-n,&got))break;
        if(!got){body[n]=0;out=cJSON_ParseWithOpts(body,NULL,1);break;}
        n+=got;
    }
end:
    SecureZeroMemory(body,sizeof(body));closeHttp(r);closeHttp(c);closeHttp(h);
    return out;
}
static int granted(cJSON *auth,const char *scope){
    cJSON *s=NULL;
    cJSON_ArrayForEach(s,get(auth,"scopes"))
        if(cJSON_IsString(s)&&eq(s->valuestring,scope))return 1;
    return 0;
}
static int authenticate(Job *j,const char *app,const char *access,long long expiry){
    cJSON *q=cJSON_CreateObject();putS(q,"access_token",access);
    cJSON *auth=rpc(j,"AUTHENTICATE",q);if(!auth)return 0;
    const char *id=str(get(auth,"user"),"id");
    int ok=snow(id)&&eq(str(get(auth,"application"),"id"),app)&&granted(auth,"rpc");
    if(ok){
        strcpy(selfId,id);expiresAt=expiry;
        allowShare=granted(auth,"rpc.screenshare.write");
        allowVideo=granted(auth,"rpc.video.write");
        note(j,"Discord connected");
    }else note(j,"Check Discord application ID, RPC permission and tester access.");
    drop(auth);return ok;
}
static void wipeField(cJSON *d,const char *field){
    char *v=cJSON_GetStringValue(get(d,field));if(v)SecureZeroMemory(v,strlen(v));
}
static int exchange(Job *j,const char *app,const char *grant,const char *verifier){
    char escaped[SECRET_CAP*3+4],form[sizeof(escaped)+256],saved[SECRET_CAP];
    int ok=0;cJSON *d=NULL;
    note(j,"Invalid authorization response from Discord.");
    if(!snow(app)||!*grant||!urlpart(grant,escaped,sizeof(escaped)))goto done;
    int n=verifier?snprintf(form,sizeof(form),"client_id=%s&grant_type=authorization_code&code=%s&code_verifier=%s&redirect_uri=http%%3A%%2F%%2Flocalhost",app,escaped,verifier):
        snprintf(form,sizeof(form),"client_id=%s&grant_type=refresh_token&refresh_token=%s",app,escaped);
    if(n<=0||n>=(int)sizeof(form)||!active(j))goto done;
    d=postGrant(j,form);if(!d||!active(j))goto done;
    const char *access=str(d,"access_token"),*refresh=str(d,"refresh_token");
    if(!verifier&&!*refresh)refresh=grant;
    int ttl=num(d,"expires_in");
    if(ttl<=0||!*access||strchr(access,':')||strchr(refresh,':')||!headerSafe(access)||!headerSafe(refresh))goto done;
    long long expiry=(long long)time(NULL)+ttl;
    n=snprintf(saved,sizeof(saved),"%s:%s:%lld:%s",app,access,expiry,refresh);
    if(n<=0||n>=(int)sizeof(saved)||!authenticate(j,app,access,expiry)||!active(j))goto done;
    if(!writeSecret(RPC_KEY,saved)){note(j,"Windows could not save the Discord connection.");goto done;}
    ok=1;
done:
    wipeField(d,"access_token");wipeField(d,"refresh_token");drop(d);
    SecureZeroMemory(saved,sizeof(saved));SecureZeroMemory(form,sizeof(form));SecureZeroMemory(escaped,sizeof(escaped));
    return ok;
}
static void connectDiscord(Job *j){
    char verifier[44]={0},challenge[44]={0};int ok=0;
    failures=0;retryAfter=0;
    note(j,"Could not create Discord authorization.");
    if(!snow(j->target)||!proof(verifier,challenge)||!openDiscord(j,j->target))goto end;
    cJSON *args=cJSON_CreateObject(),*scopes=cJSON_AddArrayToObject(args,"scopes");
    putS(args,"client_id",j->target);
    cJSON_AddItemToArray(scopes,cJSON_CreateString("rpc"));
    cJSON_AddItemToArray(scopes,cJSON_CreateString("identify"));
    cJSON_AddItemToArray(scopes,cJSON_CreateString("rpc.voice.read"));
    cJSON_AddItemToArray(scopes,cJSON_CreateString("rpc.voice.write"));
    if(j->flags==1){
        cJSON_AddItemToArray(scopes,cJSON_CreateString("rpc.video.write"));
        cJSON_AddItemToArray(scopes,cJSON_CreateString("rpc.screenshare.write"));
    }
    if(!putS(args,"code_challenge_method","S256")||!putS(args,"code_challenge",challenge)){drop(args);goto end;}
    cJSON *grant=rpc(j,"AUTHORIZE",args);
    if(grant){
        ok=exchange(j,j->target,str(grant,"code"),verifier);
        wipeField(grant,"code");drop(grant);
        if(ok&&j->flags==1&&(!allowVideo||!allowShare))note(j,"Voice connected. Use visible Discord controls for unapproved actions.");
    }
end:
    SecureZeroMemory(verifier,sizeof(verifier));
    if(!ok)resetPipe();
}
#define APP_ID_KEY L"StreamPad/GoldKingZ/DiscordApplicationId"
static int matchesSavedApp(const char *app){
    char draft[SECRET_CAP]={0};
    int match=!readSecret(APP_ID_KEY,draft)||eq(draft,app);
    SecureZeroMemory(draft,sizeof(draft));
    return match;
}
static int ensureRpc(Job *j){
    if(pipeHandle!=INVALID_HANDLE_VALUE&&(!expiresAt||expiresAt>(long long)time(NULL)+15))return 1;
    if(GetTickCount64()<retryAfter){note(j,lastFailure);return 0;}
    char secret[SECRET_CAP]={0};int ok=0;
    if(!readSecret(RPC_KEY,secret)){note(j,"Use Connect Discord on the PC.");goto done;}
    char *access=strchr(secret,':');
    if(access)*access++=0;
    char *stamp=access?strchr(access,':'):NULL,*refresh=NULL;
    if(stamp){*stamp++=0;refresh=strchr(stamp,':');if(refresh)*refresh++=0;}
    if(!access||!*access||!snow(secret)||!headerSafe(access)||(stamp&&(!digits(stamp)||!refresh))){
        note(j,"Use Connect Discord on the PC.");goto done;
    }
    if(!matchesSavedApp(secret)){note(j,"Use Connect Discord on the PC.");goto done;}
    long long expiry=stamp?strtoll(stamp,NULL,10):0;
    if(!openDiscord(j,secret))goto done;
    if(stamp&&expiry<=(long long)time(NULL)+15){
        if(refresh&&*refresh)ok=exchange(j,secret,refresh,NULL);
        else note(j,"Discord access expired. Use Connect Discord on the PC.");
    }else ok=authenticate(j,secret,access,expiry);
done:
    SecureZeroMemory(secret,sizeof(secret));
    if(!ok){
        resetPipe();snprintf(lastFailure,sizeof(lastFailure),"%s",j->note);
        retryAfter=GetTickCount64()+(3000U<<failures);
        if(failures<5)failures++;
    }else{failures=0;retryAfter=0;}
    return ok;
}
