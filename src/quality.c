#include "storage.h"
#ifndef VIDEO_HW_CONFIG
#define VIDEO_HW_CONFIG "/etc/config/_ht_hw_settings.ini"
#endif
/* Verified AV130 SDK ABI: nine 32-bit FPS/exposure/gain profile words. */
extern int ak_vpss_get_fps_level(int,int*),ak_vpss_set_fps_level(int,const int*);
extern int ak_vpss_change_sensor_fps(int,int),ak_vpss_get_sensor_fps(int,int*);
static struct {int initialized,target,applied,error;unsigned long last;} quality;
/* Vendor INI fields allow spaces around '=' and inline comments. */
static int ini_int(const char*text,const char*key,int fallback){
    int found=0,result=fallback;size_t len=strlen(key);
    for(const char*line=text;line&&*line;){
        const char*next=strchr(line,'\n');if(next)next++;
        const char*p=line;while(*p==' '||*p=='\t')p++;
        if(!strncmp(p,key,len)){
            p+=len;while(*p==' '||*p=='\t')p++;
            if(*p=='='){
                p++;char*end;long n=strtol(p,&end,10);
                if(end==p||n<0||n>1000000)return fallback;
                while(*end==' '||*end=='\t'||*end=='\r')end++;
                if(*end&&*end!='\n'&&*end!=';'&&*end!='#')return fallback;
                if(found++)return fallback;result=(int)n;
            }
        }
        line=next;
    }
    return found?result:fallback;
}
static int main_requests_25(void){
    char b[8192];if(file_read(VIDEO_HW_CONFIG,b,sizeof b)<=0)return 0;
    char*p=strstr(b,"[main_video_0]");if(!p)return 0;p=strchr(p,'\n');if(!p)return 0;
    char*end=strstr(p,"\n[");if(end)*end=0;
    return ini_int(p,"width",0)==1920&&ini_int(p,"height",0)==1080&&
        ini_int(p,"fps",0)==25&&ini_int(p,"enc_out_type",-1)==0&&
        ini_int(p,"bind_flag",0)==1&&ini_int(p,"max_kbps",0)<=4000&&
        ini_int(p,"max_kbps",0)>=256;
}
void quality_tick(void){
    unsigned long now=storage_mono();if(quality.initialized&&now-quality.last<2)return;
    quality.last=now;
    if(!quality.initialized){
        quality.initialized=1;char config[120];file_read(ROOT "/quality.conf",config,sizeof config);
        quality.target=setting_int(config,"MAX_FPS",0);
        if(quality.target){
            char guard[100];file_read(RUNTIME "/buffer-patch",guard,sizeof guard);
            if(quality.target!=25||strcmp(guard,"4194304\n")||!main_requests_25())quality.error=1;
            else{
                int old[9]={0},next[9],previous=0;
                if(ak_vpss_get_fps_level(0,old)||ak_vpss_get_sensor_fps(0,&previous))quality.error=2;
                else if(old[0]!=15||old[6]!=15||old[3]||old[4]||old[5]||previous!=15)quality.error=1;
                else{
                    memcpy(next,old,sizeof next);next[0]=25;
                    if(ak_vpss_set_fps_level(0,next)||ak_vpss_change_sensor_fps(0,25)){
                        ak_vpss_set_fps_level(0,old);ak_vpss_change_sensor_fps(0,previous);quality.error=2;
                    }else quality.applied=1;
                }
            }
        }
    }
    int fps=-1;if(ak_vpss_get_sensor_fps(0,&fps))fps=-1;
    char out[200];int n=snprintf(out,sizeof out,"MONO=%lu\nTARGET=%d\nAPPLIED=%d\nERROR=%d\nSENSOR_FPS=%d\n",now,quality.target,quality.applied,quality.error,fps);
    file_save(RUNTIME "/quality-health",out,n);
}
