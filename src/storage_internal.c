#include "storage.h"
typedef unsigned long pthread_t;
extern int pthread_create(pthread_t*,const void*,void*(*)(void*),void*),pthread_detach(pthread_t);
extern int ht_record_alarm_stop(void),ht_record_set_record_type(int),ht_record_set_record_stream_channel(int),ht_record_deinit(void),ht_record_init(void);
extern void IPC_APP_format_sd_card(void);
extern int IPC_APP_get_sd_format_status(void);
static volatile int formatting;
static unsigned long started;
static int access_fd=-1;
static char expected_cid[33];
int storage_busy(void){return formatting;}
static int same_card(void){char cid[33],token[9];long size;return storage_identity(cid,token,&size)&&!strcmp(cid,expected_cid);}
static int card_handles(void){struct pathlist paths;memset(&paths,0,sizeof paths);int found=0;const char*patterns[]={"/proc/[0-9]*/fd/*","/proc/[0-9]*/cwd","/proc/[0-9]*/root"};for(int i=0;i<3&&!found;i++){memset(&paths,0,sizeof paths);if(!glob(patterns[i],0,0,&paths))for(size_t j=0;j<paths.count;j++){char target[512];int n=readlink(paths.items[j],target,sizeof target-1);if(n<0)continue;target[n]=0;if(!strcmp(target,SD_MOUNT)||!strncmp(target,SD_MOUNT "/",strlen(SD_MOUNT)+1)||!strncmp(target,"/tmp/sd/",8)){found=1;break;}}globfree(&paths);}return found;}
static void finish(int success,int error){if(access_fd>=0){close(access_fd);access_fd=-1;}storage_state(success?4:5,0,success?100:0,error,started,getpid());formatting=0;unlink(RUNTIME "/storage-ack");unlink(RUNTIME "/storage-lock");}
static void *format_card(void*unused){(void)unused;int stopped=0,error=0;char canary[160];snprintf(canary,sizeof canary,SD_MOUNT "/.camera-format-check-%d-%lu",getpid(),started);for(int i=0;i<100&&access(RUNTIME "/storage-ack",0);i++)usleep(100000);if(access(RUNTIME "/storage-ack",0)){finish(0,3);return 0;}for(int i=0;i<400&&!access(RUNTIME "/telegram-busy",0);i++)usleep(100000);if(!access(RUNTIME "/telegram-busy",0)){finish(0,3);return 0;}if(!same_card()||!storage_mount_matches()){finish(0,2);return 0;}
access_fd=storage_access_lock(1);if(access_fd<0){finish(0,3);return 0;}ht_record_alarm_stop();ht_record_set_record_type(0);ht_record_set_record_stream_channel(2);if(ht_record_deinit()){finish(0,3);return 0;}stopped=1;
/* All SDK recording handles are closed before using the vendor format sequence. */
for(int i=0;i<30&&card_handles();i++)usleep(100000);if(card_handles()){error=3;goto restore;}if(!file_save(canary,"format verification",19)){error=5;goto restore;}if(!same_card()||!storage_mount_matches()){error=2;goto restore;}storage_state(2,1,0,0,started,getpid());IPC_APP_format_sd_card();
for(int i=0;i<180;i++){sleep(1);int progress=IPC_APP_get_sd_format_status();if(progress<0||progress>100)progress=0;storage_state(2,1,progress,0,started,getpid());if(progress==100)goto verify;}
/* Do not restart recording over an uncompleted native formatting operation. */
storage_state(2,1,IPC_APP_get_sd_format_status(),4,started,getpid());while(IPC_APP_get_sd_format_status()!=100)sleep(2);
verify:storage_state(3,1,100,0,started,getpid());for(int i=0;i<15&&!storage_mount_matches();i++)sleep(1);if(!same_card()||!storage_mount_matches()||!access(canary,0)){error=5;goto restore;}mkdir(SD_MOUNT "/camera-project",0700);mkdir(SD_MOUNT "/camera-project/snapshots",0700);if(!file_save(SD_MOUNT "/camera-project/.format-check","ok",2)){error=5;goto restore;}unlink(SD_MOUNT "/camera-project/.format-check");
restore:unlink(canary);if(stopped&&ht_record_init())error=6;finish(!error,error);return 0;}
void storage_tick(void){static int initialized;if(!initialized){initialized=1;char b[400];file_read(RUNTIME "/storage-state",b,sizeof b);if(setting_int(b,"BUSY",0)&&setting_int(b,"PID",0)!=getpid()){started=storage_mono();storage_state(5,0,0,7,started,getpid());unlink(RUNTIME "/storage-request");unlink(RUNTIME "/storage-lock");unlink(RUNTIME "/telegram-busy");}}
if(formatting||access(RUNTIME "/storage-request",0))return;char b[160],cid[40];file_read(RUNTIME "/storage-request",b,sizeof b);unlink(RUNTIME "/storage-request");if(!value_get(b,"CID",cid,sizeof cid)||strlen(cid)!=32){started=storage_mono();finish(0,2);return;}strcpy(expected_cid,cid);started=setting_int(b,"START",0);if(!started||storage_mono()-started>30){finish(0,7);return;}formatting=1;pthread_t thread;if(pthread_create(&thread,0,format_card,0)){finish(0,3);return;}pthread_detach(thread);}
