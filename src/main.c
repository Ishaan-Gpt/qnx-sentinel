/* Sentinel supervisor.
   QNX build: sensor clients connect with name_open("/dev/sentinel")
   and MsgSend sensor_msg_t; the supervisor MsgReceives on a
   SCHED_FIFO thread and MsgReplies with decision_t.
   Host build (this file): identical structs over pipes, so the
   demo and the policy tests run anywhere. The QNX transport is
   isolated in transport_qnx.c; nothing else changes.          */
#define _POSIX_C_SOURCE 200809L
#include "sentinel.h"
#include "safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <sys/time.h>

static uint64_t now_ns(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000000000ull+ts.tv_nsec;
}
/* One simulated sensor process: 50 Hz stream, scripted values.
   Camera closes on an obstacle; at t=4s it is killed by the
   supervisor (fault injection) to prove heartbeat handling. */
static void sensor_child(int id,int wfd){
    uint32_t seq=0; uint64_t t0=now_ns();
    for(;;){
        double t=(now_ns()-t0)/1e9; int32_t v=0;
        switch(id){
          case SENSOR_STEERING: v=(int32_t)(200+150*((seq%40)/40.0)); break;
          case SENSOR_BRAKE:    v=0; break;
          case SENSOR_CAMERA:   v=(int32_t)((30.0-6.0*t)*1000); if(v<1500)v=1500; break;
          case SENSOR_DRIVER:   v=t>6.0?280:900; break;
        }
        sensor_msg_t m={id,seq++,v,now_ns()};
        if(write(wfd,&m,sizeof m)!=(ssize_t)sizeof m) _exit(0);
        struct timespec ts={0,20000000}; nanosleep(&ts,NULL);
    }
}
int main(int argc,char**argv){
    int seconds = argc>1?atoi(argv[1]):9;
    int fds[SENSOR_COUNT][2]; pid_t kids[SENSOR_COUNT];
    for(int i=0;i<SENSOR_COUNT;i++){
        if(pipe(fds[i])){perror("pipe");return 1;}
        kids[i]=fork();
        if(kids[i]==0){close(fds[i][0]);sensor_child(i,fds[i][1]);}
        close(fds[i][1]);
    }
    int32_t latest[SENSOR_COUNT]={0,0,30000,900};
    uint64_t last_seen[SENSOR_COUNT]; uint64_t t0=now_ns();
    for(int i=0;i<SENSOR_COUNT;i++) last_seen[i]=t0;
    uint64_t worst_ns=0,total_ns=0,cycles=0; int killed=0;
    printf("t(s)  mode       brake steer  decision_us  reason\n");
    while((now_ns()-t0)/1e9 < seconds){
        double t=(now_ns()-t0)/1e9;
        if(!killed && t>4.5){ kill(kids[SENSOR_CAMERA],SIGKILL); killed=1;
            printf("%.1f  FAULT INJECTED: camera process killed\n",t); }
        for(int i=0;i<SENSOR_COUNT;i++){
            sensor_msg_t m; ssize_t n;
            /* non-blocking drain via select-free short poll */
            fd_set rf; FD_ZERO(&rf); FD_SET(fds[i][0],&rf);
            struct timeval tv={0,0};
            while(select(fds[i][0]+1,&rf,NULL,NULL,&tv)>0 &&
                  (n=read(fds[i][0],&m,sizeof m))==(ssize_t)sizeof m){
                latest[i]=m.value_milli; last_seen[i]=now_ns();
                FD_ZERO(&rf); FD_SET(fds[i][0],&rf); tv=(struct timeval){0,0};
            }
        }
        uint32_t age[SENSOR_COUNT]; uint64_t now=now_ns();
        for(int i=0;i<SENSOR_COUNT;i++) age[i]=(uint32_t)((now-last_seen[i])/1000000);
        uint64_t s=now_ns();
        decision_t d=safety_evaluate(latest,age);
        uint64_t dt=now_ns()-s;
        if(dt>worst_ns)worst_ns=dt;
        total_ns+=dt; cycles++;
        static char prev[96]="";
        char key[96]; snprintf(key,sizeof key,"%d/%d/%d",d.mode,d.brake_pct,d.steer_limit_pct);
        if(strcmp(prev,key)){ snprintf(prev,sizeof prev,"%s",key);
            printf("%4.1f  %-10s %5d %5d  %10llu  %s\n",t,mode_name(d.mode),
                   d.brake_pct,d.steer_limit_pct,(unsigned long long)dt/1000,d.reason);
            fflush(stdout);
        }
        struct timespec ts={0,5000000}; nanosleep(&ts,NULL); /* 200 Hz cycle */
    }
    for(int i=0;i<SENSOR_COUNT;i++){kill(kids[i],SIGKILL);waitpid(kids[i],NULL,0);}
    printf("\ncycles=%llu  decision latency avg=%llu us  worst=%llu us\n",
           (unsigned long long)cycles,
           (unsigned long long)(cycles?total_ns/cycles/1000:0),
           (unsigned long long)worst_ns/1000);
    return 0;
}
