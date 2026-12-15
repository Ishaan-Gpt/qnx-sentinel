#ifndef SAFETY_H
#define SAFETY_H
#include "sentinel.h"
decision_t safety_evaluate(const int32_t v[SENSOR_COUNT],
                           const uint32_t age_ms[SENSOR_COUNT]);
#endif
