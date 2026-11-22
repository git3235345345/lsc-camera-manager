#ifndef CAMERA_PLATFORM_H
#define CAMERA_PLATFORM_H
typedef __builtin_va_list va_list;
#ifdef CAMERA_HOST_TEST
#include <stddef.h>
#else
typedef unsigned int size_t;
#endif
typedef long ssize_t;
typedef long time_t;
#ifndef ROOT
#define ROOT "/etc/config/camera-manager"
#endif
#ifndef RUNTIME
#define RUNTIME "/tmp/camera-manager"
#endif
extern int open(const char*,int,...),close(int),read(int,void*,size_t),write(int,const void*,size_t),unlink(const char*),rename(const char*,const char*),mkdir(const char*,unsigned int),access(const char*,int),chmod(const char*,unsigned int),fsync(int),ftruncate(int,long);
extern void *localtime(const long*);
extern size_t strftime(char*,size_t,const char*,const void*);
extern long lseek(int,long,int),time(long*);
extern void *malloc(size_t),*calloc(size_t,size_t),free(void*),*memset(void*,int,size_t),*memcpy(void*,const void*,size_t);
extern char *strstr(const char*,const char*),*strchr(const char*,int),*strrchr(const char*,int),*strcpy(char*,const char*),*strncpy(char*,const char*,size_t);
extern size_t strlen(const char*);
extern int memcmp(const void*,const void*,size_t);
extern int strcmp(const char*,const char*),strncmp(const char*,const char*,size_t),strcasecmp(const char*,const char*),strncasecmp(const char*,const char*,size_t),snprintf(char*,size_t,const char*,...),vsnprintf(char*,size_t,const char*,va_list),atoi(const char*);
extern long strtol(const char*,char**,int);
extern int socket(int,int,int),bind(int,const void*,unsigned int),listen(int,int),accept(int,void*,unsigned int*),setsockopt(int,int,int,const void*,unsigned int),send(int,const void*,size_t,int),recv(int,void*,size_t,int),select(int,void*,void*,void*,void*),connect(int,const void*,unsigned int),shutdown(int,int);
extern int fork(void),waitpid(int,int*,int),execv(const char*,char*const[]),pipe(int*),dup2(int,int),getpid(void),kill(int,int),setsid(void);
extern unsigned int sleep(unsigned int);
extern int usleep(unsigned int),statfs(const char*,void*);
extern void _exit(int);
extern unsigned long inet_addr(const char*);
extern char *inet_ntoa(unsigned int);
extern int glob(const char*,int,void*,void*),globfree(void*);
struct pathlist {size_t count;char **items;size_t offs;char padding[256];};
struct sockaddr_in {unsigned short family,port;unsigned int addr;unsigned char zero[8];};
static unsigned short net16(unsigned short x){return (x<<8)|(x>>8);}
static int putall(int fd,const void*p,int n){int o=0,k;while(o<n&&(k=write(fd,(const char*)p+o,n-o))>0)o+=k;return o==n;}
static int file_read(const char*path,char*b,int cap){int fd=open(path,0);if(fd<0){if(cap)b[0]=0;return -1;}int o=0,k;while(o<cap-1&&(k=read(fd,b+o,cap-1-o))>0)o+=k;close(fd);b[o]=0;return o;}
static int file_save(const char*path,const char*b,int n){char tmp[300];snprintf(tmp,sizeof tmp,"%s.tmp.%d",path,getpid());int fd=open(tmp,1|64|128,0600);if(fd<0)return 0;int ok=putall(fd,b,n);if(fsync(fd))ok=0;if(close(fd))ok=0;if(ok&&rename(tmp,path)==0)return 1;unlink(tmp);return 0;}
static int value_get(const char*s,const char*key,char*b,int cap){int k=strlen(key);for(const char*p=s;*p;){if(!strncmp(p,key,k)&&p[k]=='='){p+=k+1;int n=0;while(*p&&*p!='\r'&&*p!='\n'){if(n>=cap-1)return 0;b[n++]=*p++;}b[n]=0;return 1;}p=strchr(p,'\n');if(!p)break;p++;}if(cap)b[0]=0;return 0;}
static int setting_int(const char*s,const char*key,int fallback){char b[40];if(!value_get(s,key,b,sizeof b))return fallback;return atoi(b);}
static int sd_present(void){char b[12000];if(file_read("/proc/mounts",b,sizeof b)<0)return 0;return strstr(b," /mnt vfat ")||strstr(b," /mnt exfat ")||strstr(b," /mnt ext4 ");}
#endif
