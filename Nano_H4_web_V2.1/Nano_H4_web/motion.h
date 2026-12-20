//##### MOTION.H #####
#ifndef MOTION_H
#define MOTION_H

#include <Arduino.h>
#include "types.h"
#include "globals.h"

// --- Hardware / Pin Helpers ---
void initAxis(Axis* a, char name, bool active, bool rotational, 
  long nativeSteps, long motorGear, long axisGear, float screwPitch, 
  long speedStart, long speedManualMove, long acceleration, 
  bool invertStepper, bool invertEnable,  bool invertDisplay, bool needsRest, 
  long maxTravelMm, long backlashDu, int ena, int dir, int step);
void updateEnable(Axis* a);
void setDir(Axis* a, bool dir);

// --- Inputs & Calculation ---
int getAndResetPulses(Axis* logicalAxis);
long getStepMaxSpeed(Axis* a);
long posFromSpindle(Axis* a, long s, bool respectStops);
long spindleFromPos(Axis* a, long p);
long spindleModulo(long value);
long getMoveStepForAxis(Axis* a);

// --- System State & Safety ---
void setEmergencyStop(int kind);
void setIsOnFromTask(bool on);
void setIsOnFromLoop(bool on);
bool stepperIsRunning(Axis* a);

// --- Calculations & Conversions ---
int getApproxRpm();
long stepsToDu(Axis* a, long steps);
long getAxisPosDu(Axis* a);
long getAxisStopDiffDu(Axis* a);
Axis* getPitchAxis();

// --- Positioning & Origin ---
void markAxisOrigin(Axis* a);
void zeroSpindlePos();
void markOrigin();
void markAxis0(Axis* a);

// --- Motion Primitives (Target Setting) ---
bool stepTo(Axis* a, long newPos, bool continuous);
bool stepToContinuous(Axis* a, long newPos);
bool stepToFinal(Axis* a, long newPos);

// --- The Motor Driver (Called by Loop) ---
void moveAxis(Axis* a);

// --- Tasks (Called by xTaskCreate in setup) ---
void processHomingSequence();
void taskMoveZ(void *param);
void taskMoveX(void *param);
void taskMoveA1(void *param);

// --- Helpers (Used by Tasks) ---
void stepperEnable(Axis* a, bool value);
Axis* getAsyncAxis();
unsigned int getTimerLimit();
void updateAsyncTimerSettings();
void waitForPendingPosNear0(Axis* a);
void waitForPendingPos0(Axis* a);
void waitForStep(Axis* a);

// --- Interrupts ---
//pcnt_unit_handle_t setup_quadrature_encoder(int pin_a, int pin_b, uint32_t glitch_filter_ns);
void setupQuadratureHardware(pcnt_unit_handle_t* unit, pcnt_channel_handle_t* hexA, pcnt_channel_handle_t* hexB, int pinA, int pinB, int filterNs);
void applyHardwareInversion(pcnt_channel_handle_t chanA, pcnt_channel_handle_t chanB, bool invert);
void IRAM_ATTR pulse1Enc();
void IRAM_ATTR pulse2Enc();
void initHandwheel();
void initAxisMotors();
void initSpindle();
void processSpindleCounter();
void discountFullSpindleTurns();

// --- Async Timer ---
void IRAM_ATTR onAsyncTimer();
unsigned int getTimerLimit();
void updateAsyncTimerSettings();

// --- Stops Logic ---
void setLeftStop(Axis* a, long value);
void applyLeftStop(Axis* a);
void setRightStop(Axis* a, long value);
void applyRightStop(Axis* a);
void leaveStop(Axis* a, long oldStop);

// --- Calculations ---
void recalculateMotorSteps(Axis* a);
void recalculateSpindlePPR();
void calculateBacklashSteps(Axis* a);
void recalculateEstopSteps(Axis* a);

// Bool Handlers
bool stepperIsRunning(Axis* a);
bool isContinuousStep();
bool manualMovesAllowedWhenOn();

// --- Operation Modes ---
void modeGearbox(int dir);
void modeGearboxX(int dir);
void modeTurn(Axis* main, Axis* aux); // Handles Turn, Face, Thread, Drill
void modeCut();
void modeCone();
void modeEllipse(Axis* main, Axis* aux);
void modeGrind();
void modeShape(Axis* main, Axis* aux);

#endif
//##### MOTION.H #####