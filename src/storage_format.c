#include "storage.h"
#ifndef SD_FORMATTER
#define SD_FORMATTER "/usr/sbin/mkfs.exfat"
#endif
extern int umount2(const char*,int);
/* Called only after SDK storage shutdown. Never format a mounted/busy device. */
int storage_format_device(const char*expected,unsigned long started){
    char cid[33],token[9];long sectors;
    if(!storage_identity(cid,token,&sectors)||strcmp(cid,expected))return 2;
    /* With cloud storage disabled, the vendor detector can be uninitialized.
       Its deinit is then a no-op even though boot mounted the SD volume. */
    int explicit_unmount=storage_device_mounted();
    if(explicit_unmount&&(!storage_mount_matches()||umount2(SD_MOUNT,0)))return 9;
    file_save(RUNTIME "/format-preflight",explicit_unmount?"EXPLICIT_UNMOUNT=1\n":"EXPLICIT_UNMOUNT=0\n",19);
    if(storage_device_mounted())return 9;
    int probe=-1;
    for(int i=0;i<30;i++){
        if(storage_device_mounted())return 9;
        probe=open(SD_DEVICE,2|128); /* O_RDWR | O_EXCL: wait for lazy unmount release. */
        if(probe>=0)break;
        usleep(100000);
    }
    if(probe<0)return 9;
    close(probe);
    if(!storage_identity(cid,token,&sectors)||strcmp(cid,expected))return 2;
    if(storage_device_mounted())return 9;
    unlink(RUNTIME "/format-tool.exit");
    int pid=fork();
    if(pid<0)return 8;
    if(!pid){
        int null=open("/dev/null",0);if(null>=0){dup2(null,0);if(null>2)close(null);}
        for(int fd=3;fd<1024;fd++)close(fd);
        /* Fixed paths only. The shell records the actual tool status even if
           the vendor SIGCHLD handler reaps this helper before our waitpid. */
        char*args[]={"/bin/sh","-c",
            SD_FORMATTER " -v " SD_DEVICE " > " RUNTIME "/format-tool.log 2>&1; "
            "rc=$?; echo $rc > " RUNTIME "/format-tool.exit; exit $rc",0};
        execv(args[0],args);_exit(127);
    }
    for(;;){
        char result[30];
        if(file_read(RUNTIME "/format-tool.exit",result,sizeof result)>0&&strchr(result,'\n')){
            waitpid(pid,0,1);return atoi(result)==0?0:8;
        }
        int status=0,reaped=waitpid(pid,&status,1);
        if(reaped==pid||(reaped<0&&kill(pid,0))){
            /* The exit marker may have appeared between our read and waitpid. */
            if(file_read(RUNTIME "/format-tool.exit",result,sizeof result)>0&&strchr(result,'\n'))return atoi(result)==0?0:8;
            return 8;
        }
        if(storage_mono()-started>180)storage_state(2,1,25,4,started,getpid());
        sleep(1);
    }
}
