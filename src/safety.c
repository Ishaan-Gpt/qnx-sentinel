#include "sentinel.h"
#include <stdio.h>
#include <string.h>
/* Pure, deterministic safety policy. No allocation, no I/O,
   bounded loops only: safe to run on a SCHED_FIFO thread.
   Inputs are the latest value per sensor (milli-units) plus
   heartbeat age in ms. Rules, in priority order:
   1. Any sensor silent > 250 ms      -> DEGRADED, cap speed via brake 30
   2. Two or more sensors silent      -> SAFE_STOP, brake 100
   3. Obstacle < 8 m and closing      -> brake scaled by distance
   4. Driver attention < 0.35         -> DEGRADED, steer limit 50
   5. Brake pedal > 0.80              -> honour driver, brake 100
   6. Otherwise NORMAL.                                        */
decision_t safety_evaluate(const int32_t v[SENSOR_COUNT],
                           const uint32_t age_ms[SENSOR_COUNT])
{
    decision_t d = { MODE_NORMAL, 0, 100, "all sensors healthy" };
    int silent = 0, first_silent = -1;
    for (int i = 0; i < SENSOR_COUNT; i++)
        if (age_ms[i] > 250) { silent++; if (first_silent < 0) first_silent = i; }

    if (silent >= 2) {
        d.mode = MODE_SAFE_STOP; d.brake_pct = 100; d.steer_limit_pct = 0;
        snprintf(d.reason, sizeof d.reason, "%d sensors silent, safe stop", silent);
        return d;
    }
    if (v[SENSOR_BRAKE] > 800) {
        d.brake_pct = 100;
        snprintf(d.reason, sizeof d.reason, "driver brake demand honoured");
        return d;
    }
    if (age_ms[SENSOR_CAMERA] <= 250 && v[SENSOR_CAMERA] < 8000) {
        int dist_m = v[SENSOR_CAMERA] / 1000;
        d.brake_pct = dist_m <= 2 ? 100 : dist_m <= 4 ? 70 : 40;
        if (d.brake_pct == 100) d.mode = MODE_SAFE_STOP;
        snprintf(d.reason, sizeof d.reason, "obstacle at %d m", dist_m);
        return d;
    }
    if (silent == 1) {
        d.mode = MODE_DEGRADED; d.brake_pct = 30; d.steer_limit_pct = 60;
        snprintf(d.reason, sizeof d.reason, "%s sensor silent %u ms, degraded",
                 sensor_name(first_silent), age_ms[first_silent]);
        return d;
    }
    if (v[SENSOR_DRIVER] < 350) {
        d.mode = MODE_DEGRADED; d.steer_limit_pct = 50; d.brake_pct = 20;
        snprintf(d.reason, sizeof d.reason, "driver attention low");
        return d;
    }
    return d;
}
