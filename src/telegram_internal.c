#include "storage.h"
/* TLS uses the existing camera application's mbedTLS implementation. */
typedef unsigned int size_t;
typedef unsigned long pthread_t;
extern int open(const char*,int,...),close(int),read(int,void*,size_t),write(int,const void*,size_t),unlink(const char*),rename(const char*,const char*),access(const char*,int),snprintf(char*,size_t,const char*,...);
extern size_t strlen(const char*);
extern long lseek(int,long,int);
extern int atoi(const char*);
extern int strncmp(const char*,const char*,size_t);
extern char *strstr(const char*,const char*),*strchr(const char*,int);
extern void *calloc(size_t,size_t),*malloc(size_t),free(void*),*memset(void*,int,size_t),*memcpy(void*,const void*,size_t);
extern int pthread_create(pthread_t*,const void*,void*(*)(void*),void*),pthread_detach(pthread_t);
extern unsigned int sleep(unsigned int);
extern long time(long*);
extern int socket(int,int,int),connect(int,const void*,unsigned int),setsockopt(int,int,int,const void*,unsigned int),send(int,const void*,size_t,int),recv(int,void*,size_t,int);
struct hostent {char *name;char **aliases;int family;int length;char **addresses;};
extern struct hostent *gethostbyname(const char*);
extern int glob(const char*,int,void*,void*),globfree(void*);
struct paths {size_t count;char **items;size_t offs; char reserved[256];};
extern void mbedtls_ssl_init(void*),mbedtls_ssl_config_init(void*),mbedtls_x509_crt_init(void*),mbedtls_entropy_init(void*),mbedtls_ctr_drbg_init(void*);
extern int mbedtls_ctr_drbg_seed(void*,int(*)(void*,unsigned char*,size_t),void*,const unsigned char*,size_t),mbedtls_entropy_func(void*,unsigned char*,size_t),mbedtls_ctr_drbg_random(void*,unsigned char*,size_t);
extern int mbedtls_ssl_config_defaults(void*,int,int,int),mbedtls_x509_crt_parse(void*,const unsigned char*,size_t),mbedtls_ssl_setup(void*,const void*),mbedtls_ssl_set_hostname(void*,const char*),mbedtls_ssl_handshake(void*),mbedtls_ssl_write(void*,const unsigned char*,size_t),mbedtls_ssl_read(void*,unsigned char*,size_t);
extern void mbedtls_ssl_conf_authmode(void*,int),mbedtls_ssl_conf_ca_chain(void*,void*,void*),mbedtls_ssl_conf_rng(void*,int(*)(void*,unsigned char*,size_t),void*),mbedtls_ssl_set_bio(void*,void*,int(*)(void*,const unsigned char*,size_t),int(*)(void*,unsigned char*,size_t),void*);
extern unsigned int mbedtls_ssl_get_verify_result(const void*);
extern void mbedtls_ssl_free(void*),mbedtls_ssl_config_free(void*),mbedtls_x509_crt_free(void*),mbedtls_entropy_free(void*),mbedtls_ctr_drbg_free(void*);
extern int pthread_mutex_init(void*,const void*),pthread_mutex_destroy(void*),pthread_mutex_lock(void*),pthread_mutex_unlock(void*);
extern void mbedtls_threading_set_alt(void(*)(void*),void(*)(void*),int(*)(void*),int(*)(void*));
static void mutex_init(void*m){void*p=calloc(1,64);if(p&&pthread_mutex_init(p,0)){free(p);p=0;}*(void**)m=p;}
static void mutex_free(void*m){void*p=*(void**)m;if(p){pthread_mutex_destroy(p);free(p);*(void**)m=0;}}
static int mutex_lock(void*m){return *(void**)m?pthread_mutex_lock(*(void**)m):-28;}
static int mutex_unlock(void*m){return *(void**)m?pthread_mutex_unlock(*(void**)m):-28;}
extern const char *camera_data_dir(void);
static void tlog(const char*s,int v){char b[180];char path[240];snprintf(path,sizeof path,"%s/telegram.log",camera_data_dir());int n=snprintf(b,sizeof b,"%ld %s %d\n",time(0),s,v),fd=open(path,1|64|1024,0600);if(fd>=0){if(lseek(fd,0,2)>128000){close(fd);char rotated[260];snprintf(rotated,sizeof rotated,"%s.1",path);rename(path,rotated);fd=open(path,1|64|1024,0600);}if(fd>=0){write(fd,b,n);close(fd);}}}
static unsigned char *filedata(const char*path,int max,int *size){int fd=open(path,0);if(fd<0)return 0;unsigned char *p=malloc(max+1);if(!p){close(fd);return 0;}int n=0,k;while(n<max&&(k=read(fd,p+n,max-n))>0)n+=k;unsigned char extra;if(read(fd,&extra,1)>0){free(p);close(fd);return 0;}close(fd);p[n]=0;*size=n;return p;}
static int setting(const char*s,const char*k,char*out,int max){int kl=strlen(k);for(const char*p=s;*p;){if(__builtin_strncmp(p,k,kl)==0&&p[kl]=='='){p+=kl+1;int n=0;while(*p&&*p!='\n'&&*p!='\r'){if(n>=max-1)return 0;out[n++]=*p++;}out[n]=0;return n;}p=strchr(p,'\n');if(!p)break;p++;}return 0;}
static int os_random(void*ignored,unsigned char*b,size_t n){(void)ignored;int fd=open("/dev/urandom",0);if(fd<0)return -1;size_t off=0;int k;while(off<n&&(k=read(fd,b+off,n-off))>0)off+=k;close(fd);return off==n?0:-1;}
static int bio_send(void*p,const unsigned char*b,size_t n){int r=send(*(int*)p,b,n,0);return r<0?-0x004e:r;}
static int bio_recv(void*p,unsigned char*b,size_t n){int r=recv(*(int*)p,b,n,0);return r<0?-0x004c:r;}
static int ssl_all(void*s,const void*p,int n){int k,off=0;while(off<n){k=mbedtls_ssl_write(s,(const unsigned char*)p+off,n-off);if(k<=0)return k;off+=k;}return 1;}
static int document_size(const char*json){const char*p=strstr(json,"\"document\":");if(!p)return -1;int depth=0,quoted=0,escape=0;for(;*p;p++){if(quoted){if(escape)escape=0;else if(*p=='\\')escape=1;else if(*p=='\"')quoted=0;continue;}if(*p=='{')depth++;else if(*p=='}'){if(--depth==0)break;}else if(*p=='\"'){if(depth==1&&!strncmp(p,"\"file_size\"",11)){const char*q=p+11;while(*q==' '||*q==':'||*q=='\r'||*q=='\n'||*q=='\t')q++;return atoi(q);}quoted=1;}}return -1;}
static int last_upload_error,last_http,retry_after;
static int encode_form(char*out,int cap,const char*s){static const char hex[]="0123456789ABCDEF";int n=0;for(;*s;s++){unsigned char c=*s;if(n+4>=cap)return -1;if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.')out[n++]=c;else{out[n++]='%';out[n++]=hex[c>>4];out[n++]=hex[c&15];}}out[n]=0;return n;}
static int upload(const char*photo,const char*token,const char*chat,const char*message){int ok=0,fd=-1,rc=-1,n=0,stage=1;last_http=0;retry_after=0;unsigned char *pem=0,*jpg=0;void *ssl=calloc(1,8192),*conf=calloc(1,8192),*ca=calloc(1,8192),*entropy=calloc(1,8192),*drbg=calloc(1,8192);if(!ssl||!conf||!ca||!entropy||!drbg)goto memory;
mbedtls_ssl_init(ssl);mbedtls_ssl_config_init(conf);mbedtls_x509_crt_init(ca);mbedtls_entropy_init(entropy);mbedtls_ctr_drbg_init(drbg);
pem=filedata("/etc/config/camera-manager/telegram-root-ca.pem",400000,&n);if(!pem)goto done;
rc=mbedtls_x509_crt_parse(ca,pem,n+1);free(pem);pem=0;if(rc<0)goto done;
stage=2;rc=mbedtls_ctr_drbg_seed(drbg,os_random,0,(const unsigned char*)"lsc-events",10);if(rc)goto done;
stage=3;rc=mbedtls_ssl_config_defaults(conf,0,0,0);if(rc)goto done;
mbedtls_ssl_conf_authmode(conf,2);mbedtls_ssl_conf_ca_chain(conf,ca,0);mbedtls_ssl_conf_rng(conf,mbedtls_ctr_drbg_random,drbg);
stage=4;rc=mbedtls_ssl_setup(ssl,conf);if(rc)goto done;stage=5;rc=mbedtls_ssl_set_hostname(ssl,"api.telegram.org");if(rc)goto done;
stage=6;struct hostent*h=gethostbyname("api.telegram.org");if(!h||h->family!=2||h->length!=4){rc=-1001;goto done;}
struct {unsigned short family,port;unsigned char addr[4],pad[8];}sa;memset(&sa,0,sizeof sa);sa.family=2;sa.port=0xbb01;memcpy(sa.addr,h->addresses[0],4);
fd=socket(2,1,0);if(fd<0)goto done;long tv[2]={15,0};setsockopt(fd,1,20,tv,sizeof tv);setsockopt(fd,1,21,tv,sizeof tv);
stage=7;rc=connect(fd,&sa,sizeof sa);if(rc)goto done;mbedtls_ssl_set_bio(ssl,&fd,bio_send,bio_recv,0);stage=8;rc=mbedtls_ssl_handshake(ssl);if(rc)goto done;if(mbedtls_ssl_get_verify_result(ssl)){rc=-1002;goto done;}
stage=9;
if(message){char encoded[2200],body[2400],head[650];if(encode_form(encoded,sizeof encoded,message)<0){rc=-1003;goto done;}int n=snprintf(body,sizeof body,"chat_id=%s&text=%s",chat,encoded);int q=snprintf(head,sizeof head,"POST /bot%s/sendMessage HTTP/1.1\r\nHost: api.telegram.org\r\nConnection: close\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: %d\r\n\r\n",token,n);if(ssl_all(ssl,head,q)<=0||ssl_all(ssl,body,n)<=0){rc=-1004;goto done;}}
else{
stage=9;jpg=filedata(photo,4*1024*1024,&n);if(!jpg||n<4||jpg[0]!=255||jpg[1]!=216){rc=-1003;goto done;}
const char*name=photo;for(const char*p=photo;*p;p++)if(*p=='/')name=p+1;
char part[1000],tail[80],head[600];int a=snprintf(part,sizeof part,"--LSCEventBoundary\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n%s\r\n--LSCEventBoundary\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\nBewegingsfoto - origineel camerabestand\r\n--LSCEventBoundary\r\nContent-Disposition: form-data; name=\"disable_content_type_detection\"\r\n\r\ntrue\r\n--LSCEventBoundary\r\nContent-Disposition: form-data; name=\"document\"; filename=\"beweging-%s\"\r\nContent-Type: image/jpeg\r\n\r\n",chat,name);int z=snprintf(tail,sizeof tail,"\r\n--LSCEventBoundary--\r\n");int q=snprintf(head,sizeof head,"POST /bot%s/sendDocument HTTP/1.1\r\nHost: api.telegram.org\r\nConnection: close\r\nContent-Type: multipart/form-data; boundary=LSCEventBoundary\r\nContent-Length: %d\r\n\r\n",token,a+n+z);
if(ssl_all(ssl,head,q)<=0||ssl_all(ssl,part,a)<=0||ssl_all(ssl,jpg,n)<=0||ssl_all(ssl,tail,z)<=0){rc=-1004;goto done;}
}
char response[8192];int off=0,k;while(off<(int)sizeof response-1&&(k=mbedtls_ssl_read(ssl,(unsigned char*)response+off,sizeof response-1-off))>0)off+=k;response[off]=0;const char*http=strchr(response,' ');last_http=http?atoi(http+1):0;const char*retry=strstr(response,"\"retry_after\":");if(retry){retry_after=atoi(retry+14);if(retry_after<1)retry_after=30;if(retry_after>3600)retry_after=3600;}ok=(last_http==200&&strstr(response,"\"ok\":true")&&(message?strstr(response,"\"message_id\":")!=0:document_size(response)==n))?1:0;if(ok&&!message)tlog("original JPEG bytes accepted",n);rc=ok?0:-1005;
done:if(fd>=0)close(fd);free(pem);free(jpg);mbedtls_ssl_free(ssl);mbedtls_ssl_config_free(conf);mbedtls_x509_crt_free(ca);mbedtls_entropy_free(entropy);mbedtls_ctr_drbg_free(drbg);
memory:free(ssl);free(conf);free(ca);free(entropy);free(drbg);if(!ok)tlog("failure stage",stage);last_upload_error=rc;tlog(ok?(message?"alert delivered":"photo delivered"):"delivery failed",rc);return ok;}
static void prune_snapshots(void){char pattern[240];snprintf(pattern,sizeof pattern,"%s/snapshots/*.jpg",camera_data_dir());size_t keep=!strncmp(camera_data_dir(),"/mnt/",5)?500:10;struct paths p;memset(&p,0,sizeof p);if(glob(pattern,0,0,&p)==0&&p.count>keep){for(size_t i=0;i<p.count-keep;i++){char pending[280];snprintf(pending,sizeof pending,"%s.pending",p.items[i]);unlink(pending);unlink(p.items[i]);}}globfree(&p);}
extern int fsync(int);
extern int clock_gettime(int,void*);
static unsigned long sender_mono(void){long ts[2];if(clock_gettime(1,ts))return 0;return ts[0];}
static int progress_save(const char*path,const char*b,int n){char tmp[260];snprintf(tmp,sizeof tmp,"%s.tmp.sender",path);int f=open(tmp,1|64|512,0600);if(f<0)return 0;int r=write(f,b,n)==n;close(f);if(r&&!rename(tmp,path))return 1;unlink(tmp);return 0;}
static long last_ok;static unsigned long failure_since;static int fail_error,configured,pending_photos,pending_alerts;static long oldest_pending;
static void progress(void){char b[400];int n=snprintf(b,sizeof b,"MONO=%lu\nLAST_OK=%ld\nFAILURE_SINCE_MONO=%lu\nLAST_ERROR=%d\nCONFIGURED=%d\nPENDING_PHOTOS=%d\nPENDING_ALERTS=%d\nOLDEST_PENDING=%ld\n",sender_mono(),last_ok,failure_since,fail_error,configured,pending_photos,pending_alerts,oldest_pending);progress_save("/tmp/camera-manager/telegram-health",b,n);}
static void count_pending(void){char pat[260];snprintf(pat,sizeof pat,"%s/snapshots/*.pending",camera_data_dir());struct paths p;memset(&p,0,sizeof p);pending_photos=0;oldest_pending=0;if(!glob(pat,0,0,&p)){pending_photos=p.count;for(size_t i=0;i<p.count;i++){const char*base=p.items[i];for(const char*q=base;*q;q++)if(*q=='/')base=q+1;long id=0;for(const char*q=base;*q>='0'&&*q<='9';q++)id=id*10+*q-'0';if(id>1700000000&&(!oldest_pending||id<oldest_pending))oldest_pending=id;}}globfree(&p);memset(&p,0,sizeof p);pending_alerts=glob("/etc/config/camera-manager/alerts/*.txt",0,0,&p)?0:p.count;globfree(&p);}
static void *sender(void*arg){(void)arg;sleep(35);mbedtls_threading_set_alt(mutex_init,mutex_free,mutex_lock,mutex_unlock);unsigned int cycles=30;int failures=0;unlink(RUNTIME "/telegram-busy");for(;;){if(storage_in_progress()){progress();sleep(2);continue;}char busy[40];int bn=snprintf(busy,sizeof busy,"%d\n",getpid());if(!file_save(RUNTIME "/telegram-busy",busy,bn)){progress();sleep(2);continue;}if(storage_in_progress()){unlink(RUNTIME "/telegram-busy");progress();sleep(2);continue;}count_pending();progress();if(++cycles>=30){prune_snapshots();cycles=0;}int n,delay=2,failed=0,attempted=0;char enabled[512];unsigned char *cfg=filedata("/etc/config/camera-manager/settings.conf",500,&n);int send_enabled=1;if(cfg){if(setting((char*)cfg,"TELEGRAM",enabled,sizeof enabled))send_enabled=enabled[0]!='0';free(cfg);}char token[240],chat[80];unsigned char*c=filedata("/etc/config/camera-manager/telegram.conf",1024,&n);configured=c&&setting((char*)c,"BOT_TOKEN",token,sizeof token)&&setting((char*)c,"CHAT_ID",chat,sizeof chat);if(configured){for(char*p=token;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p==':'||*p=='_'||*p=='-'))configured=0;for(char*p=chat;*p;p++)if(!((*p>='0'&&*p<='9')||*p=='-'))configured=0;}
if(configured){struct paths alerts;memset(&alerts,0,sizeof alerts);if(!glob("/etc/config/camera-manager/alerts/*.txt",0,0,&alerts)&&alerts.count){unsigned char*text=filedata(alerts.items[0],600,&n);if(text&&n>0){attempted=1;progress();if(upload(0,token,chat,(char*)text)){unlink(alerts.items[0]);last_ok=time(0);}else failed=1;}else{failed=1;last_upload_error=-1006;}free(text);}globfree(&alerts);
if(!failed&&send_enabled){char pattern[240];snprintf(pattern,sizeof pattern,"%s/snapshots/*.pending",camera_data_dir());struct paths paths;memset(&paths,0,sizeof paths);if(!glob(pattern,0,0,&paths)&&paths.count){char photo[256];int len=strlen(paths.items[0]);if(len>=9&&len<=250){memcpy(photo,paths.items[0],len-8);photo[len-8]=0;attempted=1;progress();if(upload(photo,token,chat,0)){unlink(paths.items[0]);last_ok=time(0);}else failed=1;}}globfree(&paths);}}
free(c);unlink(RUNTIME "/telegram-busy");if(failed){if(!failure_since)failure_since=sender_mono();fail_error=last_upload_error;if(failures<4)failures++;delay=15*(1<<failures);if(delay>300)delay=300;if(retry_after>delay)delay=retry_after;}else if(attempted){failures=0;failure_since=0;fail_error=0;}progress();for(int i=0;i<delay;i+=2){sleep(2);if(i%10==0&&!storage_in_progress()){int lock=storage_access_lock(0);if(lock>=0){if(!storage_in_progress())count_pending();close(lock);}}progress();}}
return 0;}
void start_telegram_sender(void){pthread_t t;if(pthread_create(&t,0,sender,0)==0)pthread_detach(t);}
