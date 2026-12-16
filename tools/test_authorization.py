"""Run Discord authorization, nonce handling and renewal with a synthetic local peer."""
from pathlib import Path
import base64,hashlib
exec(Path(__file__).with_name('test_services.py').read_text().split("check('YouTube'")[0])
src=root/'Discord/src'
auth=(src/'Authorization.h').read_text()
ipc=(src/'Rpc.h').read_text()
room=(src/'Room.h').read_text()
raw=bytes(range(32))
verifier=base64.urlsafe_b64encode(raw).decode().rstrip('=')
digest=hashlib.sha256(verifier.encode()).digest()
challenge=base64.urlsafe_b64encode(digest).decode().rstrip('=')
prefix=prefix.replace('if(!hasCredential)return 0;strcpy(out,"test");return 1;', 'if(*key==L\'S\'){strcpy(out,draft);return !!*draft;}if(!hasCredential)return 0;strcpy(out,stored);return 1;').replace('static int hasCredential=1;', 'static int hasCredential; static char stored[SECRET_CAP],draft[SECRET_CAP];')
code=r'''
#define RPC_KEY L"test"
#define INVALID_HANDLE_VALUE -1
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG 2
#define BCRYPT_SHA256_ALGORITHM 0
typedef unsigned DWORD;
typedef unsigned long long ULONGLONG;
typedef void *BCRYPT_ALG_HANDLE;
typedef unsigned char *PUCHAR;
static int pipeHandle=-1,allowShare,allowVideo,starts,mode,requested,posts,saves,pongs;
static ULONGLONG retryAfter,now=1234;
static char lastFailure[128],selfId[24];
static unsigned sequence,failures;
static long long expiresAt,clockSecs=4000;
#define time(x) clockSecs
#define GetTickCount64() now
static int BCryptGenRandom(void *a,PUCHAR p,unsigned n,int flags){
    assert(n==32);for(int i=0;i<32;i++)p[i]=i;return 0;
}
static int BCryptOpenAlgorithmProvider(void **alg,int type,void *a,int b){*alg=&starts;return 0;}
#define BCryptCloseAlgorithmProvider(alg,b) ((void)0)
static int BCryptHash(void *alg,void *key,int k,PUCHAR p,int n,PUCHAR result,int cap){
    assert(n==43&&cap==32&&eq((char*)p,"VERIFIERTEST"));
    const unsigned char bytes[]={DIGESTTEST};memcpy(result,bytes,32);return 0;
}
static int headerSafe(const char *v){return !strpbrk(v,"\r\n");}
static int writeSecret(const WCHAR *k,const char *v){
    if(*k==L'S'){assert(strlen(v)<sizeof(draft));strcpy(draft,v);return 1;}
    assert(strlen(v)<sizeof(stored));strcpy(stored,v);saves++;return hasCredential=1;
}
static void resetPipe(void){pipeHandle=-1;selfId[0]=0;expiresAt=0;allowShare=allowVideo=0;}
static int openDiscord(Job *j,const char *app){
    assert(eq(app,"123456789012345678"));starts++;resetPipe();return pipeHandle=1;
}
static cJSON *postGrant(Job *j,char *body){
    assert(!strstr(body,"client_secret")&&strstr(body,"client_id=123456789012345678&"));posts++;
    if(strstr(body,"grant_type=authorization_code")){
        assert(strstr(body,"code=x%2By%26z&code_verifier=VERIFIERTEST&redirect_uri=http%3A%2F%2Flocalhost"));
    }else assert(strstr(body,"grant_type=refresh_token&refresh_token=r%2B1"));
    if(mode==3){note(j,"Offline");return NULL;}
    return cJSON_Parse("{\"access_token\":\"grant\",\"refresh_token\":\"r+1\",\"expires_in\":600}");
}
static int step;
static char reply[850];
static int frame(Job *j,DWORD code,char *data,DWORD len,ULONGLONG end){
    if(code==4){assert(eq(data,"ping"));pongs++;return 1;}
    cJSON *wire=cJSON_Parse(data),*a=get(wire,"args");assert(wire&&code==1);
    const char *answer=NULL;
    if(eq(str(wire,"cmd"),"AUTHORIZE")){
        requested++;
        assert(end==now+90000&&eq(str(a,"code_challenge_method"),"S256"));
        assert(eq(str(a,"client_id"),j->target)&&eq(str(a,"code_challenge"),"CHALLENGETEST"));
        assert(cJSON_GetArraySize(get(a,"scopes"))==(j->flags==1?6:4));
        answer=mode==1?"\"evt\":\"ERROR\",\"data\":{\"code\":4002}":"\"data\":{\"code\":\"x+y&z\"}";
    }else{
        assert(eq(str(wire,"cmd"),"AUTHENTICATE")&&end==now+2400);
        assert(eq(str(a,"access_token"),"grant"));
        answer=mode==2?"\"data\":{\"application\":{\"id\":\"9\"},\"user\":{\"id\":\"20\"},\"scopes\":[\"rpc\"]}":
        "\"data\":{\"application\":{\"id\":\"123456789012345678\"},\"user\":{\"id\":\"20\"},\"scopes\":[\"rpc\",\"identify\",\"rpc.voice.read\",\"rpc.voice.write\",\"rpc.screenshare.write\"]}";
    }
    snprintf(reply,sizeof(reply),"{\"nonce\":\"%s\",%s}",str(wire,"nonce"),answer);
    drop(wire);step=0;return 1;
}
static int transfer(Job *j,void *out,DWORD size,int writing,ULONGLONG end){
    if(mode==4)return 0;
    const char *s=step<2?"ping":step<4?"{\"nonce\":\"sp-stale\",\"data\":{}}":reply;
    if(step%2==0){DWORD h[]={step?1:3,strlen(s)};assert(size==sizeof(h));memcpy(out,h,size);}
    else{assert(size==strlen(s));memcpy(out,s,size);}
    step++;return 1;
}
''' + ipc[ipc.index('static int snow'):ipc.index('static int discordProcess')] + ipc[ipc.index('static cJSON *rpc'):ipc.index('static int openDiscord')] + auth[auth.index("static void b64url32"):auth.index("static cJSON *postGrant")] + auth[auth.index("static int granted"):]
code+=r'''
#include "SDK/StreamPad.h"
#define AcquireSRWLockExclusive(x)
#define ReleaseSRWLockExclusive(x)
#define CRED_TYPE_GENERIC 1
#define ERROR_NOT_FOUND 1168
#define GetLastError() 0
static int CredDeleteW(const WCHAR *key,int type,int flags){
    if(*key==L'S')*draft=0;
    else {*stored=0;hasCredential=0;}
    return 1;
}
static struct {int access;ULONGLONG retryUntil,noticeUntil;char notice[100];} voice;
static void resetVoice(void){memset(&voice,0,sizeof(voice));}
static void roomStatus(const char *kind,const char *notice){assert(!strstr(notice,"123456789012345678"));}
'''+room[room.index("static int validAppId"):room.index("#endif\nstatic void serviceJob")]
code=code.replace("VERIFIERTEST",verifier).replace("DIGESTTEST",','.join(map(str,digest))).replace("CHALLENGETEST",challenge)
check('Discord IPC, PKCE and reconnect',code,r'''
Job j={.action="connect",.target="123456789012345678",.flags=1};
mode=1;connectDiscord(&j);assert(!posts&&!saves&&strstr(j.note,"declined")&&pipeHandle==-1);
mode=2;connectDiscord(&j);assert(posts==1&&!saves&&pipeHandle==-1);
mode=3;connectDiscord(&j);assert(posts==2&&!saves&&pipeHandle==-1);
mode=4;connectDiscord(&j);assert(posts==2&&!saves&&strstr(j.note,"timed out"));
mode=0;connectDiscord(&j);
assert(requested==5&&saves==1&&posts==3&&allowShare&&!allowVideo&&eq(selfId,"20"));
assert(eq(stored,"123456789012345678:grant:4600:r+1")&&strstr(j.note,"Voice connected"));
strcpy(j.action,"mute");assert(ensureRpc(&j)&&saves==1);
resetPipe();assert(ensureRpc(&j)&&posts==3&&requested==5);
clockSecs+=600;assert(ensureRpc(&j)&&posts==4&&saves==2&&expiresAt==5200);
resetPipe();mode=4;assert(!ensureRpc(&j));int count=starts;
for(int k=0;k<100;k++)assert(!ensureRpc(&j));
assert(starts==count&&requested==5);now+=13000;mode=0;
strcpy(stored,"123456789012345678:grant");
assert(ensureRpc(&j)&&requested==5&&pongs>6&&posts==4);
resetPipe();strcpy(j.action,"connect");j.flags=0;connectDiscord(&j);
assert(requested==6&&saves==3&&posts==5);
StreamPadEvent e={0};
assert(!savedAppId(&e)&&eq(e.message,"123456789012345678"));
Job id={.action="connect",.target="987654321098765432",.value="3",.remote=1,.panel=1};
setupRoom(&id);assert(!*draft);
id.remote=0;setupRoom(&id);assert(!*id.target&&eq(draft,"987654321098765432")&&voice.access==2);
assert(requested==6&&saves==3&&posts==5&&pipeHandle==-1);
assert(!savedAppId(&e)&&eq(e.message,"987654321098765432"));
assert(!ensureRpc(&id)&&requested==6&&strstr(id.note,"Connect Discord"));
strcpy(id.target,"123456789012345678");strcpy(id.value,"1");
setupRoom(&id);assert(requested==7&&voice.access==1&&!*id.target);
assert(!savedAppId(&e)&&eq(e.message,"123456789012345678"));
strcpy(id.value,"2");setupRoom(&id);
assert(!*stored&&!*draft&&!hasCredential&&pipeHandle==-1&&voice.access==2);
assert(!savedAppId(&e)&&!*e.message);
hasCredential=1;strcpy(stored,"broken-value:private");
assert(!savedAppId(&e)&&!*e.message);
strcpy(id.target,"123456789012345678");strcpy(id.value,"1");mode=1;
setupRoom(&id);assert(voice.access==3&&!*id.target&&requested==8);
assert(!savedAppId(&e)&&eq(e.message,"123456789012345678"));
''')
