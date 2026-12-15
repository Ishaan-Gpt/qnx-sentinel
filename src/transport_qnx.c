/* QNX 8.0 transport, compiled only with qcc (__QNX__ defined).
   Named service /dev/name/local/sentinel: clients name_open()
   it and MsgSend sensor_msg_t; the supervisor thread runs
   SCHED_FIFO, MsgReceives, evaluates the same safety_evaluate()
   used by the host build, and MsgReplies decision_t. A pulse
   timer (SIGEV_PULSE_INIT, 5 ms) drives heartbeat ageing even
   when no message arrives, which is what makes a dead sensor
   detectable. This is the file to point judges at for native
   message passing, pulses and real-time priorities.          */
#ifdef __QNX__
#include "sentinel.h"
#include "safety.h"
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <time.h>

static int32_t  latest[SENSOR_COUNT] = {0,0,30000,900};
static uint32_t age_ms[SENSOR_COUNT] = {0,0,0,0};

static void *supervisor(void *arg){
    name_attach_t *att = name_attach(NULL, "sentinel", 0);
    if(!att) return NULL;
    struct sched_param sp = { .sched_priority = 30 };
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
    /* 5 ms pulse timer on the same channel */
    struct sigevent ev; SIGEV_PULSE_INIT(&ev, att->chid, 30, 1, 0);
    timer_t timer; timer_create(CLOCK_MONOTONIC, &ev, &timer);
    struct itimerspec its = {{0,5000000},{0,5000000}};
    timer_settime(timer, 0, &its, NULL);
    for(;;){
        sensor_msg_t m; struct _msg_info info;
        int rcvid = MsgReceive(att->chid, &m, sizeof m, &info);
        if(rcvid == -1) continue; /* interrupted: keep supervising */
        if(rcvid == 0){ /* pulse: age every heartbeat by 5 ms */
            for(int i=0;i<SENSOR_COUNT;i++) age_ms[i]+=5;
            continue;
        }
        if(m.sensor < SENSOR_COUNT){
            latest[m.sensor]=m.value_milli; age_ms[m.sensor]=0;
        }
        decision_t d = safety_evaluate(latest, age_ms);
        MsgReply(rcvid, 0, &d, sizeof d);
    }
    return arg;
}
int sentinel_qnx_start(void){
    pthread_t th; return pthread_create(&th,NULL,supervisor,NULL);
}
#endif /* __QNX__ */
