#ifndef SENTINEL_H
#define SENTINEL_H
#include <stdint.h>
/* Wire format shared by sensor clients and the supervisor.
   On QNX this travels by native MsgSend/MsgReceive; the host
   build uses the identical struct over a POSIX pipe so the
   safety logic under test is byte-for-byte the same. */
typedef enum { SENSOR_STEERING=0, SENSOR_BRAKE, SENSOR_CAMERA, SENSOR_DRIVER, SENSOR_COUNT } sensor_id_t;
typedef struct {
    uint32_t sensor;      /* sensor_id_t */
    uint32_t seq;
    int32_t  value_milli; /* fixed point: value * 1000 */
    uint64_t t_send_ns;
} sensor_msg_t;
typedef enum { MODE_NORMAL=0, MODE_DEGRADED, MODE_SAFE_STOP } drive_mode_t;
typedef struct {
    drive_mode_t mode;
    int brake_pct;        /* commanded brake, 0..100 */
    int steer_limit_pct;  /* allowed steering authority, 0..100 */
    char reason[96];
} decision_t;
static inline const char *sensor_name(int s){
    static const char *n[]={"steering","brake","camera","driver"};
    return (s>=0&&s<SENSOR_COUNT)?n[s]:"unknown";
}
static inline const char *mode_name(drive_mode_t m){
    return m==MODE_NORMAL?"NORMAL":m==MODE_DEGRADED?"DEGRADED":"SAFE_STOP";
}
#endif
