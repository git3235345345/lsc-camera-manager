#include "platform.h"
extern int mprotect(void*,size_t,int);
/* This firmware's main writer and recorder request a 1 MiB ring. Five seconds
   plus the preceding H.264 keyframe needs more at the observed bitrate.
   Patch only this verified ARM executable, before main starts any threads.
   All changes are private RAM mappings; the on-flash ELF is never modified. */
static int flush_code(unsigned long begin,unsigned long end){
 register unsigned long a __asm__("r0")=begin;
 register unsigned long b __asm__("r1")=end;
 register unsigned long c __asm__("r2")=0;
 register unsigned long call __asm__("r7")=0x0f0002;
 __asm__ volatile("svc 0" : "+r"(a):"r"(b),"r"(c),"r"(call):"memory","cc");
 return (int)a;
}
void enlarge_record_buffer(void){
 volatile unsigned int *reader=(void*)0x000bb4b8,*writer=(void*)0x000becd8;
 if(*(volatile unsigned int*)0x000bb3c8!=0xe92d4800||
    *(volatile unsigned int*)0x000becc4!=0xe92d4800||
    *reader!=0xe3a03601||*writer!=0xe3a03601){
  file_save(RUNTIME "/buffer-patch","Unsupported camera executable\n",30);return;
 }
 if(mprotect((void*)0x000bb000,4096,7))return;
 if(mprotect((void*)0x000be000,4096,7)){mprotect((void*)0x000bb000,4096,5);return;}
 *reader=0xe3a03501;*writer=0xe3a03501; /* mov r3, #0x400000 */
 int ok=flush_code(0x000bb000,0x000bf000)==0;
 if(!ok){*reader=0xe3a03601;*writer=0xe3a03601;flush_code(0x000bb000,0x000bf000);}
 mprotect((void*)0x000bb000,4096,5);mprotect((void*)0x000be000,4096,5);
 if(ok)file_save(RUNTIME "/buffer-patch","4194304\n",8);
}
