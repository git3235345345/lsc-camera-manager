#ifndef ROOT
#define ROOT "/tmp/lsc-guardian-test"
#endif
#ifndef RUNTIME
#define RUNTIME "/tmp/lsc-guardian-test/run"
#endif
#define main guardian_program_main
#include "../src/guardian.c"
#undef main
static int count(void){struct pathlist p;memset(&p,0,sizeof p);glob(ROOT "/alerts/*.txt",0,0,&p);int n=p.count;globfree(&p);return n;}
#define CHECK(x) do {if(!(x)){char b[80];int n=snprintf(b,sizeof b,"FAIL line %d\n",__LINE__);write(1,b,n);return 1;}}while(0)
int main(void){mkdir(ROOT,0700);mkdir(RUNTIME,0700);CHECK(count()==0);observe(0,1,3);observe(0,1,3);CHECK(!fault[0]&&count()==0);observe(0,1,3);CHECK(fault[0]&&count()==1);for(int i=0;i<50;i++)observe(0,1,3);CHECK(count()==1);observe(0,0,3);CHECK(fault[0]);observe(0,0,3);CHECK(!fault[0]&&count()==2);CHECK(recovery_allowed(1000,0,0));CHECK(!recovery_allowed(1000,800,1));CHECK(recovery_allowed(1201,800,2));CHECK(!recovery_allowed(1400,800,3));for(int i=0;i<22;i++)CHECK(alert_queue("TEST queue"));CHECK(count()==24);CHECK(!alert_queue("must not overflow"));CHECK(count()==24);CHECK(!access(ROOT "/alert-overflow",0));observe(7,1,1);CHECK(fault[7]);char b[80];file_read(ROOT "/monitor-state",b,sizeof b);CHECK(setting_int(b,"FAULTS",0)==128);const char*ok="PASS debounce, deduplication, recovery, budget, durable queue, overflow\n";write(1,ok,strlen(ok));return 0;}
