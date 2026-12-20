//##### DRO_SCALES.H #####
#ifndef DRO_SCALES_H
#define DRO_SCALES_H

#include <Arduino.h>
#include "driver/pulse_cnt.h"
#include "types.h"

// PINS FOR DRO SCALES
#define Z_SCALE_GND A11
#define Z_SCALE_B   A12
#define Z_SCALE_A   A13

#define X_SCALE_GND A21
#define X_SCALE_B   A22
#define X_SCALE_A   A23

// Function Prototypes
void checkAxisStall(Axis* a, DROScale* s);
void checkStallCondition();
void initScalesHardware(DROScale* s, int pinA, int pinB);
void initDRO();
void updateScales();
long getScalePosDu(DROScale* s);
void resetScaleAccumulator(DROScale* s);

#endif
//##### DRO_SCALES.H #####