#ifndef CAMERA_STORAGE_H
#define CAMERA_STORAGE_H
#include "platform.h"
#ifndef SD_DEVICE
#define SD_DEVICE "/dev/mmcblk0p1"
#endif
#ifndef SD_MOUNT
#define SD_MOUNT "/mnt"
#endif
#ifndef SD_CID_PATH
#define SD_CID_PATH "/sys/class/block/mmcblk0/device/cid"
#endif
#ifndef SD_SIZE_PATH
#define SD_SIZE_PATH "/sys/class/block/mmcblk0p1/size"
#endif
#ifndef SD_PART_PATH
#define SD_PART_PATH "/sys/class/block/mmcblk0p1/partition"
#endif
#ifndef SD_MOUNTS_PATH
#define SD_MOUNTS_PATH "/proc/mounts"
#endif
extern int flock(int,int);
extern int readlink(const char*,char*,size_t);
static unsigned long storage_mono(void){char b[80];file_read("/proc/uptime",b,sizeof b);return strtol(b,0,10);}
static int storage_identity(char*cid,char*token,long*sectors){char b[100];int n=file_read(SD_CID_PATH,b,sizeof b);if(n<32)return 0;unsigned int hash=2166136261u;for(int i=0;i<32;i++){if(!((b[i]>='0'&&b[i]<='9')||(b[i]>='a'&&b[i]<='f')||(b[i]>='A'&&b[i]<='F')))return 0;cid[i]=b[i];hash=(hash^(unsigned char)b[i])*16777619u;}cid[32]=0;file_read(SD_PART_PATH,b,sizeof b);if(strcmp(b,"1\n")&&strcmp(b,"1"))return 0;file_read(SD_SIZE_PATH,b,sizeof b);long size=strtol(b,0,10);if(size<2048||size>2000000000L)return 0;hash=(hash^(unsigned int)size)*16777619u;snprintf(token,9,"%08x",hash);*sectors=size;return 1;}
static int storage_mount_matches(void){char b[16000];if(file_read(SD_MOUNTS_PATH,b,sizeof b)<0)return 0;int count=0;const char*p=b;while(*p){const char*end=strchr(p,'\n');if(!end)end=p+strlen(p);if(!strncmp(p,SD_DEVICE " ",strlen(SD_DEVICE)+1)){const char*q=p+strlen(SD_DEVICE)+1;if((!strncmp(q,SD_MOUNT " vfat ",strlen(SD_MOUNT)+6)||!strncmp(q,SD_MOUNT " exfat ",strlen(SD_MOUNT)+7))&&end>q)count++;else return 0;}if(!*end)break;p=end+1;}return count==1;}
static int storage_device_mounted(void){char b[16000];int n=file_read(SD_MOUNTS_PATH,b,sizeof b);if(n<0||n>=(int)sizeof b-1)return 1;for(const char*p=b;*p;){if(!strncmp(p,SD_DEVICE " ",strlen(SD_DEVICE)+1))return 1;const char*q=strchr(p,'\n');if(!q)break;p=q+1;}return 0;}
static int storage_is_exfat(void){char b[16000];if(!storage_mount_matches()||file_read(SD_MOUNTS_PATH,b,sizeof b)<0)return 0;return strstr(b,SD_DEVICE " " SD_MOUNT " exfat ")!=0;}
static int storage_in_progress(void){char b[400];if(file_read(RUNTIME "/storage-state",b,sizeof b)<0||!setting_int(b,"BUSY",0))return 0;int pid=setting_int(b,"PID",0);return pid>1&&!kill(pid,0);}
static int storage_guard_paused(void){char b[400];if(!storage_in_progress())return 0;file_read(RUNTIME "/storage-state",b,sizeof b);unsigned long end=setting_int(b,"GUARD_UNTIL",0),now=storage_mono();return end>=now&&end-now<=180;}
static int storage_state(int phase,int busy,int progress,int error,unsigned long started,int pid){char b[400];int n=snprintf(b,sizeof b,"PHASE=%d\nBUSY=%d\nPROGRESS=%d\nERROR=%d\nSTART=%lu\nGUARD_UNTIL=%lu\nPID=%d\n",phase,busy,progress,error,started,started+180,pid);return file_save(RUNTIME "/storage-state",b,n);}
static int storage_access_lock(int exclusive){int fd=open(RUNTIME "/storage-access.lock",2|64,0600);if(fd<0)return -1;if(flock(fd,(exclusive?2:1)|4)){close(fd);return -1;}return fd;}
static const char*storage_message(int phase,int error){if(error==1)return "Geen geschikte SD-kaart gevonden.";if(error==2)return "De SD-kaart is gewijzigd. Vernieuw de pagina.";if(error==3)return "De kaart is nog in gebruik. Stop downloads en probeer opnieuw.";if(error==4)return "Formatteren is niet voltooid. Laat de camera aan en controleer de kaart.";if(error==5)return "De kaart kon na formatteren niet worden gecontroleerd.";if(error==6)return "De opnamefunctie kon niet opnieuw starten.";if(error==8)return "Formatteren is mislukt. De foutdetails zijn op de camera bewaard.";if(error==9)return "De SD-kaart kon niet veilig worden vrijgegeven.";if(error==10)return "De kaart is na formatteren niet als exFAT beschikbaar.";if(error==7)return "Onderhoud is onderbroken door een herstart.";if(phase==1)return "Opnamen en verzendingen worden afgesloten…";if(phase==2)return "SD-kaart wordt geformatteerd. Laat de camera aan.";if(phase==3)return "SD-kaart wordt gecontroleerd…";if(phase==4)return "SD-kaart is geformatteerd als exFAT. Opnemen wordt hervat.";return "Gereed.";}
#endif
