#include "../src/quality.c"
static int failed,sets,changes,current=15,fail_get,fail_set,fail_change;
static int profile[9]={15,2284,8,0,0,0,15,2284,8};
static void check(int ok,const char*m){if(!ok){write(2,m,strlen(m));write(2,"\n",1);failed=1;}}
int ak_vpss_get_fps_level(int dev,int*out){check(dev==0,"wrong sensor");if(fail_get)return -1;memcpy(out,profile,sizeof profile);return 0;}
int ak_vpss_get_sensor_fps(int dev,int*out){(void)dev;*out=current;return 0;}
int ak_vpss_set_fps_level(int dev,const int*in){(void)dev;sets++;if(fail_set&&in[0]==25)return -1;memcpy(profile,in,sizeof profile);return 0;}
int ak_vpss_change_sensor_fps(int dev,int fps){(void)dev;changes++;if(fail_change&&fps==25)return -1;current=fps;return 0;}
static void reset(void){memset(&quality,0,sizeof quality);int orig[9]={15,2284,8,0,0,0,15,2284,8};memcpy(profile,orig,sizeof orig);sets=changes=fail_get=fail_set=fail_change=0;current=15;file_save(ROOT "/quality.conf","MAX_FPS=25\n",11);file_save(RUNTIME "/buffer-patch","4194304\n",8);const char*ini="[main_video_0]\nwidth = 1920\nheight = 1080\nfps = 25 ; main FPS\nenc_out_type = 0\n\tbind_flag = 1\nmax_kbps = 4000\n[main_video_1]\nfps=15\n";file_save(VIDEO_HW_CONFIG,ini,strlen(ini));}
int main(void){check(ini_int("fps=25\nfps = 15\n","fps",-1)==-1,"duplicate INI accepted");check(ini_int(" fps = 25 ; comment\n","fps",-1)==25,"vendor INI spacing/comment rejected");mkdir(ROOT,0700);mkdir(RUNTIME,0700);reset();unlink(ROOT "/quality.conf");quality_tick();check(!sets&&!changes,"optional control changed disabled camera");
reset();quality_tick();check(quality.applied&&current==25&&!quality.error,"valid profile not applied");check(profile[0]==25&&profile[6]==15&&profile[1]==2284&&profile[2]==8&&profile[7]==2284&&profile[8]==8,"exposure/gain or low-FPS profile altered");current=15;quality.last=0;quality_tick();check(sets==1&&changes==1,"automatic low-light FPS fought by override");
reset();file_save(RUNTIME "/buffer-patch","unsupported",11);quality_tick();check(!sets&&quality.error,"unsupported executable accepted");
reset();file_save(VIDEO_HW_CONFIG,"[main_video_0]\nfps=15\n",22);quality_tick();check(!sets&&quality.error,"mismatched encoder accepted");
reset();profile[6]=10;quality_tick();check(!sets&&quality.error,"unknown sensor profile accepted");
reset();fail_get=1;quality_tick();check(!sets&&quality.error,"failed SDK read accepted");
reset();fail_set=1;quality_tick();check(!quality.applied&&quality.error&&profile[0]==15&&current==15,"failed setter not restored");
reset();fail_change=1;quality_tick();check(!quality.applied&&quality.error&&profile[0]==15&&current==15,"failed sensor change not restored");return failed;}
