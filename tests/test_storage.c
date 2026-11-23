#include "storage.h"
extern int storage_describe(char*,int),storage_request(const char*,const char*);
static int failed;
static void workflow_tests(void);
static void check(int ok,const char*msg){if(!ok){write(2,msg,strlen(msg));write(2,"\n",1);failed=1;}}
static void save(const char*p,const char*s){check(file_save(p,s,strlen(s)),"fixture write failed");}
static void clear_job(void){unlink(RUNTIME "/storage-state");unlink(RUNTIME "/storage-lock");unlink(RUNTIME "/storage-request");}
int main(void){mkdir(ROOT,0700);mkdir(RUNTIME,0700);mkdir(SD_MOUNT,0700);save(SD_CID_PATH,"0123456789abcdef0123456789abcdef\n");save(SD_PART_PATH,"1\n");save(SD_SIZE_PATH,"32768\n");save(SD_MOUNTS_PATH,SD_DEVICE " " SD_MOUNT " vfat rw 0 0\n");char cid[33],token[9],out[1000],b[100];long sectors;
check(storage_identity(cid,token,&sectors)&&sectors==32768,"valid identity rejected");check(storage_mount_matches(),"valid mount rejected");storage_describe(out,sizeof out);check(strstr(out,"\"supported\":true")!=0,"card missing from description");
check(storage_request("yes",token)==-1,"confirmation bypass");check(storage_request("FORMATTEREN","wrong")==-4,"card change not rejected");check(storage_request("FORMATTEREN",token)==-5,"missing heartbeat accepted");int n=snprintf(b,sizeof b,"MONO=%lu\n",storage_mono()-20);file_save(RUNTIME "/health",b,n);check(storage_request("FORMATTEREN",token)==-5,"stale heartbeat accepted");n=snprintf(b,sizeof b,"MONO=%lu\n",storage_mono());file_save(RUNTIME "/health",b,n);n=snprintf(b,sizeof b,"%d\n",getpid());file_save(RUNTIME "/camera.pid",b,n);
check(storage_request("FORMATTEREN",token)==1,"valid request rejected");check(storage_in_progress()&&storage_guard_paused(),"maintenance protection missing");check(storage_request("FORMATTEREN",token)==-2,"duplicate request accepted");file_read(RUNTIME "/storage-request",out,sizeof out);check(strstr(out,cid)!=0,"request lost identity");clear_job();
save(SD_MOUNTS_PATH,SD_DEVICE " /elsewhere vfat rw 0 0\n");check(!storage_mount_matches(),"wrong mount accepted");check(storage_request("FORMATTEREN",token)==-3,"unmounted card accepted");save(SD_MOUNTS_PATH,SD_DEVICE " " SD_MOUNT " vfat rw 0 0\n" SD_DEVICE " /elsewhere vfat rw 0 0\n");check(!storage_mount_matches(),"duplicate mount accepted");save(SD_MOUNTS_PATH,SD_DEVICE " " SD_MOUNT " ext4 rw 0 0\n");check(!storage_mount_matches(),"unknown filesystem accepted");save(SD_MOUNTS_PATH,SD_DEVICE " " SD_MOUNT " exfat rw 0 0\n");check(storage_mount_matches(),"exfat rejected");save(SD_PART_PATH,"2\n");check(!storage_identity(cid,token,&sectors),"wrong partition accepted");save(SD_PART_PATH,"1\n");save(SD_CID_PATH,"invalid\n");check(!storage_identity(cid,token,&sectors),"invalid CID accepted");
int a=storage_access_lock(0);check(a>=0,"read lock failed");int z=storage_access_lock(1);check(z<0,"formatter ignored active reader");if(z>=0)close(z);if(a>=0)close(a);z=storage_access_lock(1);check(z>=0,"exclusive lock unavailable after download");a=storage_access_lock(0);check(a<0,"reader ignored maintenance lock");if(a>=0)close(a);if(z>=0)close(z);
check(!storage_in_progress(),"cleared job still busy");workflow_tests();return failed;}

