#include "storage.h"
extern int storage_format_device(const char*,unsigned long);
static int failed;
static void check(int ok,const char*m){if(!ok){write(2,m,strlen(m));write(2,"\n",1);failed=1;}}
static int allow_unmount;
int umount2(const char*path,int flags){check(!strcmp(path,SD_MOUNT)&&flags==0,"unsafe unmount requested");if(!allow_unmount)return -1;file_save(SD_MOUNTS_PATH,"",0);return 0;}
int main(void){mkdir(ROOT,0700);mkdir(RUNTIME,0700);const char*cid="0123456789abcdef0123456789abcdef";
file_save(SD_CID_PATH,cid,32);file_save(SD_PART_PATH,"1\n",2);file_save(SD_SIZE_PATH,"32768\n",6);file_save(SD_DEVICE,"fixture",7);
const char*mount=SD_DEVICE " " SD_MOUNT " exfat rw 0 0\n";file_save(SD_MOUNTS_PATH,mount,strlen(mount));
check(storage_format_device(cid,storage_mono())==9,"mounted device accepted");file_save(SD_MOUNTS_PATH,"",0);
check(storage_format_device("wrong",storage_mono())==2,"changed identity accepted");
const char*bad="#!/bin/sh\necho simulated-tool-error\nexit 7\n";file_save(SD_FORMATTER,bad,strlen(bad));chmod(SD_FORMATTER,0700);
check(storage_format_device(cid,storage_mono())==8,"tool failure accepted");char b[200];file_read(RUNTIME "/format-tool.exit",b,sizeof b);check(atoi(b)==7,"actual tool exit not recorded");file_read(RUNTIME "/format-tool.log",b,sizeof b);check(strstr(b,"simulated-tool-error")!=0,"diagnostic output lost");
const char*good="#!/bin/sh\necho simulated-tool-success\nexit 0\n";file_save(SD_FORMATTER,good,strlen(good));chmod(SD_FORMATTER,0700);
check(!storage_format_device(cid,storage_mono()),"successful tool rejected");file_read(RUNTIME "/format-tool.exit",b,sizeof b);check(atoi(b)==0,"stale tool exit retained");allow_unmount=1;file_save(SD_MOUNTS_PATH,mount,strlen(mount));check(!storage_format_device(cid,storage_mono()),"boot-mounted volume not safely released");check(!storage_device_mounted(),"mount left active before formatting");return failed;}