/* Native SDK calls are mocked: these tests can never format a real device. */
#include "../src/storage_internal.c"
static void*(*queued_worker)(void*);
static int format_called,record_stopped,record_started,format_succeeds=1,tool_fails,wrong_fs;
int pthread_create(pthread_t*t,const void*a,void*(*f)(void*),void*x){(void)t;(void)a;(void)x;queued_worker=f;return 0;}
int pthread_detach(pthread_t t){(void)t;return 0;}
unsigned int sleep(unsigned int n){(void)n;return 0;}
int usleep(unsigned int n){(void)n;return 0;}
int ht_record_alarm_stop(void){return 0;}
int ht_record_set_record_type(int n){(void)n;return 0;}
int ht_record_set_record_stream_channel(int n){(void)n;return 0;}
int ht_record_deinit(void){record_stopped++;return 0;}
int ht_record_init(void){record_started++;return 0;}
void ht_tuya_stream_storage_deinit(void){save(SD_MOUNTS_PATH,"");}
void ht_tuya_stream_storage_reinit(void){save(SD_MOUNTS_PATH,wrong_fs?SD_DEVICE " " SD_MOUNT " vfat rw 0 0\n":SD_DEVICE " " SD_MOUNT " exfat rw 0 0\n");}
int storage_format_device(const char*cid,unsigned long start){(void)cid;(void)start;format_called++;check(!storage_device_mounted(),"format while mounted");check(record_stopped>0,"format before recorder stopped");check(storage_busy(),"format without maintenance");if(tool_fails)return 8;if(format_succeeds){char path[200];snprintf(path,sizeof path,SD_MOUNT "/.camera-format-check-%d-%lu",getpid(),started);unlink(path);}return 0;}
static void prepare_workflow(void){clear_job();queued_worker=0;format_called=record_stopped=record_started=0;save(SD_CID_PATH,"0123456789abcdef0123456789abcdef\n");char cid[33],token[9];long size;check(storage_identity(cid,token,&size),"workflow identity");check(storage_request("FORMATTEREN",token)==1,"workflow request");storage_tick();check(storage_busy()&&queued_worker!=0,"worker not queued");save(RUNTIME "/storage-ack","1");}
static void workflow_tests(void){char state[400];prepare_workflow();queued_worker(0);check(format_called==1&&record_started==1&&!storage_busy(),"success did not resume recorder");file_read(RUNTIME "/storage-state",state,sizeof state);check(setting_int(state,"PHASE",0)==4,"successful format not verified");
tool_fails=1;prepare_workflow();queued_worker(0);file_read(RUNTIME "/storage-state",state,sizeof state);check(setting_int(state,"ERROR",0)==8&&record_started==1,"formatter exit status ignored");tool_fails=0;
wrong_fs=1;prepare_workflow();queued_worker(0);file_read(RUNTIME "/storage-state",state,sizeof state);check(setting_int(state,"ERROR",0)==10,"non-exfat success accepted");wrong_fs=0;
format_succeeds=0;prepare_workflow();queued_worker(0);file_read(RUNTIME "/storage-state",state,sizeof state);check(setting_int(state,"ERROR",0)==5&&record_started==1,"failed formatter falsely reported success");
prepare_workflow();int lock=storage_access_lock(0);queued_worker(0);check(!format_called&&!record_stopped&&!storage_busy(),"download did not prevent formatting");if(lock>=0)close(lock);
prepare_workflow();save(SD_CID_PATH,"1123456789abcdef0123456789abcdef\n");queued_worker(0);check(!format_called&&!record_stopped,"changed card was formatted");
prepare_workflow();char path[200];snprintf(path,sizeof path,SD_MOUNT "/open-file");int fd=open(path,1|64,0600);queued_worker(0);check(!format_called&&record_started==1,"open card handle not refused");if(fd>=0)close(fd);unlink(path);clear_job();}
