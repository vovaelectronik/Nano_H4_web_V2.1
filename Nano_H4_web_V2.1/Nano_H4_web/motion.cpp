//##### MOTION.CPP #####
#include "motion.h"
#include "config_setup.h" 
#include "config_hardware.h"
#include "joystick.h"
extern volatile bool isAxisZ;
extern volatile bool isAxisX;
extern float rgiStepMm;
extern int fastMaxSpeedZ;      // отдельно для Z
extern int fastMaxSpeedX;      // отдельно для X
extern float joySpeedFactorFastZ; // отдельно для Z
extern float joySpeedFactorFastX; // отдельно для X

void initAxis(Axis* a, char name, bool active, bool rotational, 
  long nativeSteps, long motorGear, long axisGear, float screwPitch, 
  long speedStart, long speedManualMove, long acceleration, 
  bool invertStepper, bool invertEnable,  bool invertDisplay, bool needsRest, 
  long maxTravelMm, long backlashDu, int ena, int dir, int step) {
  a->mutex = xSemaphoreCreateMutex();
  a->name = name;
  a->active = active;
  a->savedActive = active; // <--- NEW
  a->rotational = rotational;
  a->savedRotational = rotational; // <--- NEW

  //a->motorSteps = motorSteps;
  //a->savedMotorSteps = motorSteps; // <--- NEW
  a->nativeSteps = nativeSteps; // <--- NEW ;
  a->savedNativeSteps = nativeSteps; // <--- NEW 
  a->motorGear = motorGear; // <--- NEW 
  a->savedMotorGear = motorGear; // <--- NEW 
  a->axisGear = axisGear; // <--- NEW 
  a->savedAxisGear = axisGear; // <--- NEW  
  recalculateMotorSteps(a); // <--- NEW 

  a->screwPitch = screwPitch;
  a->savedScrewPitch = screwPitch; // <--- NEW

  a->speed = speedStart;
  a->speedStart = speedStart;
  a->savedSpeedStart = speedStart; // <--- NEW
  a->speedMax = LONG_MAX;
  a->speedManualMove = speedManualMove;
  a->savedSpeedManualMove = speedManualMove; // <--- NEW
  a->acceleration = acceleration;
  a->savedAcceleration = acceleration; // <--- NEW

  a->pos = 0;
  a->savedPos = 0;
  a->fractionalPos = 0.0;
  a->originPos = 0;
  a->savedOriginPos = 0;
  a->posGlobal = 0;
  a->savedPosGlobal = 0;
  a->pendingPos = 0;
  a->motorPos = 0;
  a->savedMotorPos = 0;
  a->continuous = false;

  //a->leftStop = 0;
  //a->savedLeftStop = 0;
  a->nextLeftStopFlag = false;

  //a->rightStop = 0;
  //a->savedRightStop = 0;
  a->nextRightStopFlag = false;

  //a->stdLeftStop = LONG_MAX;  // Default: No Left Stop
  //a->stdRightStop = LONG_MIN; // Default: No Right Stop

  if (a->leftStop < a->rightStop) {
      a->leftStop = a->stdLeftStop = LONG_MAX;
      a->rightStop = a->stdRightStop = LONG_MIN;
  }

 a->decelerateSteps = 10;  // минимальное значение, чтобы замедление было практически мгновенным

  a->direction = true;
  a->directionInitialized = false;
  a->stepStartUs = 0;
  a->stepperEnableCounter = 0;
  a->disabled = false;
  a->savedDisabled = false;

  a->invertStepper = invertStepper;
  a->savedInvertStepper = invertStepper; // <--- NEW 
  a->invertEnable = invertEnable;
  a->savedInvertEnable = invertEnable; // <--- NEW
 //a->invertDisplay = false;      // Default to Standard
  //a->savedInvertDisplay = false; 
  a->needsRest = needsRest;
  a->savedNeedsRest = needsRest; // <--- NEW
  a->movingManually = false;

  a->maxTravelMm = maxTravelMm;
  a->savedMaxTravelMm = maxTravelMm;
  if (a->screwPitch != 0) a->estopSteps = (long)((double)maxTravelMm * 10000.0 / a->screwPitch * a->motorSteps);
  else a->estopSteps = 0;
  a->savedEstopSteps = a->estopSteps;

  a->backlash = backlashDu;
  a->savedBacklash = backlashDu;  
  a->backlashSteps = a->backlash * a->motorSteps / a->screwPitch;

  a->gcodeRelativePos = 0;

  a->ena = ena;
  a->dir = dir;
  a->step = step;
}

//##### SYSTEM STATE AND SAFETY #####
void setEmergencyStop(int kind) {
  emergencyStop = kind;
  timerStop(async_timer);
  xSemaphoreTake(z.mutex, 10);
  xSemaphoreTake(x.mutex, 10);
  xSemaphoreTake(a1.mutex, 10);
}

void setIsOnFromTask(bool on) {
  nextIsOn = on;
  nextIsOnFlag = true;
}

void setIsOnFromLoop(bool on) {
  if (isOn && on) return;
  // Logic for turning OFF is the same.
  if (!on) {
    isOn = false;
    setupIndex = 0;
  }    
  stepperEnable(&z, on);
  stepperEnable(&x, on);
  stepperEnable(&a1, on);
  markOrigin();
  if (on) {
    // Force pitch to be positive to ensure correct plunge direction.
    // We use nextDupr to go through the proper flag/apply system.     
    if (mode == MODE_DRILL) setDupr(abs(dupr)); //$$$ DrillMode 
    // Always start the first pass moving forward (Right to Left)
    if (mode == MODE_GRIND) grindDirectionForward = true; //$$$ GrindMode
    isOn = true;
    opDuprSign = dupr >= 0 ? 1 : -1;
    opDupr = dupr;
    opIndex = 0;
    opIndexAdvanceFlag = false;
    opSubIndex = 0;
    setupIndex = 0;
  }
}

bool stepperIsRunning(Axis* a) {
  return micros() - a->stepStartUs < 50000;
}

//##### STOPS LOGIC #####
void setLeftStop(Axis* a, long value) {
  // Can't apply changes right away since we might be in the middle of motion logic.
  a->nextLeftStop = value;
  a->nextLeftStopFlag = true;
  a->stdLeftStop = value;
}

void applyLeftStop(Axis* a) {
  // Accept left stop even if it's lower than pos.
  // Stop button press processing takes time during which motor could have moved.
  long oldStop = a->leftStop;
  a->leftStop = a->nextLeftStop;
  leaveStop(a, oldStop);
}

void setRightStop(Axis* a, long value) {
  // Can't apply changes right away since we might be in the middle of motion logic.
  a->nextRightStop = value;
  a->nextRightStopFlag = true;
  a->stdRightStop = value;
}

void applyRightStop(Axis* a) {
  // Accept right stop even if it's higher than pos.
  // Stop button press processing takes time during which motor could have moved.
  long oldStop = a->rightStop;
  a->rightStop = a->nextRightStop;
  leaveStop(a, oldStop);
}

void leaveStop(Axis* a, long oldStop) {
  // If we are disabling the stop (setting it to MAX/MIN), do not trigger Sync.
  if (a->leftStop == LONG_MAX || a->rightStop == LONG_MIN) {
      spindlePosSync = 0;
      return; 
  }
  if (mode == MODE_CONE) {
    // To avoid rushing to a far away position if standing on limit.
    markOrigin();
  } else if (mode == MODE_NORMAL && 
            a == getPitchAxis() && a->pos == oldStop) {
    // Spindle is most likely out of sync with the stepper because
    // it was spinning while the lead screw was on the stop.
    spindlePosSync = spindleModulo(spindlePos - spindleFromPos(a, a->pos));
  }
}

//##### POSITIONiNG & ORIGIN #####
void markAxisOrigin(Axis* a) {
  bool hasSemaphore = xSemaphoreTake(a->mutex, 10) == pdTRUE;
  if (!hasSemaphore) beepFlag = true;
  if (a->leftStop != LONG_MAX) a->leftStop -= a->pos;
  if (a->rightStop != LONG_MIN) a->rightStop -= a->pos;
  a->motorPos -= a->pos;
  a->originPos += a->pos;
  a->pos = 0;
  a->fractionalPos = 0;
  a->pendingPos = 0;
  if (hasSemaphore) xSemaphoreGive(a->mutex);
}

void zeroSpindlePos() {
  spindlePos = 0;
  spindlePosAvg = 0;
  spindlePosSync = 0;
}

// Loose the thread and mark current physical positions of
// encoder and stepper as a new 0. To be called when dupr changes
// or ELS is turned on/off. Without this, changing dupr will
// result in stepper rushing across the lathe to the new position.
// Must be called while holding motionMutex.
void markOrigin() {
  markAxisOrigin(&z);
  markAxisOrigin(&x);
  markAxisOrigin(&a1);
  zeroSpindlePos();
}

void markAxis0(Axis* a) {
  if (dro_inc_mode) { // INCREMENTAL MODE 
     // Save Offset only
     if (a == &x) inc_offset_X = a->pos + a->originPos;
     if (a == &z) inc_offset_Z = a->pos + a->originPos;
  } else { // ABSOLUTE MODE (Standard Behavior) 
     // Reset Machine Zero
     a->originPos = -a->pos;
     // Reset Offsets too so Inc doesn't jump
     if (a == &x) inc_offset_X = 0;
     if (a == &z) inc_offset_Z = 0;
  }
}

Axis* getPitchAxis() {
  return mode == MODE_FACE ? &x : &z;
}

//##### MATH & CONVERSIONS #####
int getApproxRpm() {
  unsigned long t = micros();

  if (t > spindleEncTime + 50000) {
    // RPM less than 10.
    spindleEncTimeDiffBulk = 0;
    return 0;
  }
  if (t < shownRpmTime + RPM_UPDATE_INTERVAL_MICROS) {
    // Don't update RPM too often to avoid flickering.
    return shownRpm;
  }
  int rpm = 0;
  if (spindleEncTimeDiffBulk > 0) {
    rpm = 60000000 / spindleEncTimeDiffBulk;
    if (abs(rpm - shownRpm) > (rpm < 1000 ? 3 : 5)) {
      // Don't update RPM with insignificant differences.
      shownRpm = rpm;
      shownRpmTime = t;
    }
  }
  return rpm;
}

long stepsToDu(Axis* a, long steps) {
  return round(steps * a->screwPitch / a->motorSteps);
}

long getAxisPosDu(Axis* a) {
  long val = 0;
  // Use scale as primary source if active
  if (a == &z && scaleZ.active) {
    val = getScalePosDu(&scaleZ);
    if (dro_inc_mode) val -= inc_offset_Z_scale;
  } else if (a == &x && scaleX.active) {
    val = getScalePosDu(&scaleX);
    if (dro_inc_mode) val -= inc_offset_X_scale;
  } else {
    // Fallback to stepper motor estimation
    long calculatedSteps = a->pos + a->originPos;
    // If in Incremental Mode, subtract the saved offset (in steps)
    if (dro_inc_mode) {
      if (a == &x) calculatedSteps -= inc_offset_X;
      else if (a == &z) calculatedSteps -= inc_offset_Z;
    }
    val = stepsToDu(a, calculatedSteps);
  }
  // Apply Radius/Dia and Inversion
  if (dro_dia_mode && a == &x) val *= 2;
  if(a->invertDisplay) val = -val;
  return val;
}

long getAxisStopDiffDu(Axis* a) {
  if (a->leftStop == LONG_MAX || a->rightStop == LONG_MIN) return 0;
  return stepsToDu(a, a->leftStop - a->rightStop);
}

void calculateBacklashSteps(Axis* a) {
  if (a->screwPitch == 0) a->screwPitch = 1; // Prevent divide by zero
  a->backlashSteps = a->backlash * a->motorSteps / a->screwPitch;
}

void recalculateMotorSteps(Axis* a) {
  if (a->motorGear == 0) a->motorGear = 1; // Prevent divide by zero
  a->motorSteps = (float)a->nativeSteps * (float)a->axisGear / (float)a->motorGear;
}
 
void recalculateSpindlePPR() {
  if (spindleSettings.encGear <= 0) spindleSettings.encGear = 1;
  // Calculate Mechanical Ratio
  // Ratio = Spindle Pulley Teeth / Encoder Pulley Teeth
  float gearRatio = (float)spindleSettings.spinGear / (float)spindleSettings.encGear;
  // Calculate Total
  float totalSteps = (float)spindleSettings.nativePpr * gearRatio * (float)SPINDLE_MULTIPLIER;
  // Update the Struct
  spindleSettings.ppr = totalSteps;
  // Update the global variable used by the rest of the code
  SPINDLE_STEPS_FLOAT = totalSteps;
  SPINDLE_STEPS_INT = (long)totalSteps; // Used for Sync
  // This ensures RPM is updated once per physical revolution
  RPM_BULK = (long)totalSteps;
}

void recalculateEstopSteps(Axis* a) {
  // Formula: Travel(mm) * 10000(to deci) / Pitch * StepsPerRev
  // Use double for intermediate calculation to prevent overflow before division
  double numerator = (double)a->maxTravelMm * 10000.0 * (double)a->motorSteps;
  if (a->screwPitch > 0) {
    a->estopSteps = (long)(numerator / a->screwPitch);
  } else {
    a->estopSteps = 0; // Safety
  }
  // Sync the saved version so we don't trigger a save immediately
  a->savedEstopSteps = a->estopSteps; 
}

// Bool Handlers
bool isContinuousStep() {
  return moveStep == (measure == MEASURE_METRIC ? MOVE_STEP_1 : MOVE_STEP_IMP_1);
}

bool manualMovesAllowedWhenOn() {
  return (mode == MODE_CONE && !optionConeAuto) || 
          mode == MODE_NORMAL || mode == MODE_ASYNC || mode == MODE_A1;
}

//##### HARDWARE HELPERS #####
void updateEnable(Axis* a) {
 
  // It should be ON if not disabled AND (needsRest is false OR it's moving)
  bool shouldBeActive = !a->disabled && (!a->needsRest || a->stepperEnableCounter > 0);
  // Standard Driver: LOW = Active, HIGH = Disabled
  // Inverted Driver: HIGH = Active, LOW = Disabled
  int activeState = a->invertEnable ? HIGH : LOW;
  int disabledState = a->invertEnable ? LOW : HIGH;
  int pinState = shouldBeActive ? activeState : disabledState;

  DWRITE(a->ena, pinState);
  delayMicroseconds(5);
}

void stepperEnable(Axis* a, bool value) {
  
  if (!a->needsRest || !a->active) return;
  if (value) {
    a->stepperEnableCounter++;
    if (value == 1) updateEnable(a);
  } else if (a->stepperEnableCounter > 0) {
    a->stepperEnableCounter--;
    if (a->stepperEnableCounter == 0) updateEnable(a);
  }
}

void setDir(Axis* a, bool dir) {
  // Start slow if direction changed.
  if (a->direction != dir || !a->directionInitialized) {
    a->speed = a->speedStart;
    a->direction = dir;
    a->directionInitialized = true;
    DWRITE(a->dir, dir ^ a->invertStepper);
    delayMicroseconds(DIRECTION_SETUP_DELAY_US);
  }
}

void waitForPendingPosNear0(Axis* a) {
  while (abs(a->pendingPos) > a->motorSteps / 3) {
    taskYIELD();
  }
}

void waitForPendingPos0(Axis* a) {
  while (a->pendingPos != 0) {
    taskYIELD();
  }
}

void waitForStep(Axis* a) {
  if (isContinuousStep()) {
    // Move continuously for default step.
    waitForPendingPosNear0(a);
  } else {
    // Move with tiny pauses allowing to stop precisely.
    a->continuous = false;
    waitForPendingPos0(a);
    DELAY(DELAY_BETWEEN_STEPS_MS);
  }
}

Axis* getAsyncAxis() {
  return mode == MODE_A1 ? &a1 : &z;
}

//##### Async Timer #####
unsigned int getTimerLimit() {
  if (dupr == 0) return 65535;
  return min(long(65535), long(1000000 / (z.motorSteps * abs(dupr) / z.screwPitch)) - 1); // 1000000/Hz - 1
}

void updateAsyncTimerSettings() {
  // dupr and therefore direction can change while we're in async mode.
  setDir(getAsyncAxis(), dupr > 0);
  timerStop(async_timer);
  timerWrite(async_timer, 0);
  // dupr can change while we're in async mode, keep updating timer frequency.
  timerAlarm(async_timer, getTimerLimit(), true, 0); // Automatically enables Alarm
}

// Only used for async movement in ASYNC and A1 modes.
// Keep code in this method to absolute minimum to achieve high stepper speeds.
void IRAM_ATTR onAsyncTimer() {
  
  Axis* a = getAsyncAxis();
 
  // ====================================
  if (!isOn || a->movingManually || (mode != MODE_ASYNC && mode != MODE_A1)) {
    return;
  } else if (dupr > 0 && a->pos < a->leftStop) {
    if (a->pos <= a->motorPos) a->pos++;
    a->motorPos++;
    a->posGlobal++;
  } else if (dupr < 0 && a->pos > a->rightStop) {
    if (a->pos >= a->motorPos + a->backlashSteps) a->pos--;
    a->motorPos--;
    a->posGlobal--;
  } else {
    return;
  }
  DLOW(a->step);
  a->stepStartUs = micros();
  delayMicroseconds(10);
  DHIGH(a->step);
}

//##### INTERRUPTS #####
void setupQuadratureHardware(pcnt_unit_handle_t* unit, pcnt_channel_handle_t* hexA, pcnt_channel_handle_t* hexB, int pinA, int pinB, int filterNs) {
    // --- Physical Pin Setup ---
    pinMode(pinA, INPUT_PULLUP);
    pinMode(pinB, INPUT_PULLUP);

    // --- Create Unit ---
    // We use the pointer *unit to store the handle back into your struct (scaleZ.unit, etc)
    pcnt_unit_config_t unit_config = { 
        .low_limit = -PCNT_LIM, 
        .high_limit = PCNT_LIM 
    };
    esp_err_t err = pcnt_new_unit(&unit_config, unit);
    if (err != ESP_OK) {
      
      return; 
    }

    // --- Filter (Clamped for S3 Hardware) ---
    pcnt_glitch_filter_config_t filter_config = { 
        .max_glitch_ns = (uint32_t)(filterNs > 1023 ? 1023 : filterNs) 
    };
    pcnt_unit_set_glitch_filter(*unit, &filter_config);

    // --- Setup Channels ---
    // Channel A: Clock = A, Dir = B
    pcnt_chan_config_t chan_a_config = { .edge_gpio_num = pinA, .level_gpio_num = pinB };
    pcnt_new_channel(*unit, &chan_a_config, hexA);

    // Channel B: Clock = B, Dir = A
    pcnt_chan_config_t chan_b_config = { .edge_gpio_num = pinB, .level_gpio_num = pinA };
    pcnt_new_channel(*unit, &chan_b_config, hexB);

    // -- ACTION CONFIG (The EXACT H4 Logic you provided) ---
    // This is what makes it move in both directions correctly
    
    // Channel A Actions
    pcnt_channel_set_edge_action(*hexA, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(*hexA, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
  
    // Channel B Actions
    pcnt_channel_set_edge_action(*hexB, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    pcnt_channel_set_level_action(*hexB, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE);

    // --- START ---
    pcnt_unit_enable(*unit);
    pcnt_unit_clear_count(*unit);
    pcnt_unit_start(*unit);
}

void applyHardwareInversion(pcnt_channel_handle_t chanA, pcnt_channel_handle_t chanB, bool invert) {
  if (invert) { // Flip the Edge Actions (Invert the count direction)
    pcnt_channel_set_edge_action(chanA, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    pcnt_channel_set_edge_action(chanB, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
  } else { // Restore Standard H4 Edge Actions
    pcnt_channel_set_edge_action(chanA, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_edge_action(chanB, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
  }
}



void initAxisMotors() {
  if (z.active) {
    pinMode(Z_ENA, OUTPUT);    
    pinMode(Z_DIR, OUTPUT); 
    pinMode(Z_STEP, OUTPUT); 
    DHIGH(Z_STEP);
  }
  if (x.active) {
    pinMode(X_ENA, OUTPUT);    
    pinMode(X_DIR, OUTPUT); 
    pinMode(X_STEP, OUTPUT); 
    DHIGH(X_STEP);
  }
  if (a1.active) {
    // A1 owns Port 1 pins
    pinMode(A11, OUTPUT); 
    pinMode(A12, OUTPUT); 
    pinMode(A13, OUTPUT);
    DHIGH(A4);
  }
}

/*void initHandwheel() {
  // --- Port 1 (Z-Axis Pins A11-A13) ---
  if (pulse1.active) {
    pinMode(A11, OUTPUT); 
    DLOW(A11); // Set software GND
    pinMode(A12, INPUT_PULLUP);      // Phase A
    pinMode(A13, INPUT_PULLUP);      // Phase B
    attachInterrupt(digitalPinToInterrupt(A12), pulse1Enc, CHANGE);
    Serial.println("MPG 1 Ready");
  }

  // --- Port 2 (X-Axis Pins A21-A23) ---
  if (pulse2.active) {
    pinMode(A21, OUTPUT); 
    DLOW(A21); 
    pinMode(A22, INPUT_PULLUP); 
    //pinMode(A23, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(A22), pulse2Enc, CHANGE);
    Serial.println("MPG 2 Ready");
  }
}*/

void initSpindle() {
  if (spindleSettings.unit != NULL) {
    recalculateSpindlePPR(); 
    return;
  }

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  
  // This uses your unified engine to configure the hardware
  // and store the handles directly into the spindleSettings struct!
  setupQuadratureHardware(
    &spindleSettings.unit, 
    &spindleSettings.chanA, 
    &spindleSettings.chanB, 
    ENC_A, ENC_B, 
    spindleSettings.filter
  );

  applyHardwareInversion(spindleSettings.chanA, spindleSettings.chanB, spindleSettings.invert);

  recalculateSpindlePPR(); 

 
}

void discountFullSpindleTurns() {
  // When standing at the stop, ignore full spindle turns.
  // This allows to avoid waiting when spindle direction reverses
  // and reduces the chance of the skipped stepper steps since
  // after a reverse the spindle starts slow.
  if (dupr != 0 && !stepperIsRunning(&z) && 
    (mode == MODE_NORMAL || mode == MODE_CONE)) {
    int spindlePosDiff = 0;
    if (z.pos == z.rightStop) {
      long stopSpindlePos = spindleFromPos(&z, z.rightStop);
      if (dupr > 0) {
        if (spindlePos < stopSpindlePos - SPINDLE_STEPS_INT) {
          spindlePosDiff = SPINDLE_STEPS_INT;
        }
      } else {
        if (spindlePos > stopSpindlePos + SPINDLE_STEPS_INT) {
          spindlePosDiff = -SPINDLE_STEPS_INT;
        }
      }
    } else if (z.pos == z.leftStop) {
      long stopSpindlePos = spindleFromPos(&z, z.leftStop);
      if (dupr > 0) {
        if (spindlePos > stopSpindlePos + SPINDLE_STEPS_INT) {
          spindlePosDiff = -SPINDLE_STEPS_INT;
        }
      } else {
        if (spindlePos < stopSpindlePos - SPINDLE_STEPS_INT) {
          spindlePosDiff = SPINDLE_STEPS_INT;
        }
      }
    }
    if (spindlePosDiff != 0) {
      spindlePos += spindlePosDiff;
      spindlePosAvg += spindlePosDiff;
    }
  }
}

void processSpindleCounter() {
  if (spindleSettings.unit == NULL) return; 

  int count = 0;
  esp_err_t result = pcnt_unit_get_count(spindleSettings.unit, &count);
  if (result != ESP_OK) {
    
    return; 
  }
  // Exit early if nothing happened
  if (count == 0) return;
   
  // Clear hardware immediately (The H5 Strategy)
  // This effectively makes 'count' equal to 'delta'
  pcnt_unit_clear_count(spindleSettings.unit);

  int delta = count;

  if (spindleSettings.invert) delta = -delta;

  // Update Global Positions
  spindlePos += delta;
  // Update Global for 0-360 display logic
  spindlePosGlobal += delta;

  long currentPPR = (long)spindleSettings.ppr; 
  if (spindlePosGlobal > currentPPR) spindlePosGlobal -= currentPPR;
  else if (spindlePosGlobal < 0) spindlePosGlobal += currentPPR;

  // Backlash / Hysteresis Logic
  if (spindlePos > spindlePosAvg) {
    spindlePosAvg = spindlePos;
  } else if (spindlePos < spindlePosAvg - spindleSettings.backlash) {
    spindlePosAvg = spindlePos + spindleSettings.backlash;
  }

  // RPM Calculation
  unsigned long microsNow = micros();
  if (showTacho || mode == MODE_GCODE) {
    if (spindleEncTimeIndex >= RPM_BULK) {
      spindleEncTimeDiffBulk = microsNow - spindleEncTimeAtIndex0;
      spindleEncTimeAtIndex0 = microsNow;
      spindleEncTimeIndex = 0;
    }
    spindleEncTimeIndex += abs(delta);
  } else {
    spindleEncTimeDiffBulk = 0;
  }
  spindleEncTime = microsNow;
  // Synchronization (Thread Cutting)
  if (spindlePosSync != 0) {
    spindlePosSync += delta;
    if (spindlePosSync % currentPPR == 0) {
      spindlePosSync = 0;
      Axis* a = getPitchAxis();
      spindlePosAvg = spindlePos = spindleFromPos(a, a->pos);
    }
  }
}

//##### INPUT & CALCULATION #####
// Глобальные переменные для остатков (добавьте в начале файла, например, после других глобальных)
static int remainderZ = 0;
static int remainderX = 0;

int getAndResetPulses(Axis* logicalAxis) {
    long delta = 0;
    int targetIndex = (logicalAxis == &z) ? 0 : (logicalAxis == &x ? 1 : 2);
    if (pulse1.active && pulse1.axisIndex == targetIndex) {
        noInterrupts();
        delta += pulse1Delta;
        pulse1Delta = 0;
        interrupts();
    }
    if (delta == 0 && pulse2.active && pulse2.axisIndex == targetIndex) {
        noInterrupts();
        delta += pulse2Delta;
        pulse2Delta = 0;
        interrupts();
    }

    // === ДЕЛЕНИЕ НА 2 С НАКОПЛЕНИЕМ ОСТАТКА ===
    int* rem = (logicalAxis == &z) ? &remainderZ : &remainderX;
    long total = delta + (*rem);
    int out = total / 2;
    *rem = total - out * 2; // остаток (0 или 1)
    return out;
}

long getStepMaxSpeed(Axis* a) {
  long baseSpeed = isContinuousStep() ? a->speedManualMove : min(long(a->speedManualMove), abs(getMoveStepForAxis(a)) * 1000 / STEP_TIME_MS);
  // Normal Move
  if (!joystickActive) return baseSpeed;

  float joyFactor = 0.0;
  // Determine which axis we are and get the correct joyFactor
  if (a->name == 'Z') joyFactor = joySpeedFactorZ;
  else if (a->name == 'X') joyFactor = joySpeedFactorX;
  else if (a->name == 'C') joyFactor = joySpeedFactorA1;

  // If joystick is in the deadzone, return 0 (or a safe minimum)
  if (joyFactor <= 0.0) return 0; // Ensures motor stops when stick is centered

  if (joyFastMoveActive && !isOn) { // Fast Move
    float factor;
    if (a->name == 'Z') {
        factor = joySpeedFactorFastZ;
    } else if (a->name == 'X') {
        factor = joySpeedFactorFastX;
    } else {
        factor = joySpeedFactorFast; // для других осей (A1) – запасной вариант
    }
    long fastSpeed = (long)(a->speedManualMove * factor);
    //Optional Safety Clamp (Uncomment if needed)
    if (fastSpeed > a->speedManualMove * factor) {
      fastSpeed = a->speedManualMove * factor;
    }
    // Ensure we don't go below the motor's minimum start speed
    if (fastSpeed  < a->speedStart) return a->speedStart;
    return fastSpeed;
  } else { // Proportional Move
    long targetSpeed = (long)(baseSpeed * joyFactor);
    // Optional Safety Clamp (Uncomment if needed)
    if (targetSpeed > a->speedManualMove * joyFactor) {
      targetSpeed = a->speedManualMove * joyFactor;
    }
    // Ensure we don't go below the minimum start speed
    if (targetSpeed < a->speedStart) return a->speedStart;
    return targetSpeed;
  }
}

// Calculates stepper position from spindle position.
long posFromSpindle(Axis* a, long s, bool respectStops) {
  long newPos = s * a->motorSteps / a->screwPitch / SPINDLE_STEPS_FLOAT * dupr * starts;
  // Respect left/right stops.
  if (respectStops) {
    if (newPos < a->rightStop) newPos = a->rightStop;
    else if (newPos > a->leftStop) newPos = a->leftStop;
  }
  return newPos;
}

// Calculates spindle position from stepper position.
long spindleFromPos(Axis* a, long p) {
  return p * a->screwPitch * SPINDLE_STEPS_FLOAT / a->motorSteps / (dupr * starts);
}

//##### MOTION PRIMITIVES #####
bool stepTo(Axis* a, long newPos, bool continuous) {
  if (xSemaphoreTake(a->mutex, 10) == pdTRUE) {
    a->continuous = continuous;
    if (newPos == a->pos) a->pendingPos = 0;
    else a->pendingPos = newPos - a->motorPos - (newPos > a->pos ? 0 : a->backlashSteps);
    xSemaphoreGive(a->mutex);
    return true;
  }
  return false;
}

// Moves the stepper so that the tool is located at the newPos.
bool stepToContinuous(Axis* a, long newPos) {
  return stepTo(a, newPos, true);
}

bool stepToFinal(Axis* a, long newPos) {
  return stepTo(a, newPos, false);
}

// For rotational axis the moveStep of 0.1" means 0.1°.
long getMoveStepForAxis(Axis* a) {
    long step = (a->rotational && measure != MEASURE_METRIC) ? (moveStep / 25.4) : moveStep;
    if (a->name == 'X' && dro_dia_mode) step = step / 2;
    return step;
}

long spindleModulo(long value) {
  value = value % SPINDLE_STEPS_INT;
  if (value < 0) value += SPINDLE_STEPS_INT;
  return value;
}

//##### SEQUENCE #####
void processHomingSequence() {
  if (currentHomingState == HOME_IDLE) return;
  switch (currentHomingState) {
    case HOME_X_ONLY_START:
      homingMsg = "Homing X Axis...";
      x.speedMax = x.speedManualMove;
      stepperEnable(&x, true);
      stepToFinal(&x, -x.originPos);
      currentHomingState = HOME_X_ONLY_WAIT;
      break;
    case HOME_X_ONLY_WAIT:
      if (x.pendingPos == 0 && !stepperIsRunning(&x)) {
        currentHomingState = HOME_COMPLETE; 
        beep(); 
      }
      break;
    case HOME_SEQ_START_X:
      homingMsg = "Homing X Axis...";
       x.speedMax = x.speedManualMove;
      stepperEnable(&x, true);
      stepToFinal(&x, -x.originPos);
      currentHomingState = HOME_SEQ_WAIT_X;
      break;
    case HOME_SEQ_WAIT_X:
      if (x.pendingPos == 0 && !stepperIsRunning(&x)) {
        stepperEnable(&x, false);
        currentHomingState = HOME_SEQ_START_Z;
      }
      break;
    case HOME_SEQ_START_Z:
      if (z.active && !z.disabled) {
        homingMsg = "Homing Z Axis...";
        z.speedMax = z.speedManualMove;
        stepperEnable(&z, true);
        stepToFinal(&z, -z.originPos);
        currentHomingState = HOME_SEQ_WAIT_Z; 
      } else {
        currentHomingState = HOME_COMPLETE;
        beep();
      }
      break;
    case HOME_SEQ_WAIT_Z:
      if (z.pendingPos == 0 && !stepperIsRunning(&z)) {
        currentHomingState = HOME_COMPLETE; 
        beep();
      }
      break;
    case HOME_COMPLETE:
      homingMsg = "Homing Complete!";
      static unsigned long completionStartTime = 0;
      if (completionStartTime == 0) {
        completionStartTime = millis();
        beep();
        stepperEnable(&x, false);
        stepperEnable(&z, false);
        lcdHashLine3 = -1;
      }
      if (millis() - completionStartTime > 2000) {
        currentHomingState = HOME_IDLE;
        homingMsg = ""; 
        completionStartTime = 0;
        lcdHashLine3 = -1;
      }
      break;
    case HOME_IDLE: break;
  }
}

//##### MOTOR DRIVER (The Heartbeat) #####
void moveAxis(Axis* a) {
  unsigned long nowUs = micros();

// ===== ОСТАНОВКА ПО КОНЦЕВИКАМ (в moveAxis) =====
if (a->name == 'Z') {
    // Проверяем, какое направление движения (по знаку pendingPos)
    if (a->pendingPos > 0 && limitZPlus) {
        // Движение вперёд (плюс), но концевик плюс сработал
        a->pendingPos = 0;
        a->fractionalPos = 0;
        a->speed = a->speedStart;
        a->speedMax = a->speedStart;
        return;
    }
    if (a->pendingPos < 0 && limitZMinus) {
        a->pendingPos = 0;
        a->fractionalPos = 0;
        a->speed = a->speedStart;
        a->speedMax = a->speedStart;
        return;
    }
}
if (a->name == 'X') {
    if (a->pendingPos > 0 && limitXPlus) {
        a->pendingPos = 0;
        a->fractionalPos = 0;
        a->speed = a->speedStart;
        a->speedMax = a->speedStart;
        return;
    }
    if (a->pendingPos < 0 && limitXMinus) {
        a->pendingPos = 0;
        a->fractionalPos = 0;
        a->speed = a->speedStart;
        a->speedMax = a->speedStart;
        return;
    }
}
// ===================================================

// ========== УСКОРЕНИЕ FAST (только при ручном движении) ==========
if (joyFastMoveActive && joystickFastMove && a->movingManually) {
    float factor;
    int maxSpeed;
    if (a->name == 'Z') {
        factor = joySpeedFactorFastZ;
        maxSpeed = fastMaxSpeedZ;
    } else if (a->name == 'X') {
        factor = joySpeedFactorFastX;
        maxSpeed = fastMaxSpeedX;
    } else {
        // Для других осей (A1) используем общие или просто выходим
        return;
    }

    long targetSpeed = (long)(a->speedManualMove * factor);
    if (targetSpeed > maxSpeed) targetSpeed = maxSpeed;
    if (targetSpeed > a->speedMax) {
        a->speedMax = targetSpeed;
        // Устанавливаем текущую скорость, чтобы она сразу начала расти
        if (a->speed < targetSpeed) {
            a->speed = targetSpeed; // мгновенное укорение , если убрать будет плавно
        }
    }
} else {
    // Восстанавливаем нормальную скорость для ручного режима
    if (a->movingManually && (a->name == 'Z' || a->name == 'X')) {
        long normalSpeed = getStepMaxSpeed(a);
        if (normalSpeed < a->speedMax) {
            a->speedMax = normalSpeed;
            if (a->speed > normalSpeed) {
                a->speed = normalSpeed; // мгновенное замедление , если убрать будет плавно
            }
        }
    }
}
// ================================================================

// ============================================================

  // Most of the time a step isn't needed.
  if (a->pendingPos == 0) {
    if (a->speed > a->speedStart) a->speed--;
    return;
  }

  
  float delayUs = 1000000.0 / a->speed;
  // Not enough time has passed to issue this step.
  if (nowUs - a->stepStartUs < delayUs - 5) return;

  if (xSemaphoreTake(a->mutex, 1) == pdTRUE) {
    // Check pendingPos again now that we have the mutex.
    if (a->pendingPos != 0) {
      bool dir = a->pendingPos > 0;
      setDir(a, dir);
      DLOW(a->step);

      int delta = dir ? 1 : -1;
      a->pendingPos -= delta;
      bool toolMoved = false;

      if (dir && a->motorPos >= a->pos) {
        a->pos++; 
        toolMoved = true;
      } else if (!dir && a->motorPos <= (a->pos - a->backlashSteps)) {
        a->pos--; 
        toolMoved = true;
      }
      if (toolMoved) {
        if (a->name == 'Z' && scaleZ.active) {
          // Convert screwPitch from DU to MM (e.g., 20000 -> 2.0
          double pitchMm = (double)z.screwPitch / 10000.0;
          // Calculate Pulses Per Step: (Pulses/mm) * (mm/Revolution) / (Steps/Revolution)
          double pulsesPerStep = (scaleZ.ppr * pitchMm) / (double)z.motorSteps;
          // Update the accumulator (Ensure scaleX.accumulator is a DOUBLE)
          scaleZ.accumulator += (dir ? pulsesPerStep : -pulsesPerStep);
        }
        if (a->name == 'X' && scaleX.active) {
          double pitchMm = (double)x.screwPitch / 10000.0;
          double pulsesPerStep = (scaleX.ppr * pitchMm) / (double)x.motorSteps;
          scaleZ.accumulator += (dir ? pulsesPerStep : -pulsesPerStep);
        }
      }
      a->motorPos += delta;
      a->posGlobal += delta;

      bool accelerate = a->continuous || a->pendingPos >= a->decelerateSteps || a->pendingPos <= -a->decelerateSteps;
      a->speed += (accelerate ? 1 : -1) * a->acceleration * delayUs / 1000000.0;
      if (a->speed > a->speedMax) a->speed = a->speedMax;
      else if (a->speed < a->speedStart) a->speed = a->speedStart;
      a->stepStartUs = nowUs;

      delayMicroseconds(10);        
      DHIGH(a->step);
    }
    xSemaphoreGive(a->mutex);
  }

}



//##### AXIS MOVEMENTS #####
// JOYSTICK AND DRO
void taskMoveZ(void *param) {
  while (emergencyStop == ESTOP_NONE) {

if (driverAlarm) {
    // Авария драйвера – не двигаться
    z.pendingPos = 0;   // для taskMoveX – x.pendingPos
    taskYIELD();
    continue;
}

    int pulseDelta = getAndResetPulses(&z);

    pulseDelta = -pulseDelta; // инвертируем направление только для оси Z

    if (!isAxisZ && !isAxisX) {
      pulseDelta = 0; // игнорируем РГИ в среднем
    }

    bool left = buttonLeftPressed;
    bool right = buttonRightPressed;
    bool isJoyActive = joystickActive && (joystickLeftPressed || joystickRightPressed);
    
    if (!left && !right && pulseDelta == 0) {
      taskYIELD();
      continue;
    }
    if (spindlePosSync != 0 && mode == MODE_NORMAL) {
      taskYIELD();
      continue;
    }
    if (z.disabled || isOn) {
      // Ручное управление заблокировано в ON
      while (buttonLeftPressed || buttonRightPressed) taskYIELD();
      getAndResetPulses(&z);
      continue;
    }

    int sign = pulseDelta == 0 ? (left ? 1 : -1) : (pulseDelta > 0 ? 1 : -1);
    bool stepperOn = true;
    stepperEnable(&z, true);  
    z.movingManually = true;

    if (isOn && dupr != 0 && mode == MODE_NORMAL) {
      // --- ELS SYNC MOVEMENT (без изменений) ---
      float fraction = pulseDelta == 0 ? 1.0 : abs(pulseDelta) / (float)pulse1.ppr;
      float turns = moveStep * fraction / abs(dupr * starts);
      int fullTurns = ceil(turns);
      int diff = fullTurns * SPINDLE_STEPS_FLOAT * sign * (dupr > 0 ? 1 : -1);
      long prevSpindlePos = spindlePos;
      bool resting = false;
      do {
        z.speedMax = z.speedManualMove;
        if (xSemaphoreTake(motionMutex, 100) == pdTRUE) {
          if (!resting) {
            spindlePos += diff;
            spindlePosAvg += diff;
          }
          while (diff > 0 ? (spindlePos < prevSpindlePos) : (spindlePos > prevSpindlePos)) {
            spindlePos += diff;
            spindlePosAvg += diff;
          };
          prevSpindlePos = spindlePos;
          xSemaphoreGive(motionMutex);
        }

        long newPos = posFromSpindle(&z, prevSpindlePos, true);
        if (newPos != z.pos) {
          stepToContinuous(&z, newPos);
          waitForPendingPosNear0(&z);
          getAndResetPulses(&z); 
        } else if (z.pos == (left ? z.leftStop : z.rightStop)) {
          resting = true;
          if (stepperOn) {
            stepperEnable(&z, false);
            stepperOn = false;
          }
          DELAY(200);
        }
      } while (left ? buttonLeftPressed : buttonRightPressed);
    } else {
      // === РУЧНОЕ ДВИЖЕНИЕ (OFF) ===
      z.speedMax = getStepMaxSpeed(&z);
      bool fromRgi = (pulseDelta != 0);

if (fromRgi) {
    int signRgi = pulseDelta > 0 ? 1 : -1;
    long rgiStepDu = (long)(rgiStepMm * 10000);
    float fractionalDelta = (float)pulseDelta * rgiStepDu / z.screwPitch * z.motorSteps + z.fractionalPos;
    int delta = round(fractionalDelta);
    z.fractionalPos = fractionalDelta - delta;
    if (delta == 0) delta = signRgi;

    long posCopy = z.pos + z.pendingPos;
    if (posCopy + delta > z.leftStop) {
        delta = z.leftStop - posCopy;
        if (delta == 0) {
            z.pendingPos = 0;
            z.fractionalPos = 0;
            z.speed = z.speedStart;
            z.speedMax = z.speedStart;
            moveAxis(&z);
        }
    } else if (posCopy + delta < z.rightStop) {
        delta = z.rightStop - posCopy;
        if (delta == 0) {
            z.pendingPos = 0;
            z.fractionalPos = 0;
            z.speed = z.speedStart;
            z.speedMax = z.speedStart;
            moveAxis(&z);
        }
    }

    if (delta != 0) {
        z.speed = z.speedManualMove;
        z.speedMax = z.speedManualMove;
        z.continuous = true;
        // Ограничиваем скорость для РГИ (например, 80% от ручной максимальной)
long rgiMaxSpeed = z.speedManualMove * 0.6;
if (z.speed > rgiMaxSpeed) z.speed = rgiMaxSpeed;
if (z.speedMax > rgiMaxSpeed) z.speedMax = rgiMaxSpeed;
        stepToContinuous(&z, posCopy + delta);
        waitForPendingPosNear0(&z); // ждём только приближения к нулю, не полной остановки
        // Ограничиваем накопление
        if (abs(z.pendingPos) > 5000) {
            z.pendingPos = (z.pendingPos > 0) ? 5000 : -5000;
        }
    }

    // РГИ отработал – пропускаем остальную логику для кнопок
  } else {
        // ---- КНОПКИ / ДЖОЙСТИК (оригинальная логика) ----
        int delta = 0;
        int btnSign = left ? 1 : -1;
        do {
          // Оригинальный расчёт fractionalDelta для кнопок
          float fractionalDelta = moveStep * btnSign / z.screwPitch * z.motorSteps + z.fractionalPos;
          delta = round(fractionalDelta);
          z.fractionalPos = fractionalDelta - delta;
          if (delta == 0) delta = btnSign;
	long posCopy = z.pos + z.pendingPos;
	if (posCopy + delta > z.leftStop) {
	    delta = z.leftStop - posCopy;
	    if (delta == 0) {
	        z.pendingPos = 0;
	        z.fractionalPos = 0;
	        z.speed = z.speedStart;
	        z.speedMax = z.speedStart;
	        moveAxis(&z);
	    }
	} else if (posCopy + delta < z.rightStop) {
	    delta = z.rightStop - posCopy;
	    if (delta == 0) {
	        z.pendingPos = 0;
	        z.fractionalPos = 0;
	        z.speed = z.speedStart;
	        z.speedMax = z.speedStart;
	        moveAxis(&z);
	    }
	}

  if (delta != 0) {
    z.continuous = false;
    stepToContinuous(&z, posCopy + delta);
    waitForPendingPos0(&z);
  }

          z.speedMax = getStepMaxSpeed(&z);
          stepToContinuous(&z, posCopy + delta);
          waitForStep(&z);

          if (isContinuousStep()) {
            waitForPendingPosNear0(&z);
          } else {
            z.continuous = false;
            waitForPendingPos0(&z);
            unsigned long delayStart = millis();
            while (millis() - delayStart < timerJogDelay) {
              taskYIELD();
            }
          }
        } while (delta != 0 && (left ? buttonLeftPressed : buttonRightPressed));

        z.continuous = false;
        
// === МГНОВЕННАЯ ОСТАНОВКА ДЛЯ ШАГА 1 мм ===
if (isContinuousStep()) {
    z.pendingPos = 0;
    z.fractionalPos = 0;
    z.speed = z.speedStart;
    z.speedMax = z.speedStart;
    z.stepStartUs = micros() + 100000; // блокируем выдачу шагов на 100 мс
    moveAxis(&z); // принудительно применяем остановку
} else {
    waitForPendingPos0(&z);
}
        
        if (isOn && isJoyActive && mode == MODE_NORMAL) markOrigin();

        if (isOn && mode == MODE_CONE) {
          if (xSemaphoreTake(motionMutex, 100) != pdTRUE) {
            setEmergencyStop(ESTOP_MARK_ORIGIN);
          } else {
            markOrigin();
            xSemaphoreGive(motionMutex);
          }
        } else if (isOn && mode == MODE_ASYNC) {
          updateAsyncTimerSettings();
        }
      } // конец if (fromRgi) ... else ...
    } // конец else (ручное движение)

    z.movingManually = false;
    if (stepperOn) stepperEnable(&z, false);
    z.speedMax = LONG_MAX;
    taskYIELD();
  }
  vTaskDelete(NULL);
}

void taskMoveX(void *param) {
  while (emergencyStop == ESTOP_NONE) {

    if (driverAlarm) {
    // Авария драйвера – не двигаться
    x.pendingPos = 0;   // для taskMoveX – x.pendingPos
    taskYIELD();
    continue;
}

    int pulseDelta = getAndResetPulses(&x);

    if (!isAxisZ && !isAxisX) {
      pulseDelta = 0; // игнорируем РГИ в среднем
    }

    bool up = buttonUpPressed;
    bool down = buttonDownPressed;
    bool isJoyActive = joystickActive && (joystickUpPressed || joystickDownPressed);

    if (!up && !down && pulseDelta == 0) {
      taskYIELD();
      continue;
    }
    
    if (spindlePosSync != 0 && mode == MODE_NORMAL) {
        taskYIELD();
      continue;
    }

    if (x.disabled || isOn) { // теперь блокируем в ON (без выключения)
      while (buttonUpPressed || buttonDownPressed) taskYIELD();
      getAndResetPulses(&x);
      continue;
    }

    int sign = pulseDelta == 0 ? (up ? 1 : -1) : (pulseDelta > 0 ? 1 : -1);
    bool stepperOn = true;
    stepperEnable(&x, true);
    x.movingManually = true;

    // --- РУЧНОЕ ДВИЖЕНИЕ ---
    x.speedMax = getStepMaxSpeed(&x);

    bool fromRgi = (pulseDelta != 0);

if (fromRgi) {
    int signRgi = pulseDelta > 0 ? 1 : -1;
    long rgiStepDu = (long)(rgiStepMm * 10000);
    float fractionalDelta = (float)pulseDelta * rgiStepDu / x.screwPitch * x.motorSteps + x.fractionalPos;
    int delta = round(fractionalDelta);
    x.fractionalPos = fractionalDelta - delta;
    if (delta == 0) delta = signRgi;

    long posCopy = x.pos + x.pendingPos;
    if (posCopy + delta > x.leftStop) {
        delta = x.leftStop - posCopy;
        if (delta == 0) {
            x.pendingPos = 0;
            x.fractionalPos = 0;
            x.speed = x.speedStart;
            x.speedMax = x.speedStart;
            moveAxis(&x);
        }
    } else if (posCopy + delta < x.rightStop) {
        delta = x.rightStop - posCopy;
        if (delta == 0) {
            x.pendingPos = 0;
            x.fractionalPos = 0;
            x.speed = x.speedStart;
            x.speedMax = x.speedStart;
            moveAxis(&x);
        }
    }

    if (delta != 0) {
        x.speed = x.speedManualMove;
        x.speedMax = x.speedManualMove;
        x.continuous = true;
        stepToContinuous(&x, posCopy + delta);
        waitForPendingPosNear0(&x); // ждём только приближения к нулю, не полной остановки
        // Ограничиваем накопление
        if (abs(x.pendingPos) > 5000) {
            x.pendingPos = (x.pendingPos > 0) ? 5000 : -5000;
        }
    }
} else {
      // ===== КНОПКИ / ДЖОЙСТИК =====
      int delta = 0;
      do {
        float step = moveStep;
	if (dro_dia_mode && x.name == 'X') step = step / 2.0; // если диаметральный режим – делим на 2
	float fractionalDelta = step * sign / x.screwPitch * x.motorSteps + x.fractionalPos;
        delta = round(fractionalDelta);
        x.fractionalPos = fractionalDelta - delta;
        if (delta == 0) delta = sign;

	long posCopy = x.pos + x.pendingPos;
	if (posCopy + delta > x.leftStop) {
	    delta = x.leftStop - posCopy;
	    if (delta == 0) {
	        x.pendingPos = 0;
	        x.fractionalPos = 0;
	        x.speed = x.speedStart;
	        x.speedMax = x.speedStart;
	        moveAxis(&x);
	    }
	} else if (posCopy + delta < x.rightStop) {
	    delta = x.rightStop - posCopy;
	    if (delta == 0) {
	        x.pendingPos = 0;
	        x.fractionalPos = 0;
	        x.speed = x.speedStart;
	        x.speedMax = x.speedStart;
	        moveAxis(&x);
	    }
	}

  if (delta != 0) {
    x.continuous = false;
    stepToContinuous(&x, posCopy + delta);
    waitForPendingPos0(&x);
  }

        x.speedMax = getStepMaxSpeed(&x);
        stepToContinuous(&x, posCopy + delta);
        waitForStep(&x);

        if (isContinuousStep()) {
          waitForPendingPosNear0(&x);
        } else {
          x.continuous = false;
          waitForPendingPos0(&x);
          unsigned long delayStart = millis();
          while (millis() - delayStart < timerJogDelay) {
            taskYIELD();
          }
        }
      } while (delta != 0 && (up ? buttonUpPressed : buttonDownPressed));

      x.continuous = false;
      
// === МГНОВЕННАЯ ОСТАНОВКА ДЛЯ ШАГА 1 мм ===
if (isContinuousStep()) {
    x.pendingPos = 0;
    x.fractionalPos = 0;
    x.speed = x.speedStart;
    x.speedMax = x.speedStart;
    x.stepStartUs = micros() + 100000; // блокируем выдачу шагов на 100 мс
    moveAxis(&x); // принудительно применяем остановку
} else {
    waitForPendingPos0(&x);
}

      if (isOn && isJoyActive && mode == MODE_NORMAL) markOrigin();

      if (isOn && mode == MODE_CONE) {
        if (xSemaphoreTake(motionMutex, 100) != pdTRUE) {
          setEmergencyStop(ESTOP_MARK_ORIGIN);
        } else {
          markOrigin();
          xSemaphoreGive(motionMutex);
        }
      }
    } // конец else (кнопки)

    x.movingManually = false;
    if (stepperOn) stepperEnable(&x, false);
    x.speedMax = LONG_MAX;
    taskYIELD();
  }
  vTaskDelete(NULL);
}

void taskMoveA1(void *param) {
  while (emergencyStop == ESTOP_NONE) {

    bool plus = buttonTurnPressed;
    bool minus = buttonGearsPressed;

    if (a1.disabled) {
      taskYIELD();
      continue;
    }
    if (mode != MODE_A1 || (!plus && !minus)) {
      taskYIELD();
      continue;
    }
    a1.movingManually = true;
    a1.speedMax = getStepMaxSpeed(&a1);
    stepperEnable(&a1, true);

    int delta = 0;
    int sign = plus ? 1 : -1;
    do {
      float fractionalDelta = getMoveStepForAxis(&a1) * sign / a1.screwPitch * a1.motorSteps + a1.fractionalPos;
      delta = round(fractionalDelta);
      a1.fractionalPos = fractionalDelta - delta;
      if (delta == 0) delta = sign;

      long posCopy = a1.pos + a1.pendingPos;
      if (posCopy + delta > a1.leftStop) delta = a1.leftStop - posCopy;
      else if (posCopy + delta < a1.rightStop) delta = a1.rightStop - posCopy;
      stepToContinuous(&a1, posCopy + delta);
      waitForStep(&a1);

      if (isContinuousStep()) { // Continuous move
        waitForPendingPosNear0(&a1);
      } else { // Step move (1mm, 0.1mm, etc)
        a1.continuous = false;
        waitForPendingPos0(&a1); // Wait for motor to fully stop
        // This prevents the "Double Jump" on fast A1 axis.
        unsigned long delayStart = millis();
        while (millis() - delayStart < timerJogDelay) { 
          taskYIELD(); 
        }
      }
    } while (plus ? buttonTurnPressed : buttonGearsPressed);
    a1.continuous = false;
    waitForPendingPos0(&a1);
    // Restore async direction.
    if (isOn && mode == MODE_A1) updateAsyncTimerSettings();
    a1.movingManually = false;
    a1.speedMax = LONG_MAX;
    stepperEnable(&a1, false);
    taskYIELD();
  }
  vTaskDelete(NULL);
}

//##### MODES #####
// --- NORMAL MODE ---
/*void modeGearbox() {
  if (z.movingManually) return;
  z.speedMax = LONG_MAX;
  stepToContinuous(&z, posFromSpindle(&z, spindlePosAvg, true));
}*/

void modeGearbox(int dir) {
  if (z.movingManually) return;
  static long startAngle = 0;
  static long startPos = 0;
  static bool synced = false;
  static int lastDir = 0;
  static long lastDupr = 0; // для отслеживания изменения подачи

  bool spindleRunning = (micros() - spindleEncTime < 200000);
  if (!spindleRunning || dir == 0) {
    z.pendingPos = 0;
    z.fractionalPos = 0;
    z.continuous = false;
    z.speed = z.speedStart;
    z.speedMax = z.speedStart;
    synced = false;
    lastDir = 0;
    return;
  }

  // Если подача изменилась – сбрасываем синхронизацию
  if (dupr != lastDupr) {
    synced = false;
    lastDupr = dupr;
  }

  if (dir != lastDir) {
    synced = false;
    lastDir = dir;
  }

  if (!synced) {
    startAngle = spindlePosAvg;
    startPos = z.pos;
    synced = true;
  }

  long relativeSpindle = spindlePosAvg - startAngle;
  long travel = posFromSpindle(&z, relativeSpindle, false) * dir;
  long target = startPos + travel;

// Специальная проверка для левого упора
if (dir > 0 && z.pos >= z.leftStop) {
    z.pendingPos = 0;
    z.fractionalPos = 0;
    z.speed = z.speedStart;
    z.speedMax = z.speedStart;
    return;
}

  if (target > z.leftStop) {
    target = z.leftStop;
    // Если мы уже на упоре – сбрасываем pendingPos, чтобы остановить доводку
    if (z.pos == z.leftStop) {
        z.pendingPos = 0;
        z.fractionalPos = 0;
        z.speed = z.speedStart;
        z.speedMax = z.speedStart;
        return; // выходим, чтобы не вызывать stepToContinuous
    }
} else if (target < z.rightStop) {
    target = z.rightStop;
    if (z.pos == z.rightStop) {
        z.pendingPos = 0;
        z.fractionalPos = 0;
        z.speed = z.speedStart;
        z.speedMax = z.speedStart;
        return;
    }
}

  // ===== УСКОРЕНИЕ FAST В СИНХРОННОМ РЕЖИМЕ =====
  if (joyFastMoveActive && joystickFastMove) {
      long fastSpeed = (long)(z.speedManualMove * joySpeedFactorFastZ);
      if (fastSpeed > fastMaxSpeedZ) fastSpeed = fastMaxSpeedZ;
      z.speedMax = fastSpeed;
      if (z.speed < fastSpeed) z.speed = fastSpeed; // мгновенное ускорение, если убрать будет плавно
  } else {
      z.speedMax = LONG_MAX;
  }
  // ==============================================

  stepToContinuous(&z, target);
}

void modeGearboxX(int dir) {
  if (x.movingManually) return;
  static long startAngle = 0;
  static long startPos = 0;
  static bool synced = false;
  static int lastDir = 0;
  static long lastDupr = 0;

  bool spindleRunning = (micros() - spindleEncTime < 200000);
  if (!spindleRunning || dir == 0) {
    x.pendingPos = 0;
    x.fractionalPos = 0;
    x.continuous = false;
    x.speed = x.speedStart;
    x.speedMax = x.speedStart;
    synced = false;
    lastDir = 0;
    return;
  }

  if (dupr != lastDupr) {
    synced = false;
    lastDupr = dupr;
  }

  if (dir != lastDir) {
    synced = false;
    lastDir = dir;
  }

  if (!synced) {
    startAngle = spindlePosAvg;
    startPos = x.pos;
    synced = true;
  }

  long relativeSpindle = spindlePosAvg - startAngle;
  long travel = posFromSpindle(&x, relativeSpindle, false) * dir;
  long target = startPos + travel;



  if (target > x.leftStop) {
    target = x.leftStop;
    // Если мы уже на упоре – сбрасываем pendingPos, чтобы остановить доводку
    if (x.pos == x.leftStop) {
        x.pendingPos = 0;
        x.fractionalPos = 0;
        x.speed = x.speedStart;
        x.speedMax = x.speedStart;
        return; // выходим, чтобы не вызывать stepToContinuous
    }
} else if (target < x.rightStop) {
    target = x.rightStop;
    if (x.pos == x.rightStop) {
        x.pendingPos = 0;
        x.fractionalPos = 0;
        x.speed = x.speedStart;
        x.speedMax = x.speedStart;
        return;
    }
}

  // ===== УСКОРЕНИЕ FAST В СИНХРОННОМ РЕЖИМЕ =====
  if (joyFastMoveActive && joystickFastMove) {
      long fastSpeed = (long)(x.speedManualMove * joySpeedFactorFastX);
      if (fastSpeed > fastMaxSpeedX) fastSpeed = fastMaxSpeedX;
      x.speedMax = fastSpeed;
     // if (x.speed < fastSpeed) x.speed = fastSpeed; //  мгновенное ускорение, если убрать будет плавно
  } else {
      x.speedMax = LONG_MAX;
  }
  // ==============================================

  stepToContinuous(&x, target);
}

// --- TURN MODE ---
void modeTurn(Axis* main, Axis* aux) {
  if (main->movingManually || aux->movingManually || turnPasses <= 0 || 
      main->leftStop == LONG_MAX || main->rightStop == LONG_MIN || 
      aux->leftStop == LONG_MAX || aux->rightStop == LONG_MIN ||
      dupr == 0 || dupr * opDuprSign < 0 || starts < 1) {
    setIsOnFromLoop(false);
    return;
  }

  // Setup Variables
  // Variables below have to be re-calculated every time because origin can change
  long mainStartStop = opDuprSign > 0 ? main->rightStop : main->leftStop;
  long mainEndStop = opDuprSign > 0 ? main->leftStop : main->rightStop;
  long auxStartStop;
  long auxEndStop;
  long auxSafeDistance;
  static long lastSpindlePos = 0; // New
  static float accumulatedSteps  = 0; // New

  if (mode == MODE_DRILL) {
    // Force X to Centerline (Logical 0)
    auxStartStop = -aux->originPos;
    auxEndStop   = -aux->originPos;
    // Disable X Retraction (Drills only move Z)
    auxSafeDistance = 0;
  } else { // Standard Turning Logic
     auxStartStop = auxForward ? aux->rightStop : aux->leftStop;
    auxEndStop   = auxForward ? aux->leftStop : aux->rightStop;
    auxSafeDistance = (auxForward ? -1 : 1) * SAFE_DISTANCE_DU * aux->motorSteps / aux->screwPitch;
  }
  int effectivePasses = turnPasses;

  // Initial Setup (Run Once)
  if (opIndex == 0) {
    long startOffset = starts == 1 ? 0 : round(SPINDLE_STEPS_FLOAT / starts);
    main->speedMax = main->speedManualMove;
    aux->speedMax = aux->speedManualMove;

    long auxPos = auxStartStop;
    long mainPos = mainStartStop + (opDuprSign > 0 ? -1 : 1);

    switch (opSubIndex) {
      case 0:
        stepToFinal(main, mainPos);
        stepToFinal(aux, auxPos);
        if (main->pos == mainPos && aux->pos == auxPos) {
          opSubIndex = 1;
        }
        break;
      case 1:
        stepToFinal(main, mainStartStop);
        if (main->pos == mainStartStop) {
          opIndex = 1; // Ready
          if (mode == MODE_DRILL) { // --- SAFETY CHECK ---
            opSubIndex = 5; // Wait
            beep();
          } else {
            opSubIndex = 0; // Go
          }
        }
        break;
    }
    return;
  /*if (opSubIndex == 0) {
      stepToFinal(main, mainPos);
      stepToFinal(aux, auxPos);
      if (main->pos == mainPos && aux->pos == auxPos) {
        opSubIndex = 1;
      }
    } else if (opSubIndex == 1) {
      stepToFinal(main, mainStartStop);
      if (main->pos == mainStartStop) {
        opIndex = 1; // Ready
        if (mode == MODE_DRILL) { // --- SAFETY CHECK ---
          opSubIndex = 5; // Wait
          beep();
        } else {
          opSubIndex = 0; // Go
        }
      }
    }
    return;*/
  } else if (opIndex <= effectivePasses * starts) {
    // Calculate Depth
    // For threading, use quadratic (fraction*fraction) to reduce load on deeper cuts
    float fraction = (effectivePasses - ceil(opIndex / float(starts))) / effectivePasses ;
    //if (mode == MODE_THREAD) fraction = fraction * fraction; // NO Bolt Mode
    if (mode == MODE_THREAD || (mode == MODE_BOLT_WIZ && boltWiz.phase == 3)) fraction = fraction * fraction; 
    long auxPos = auxEndStop - (auxEndStop - auxStartStop) * fraction;

    // Normal: Always Full Depth (mainEndStop). 
    long currentZTarget = mainEndStop;
    if (mode == MODE_DRILL) { // Drill: Calculate peck depth
      float zFraction = (float)opIndex / (float)effectivePasses;
      currentZTarget = mainStartStop + (mainEndStop - mainStartStop) * zFraction;
    }

    // DETECT FEED CHANGE & HANDLE THREADING SAFETY 
    if (dupr != opDupr) {
      if (mode == MODE_THREAD || (mode == MODE_BOLT_WIZ && boltWiz.phase == 3)) {
        setIsOnFromLoop(false); // Abort if threading!
        return;
      }
      opDupr = dupr; // Accept the new feed rate for turning/facing
    }
    // State Machine
    switch (opSubIndex) {
      case 0: // Infeed (Move X)
        stepToFinal(aux, auxPos);
        if (aux->pos == auxPos) {
          opSubIndex = 1;
          long startOffset = starts == 1 ? 0 : round(SPINDLE_STEPS_FLOAT / starts);
          spindlePosSync = spindleModulo(spindlePosGlobal - spindleFromPos(main, main->posGlobal) + startOffset * (opIndex - 1));
          return; // Instead of jumping to the next step, let spindlePosSync get to 0 first.
        }
        break;
      case 1: // Wait for Sync
        if (spindlePosSync == 0) {
          //markOrigin(); // Original
          // Initialize Accumulators
          lastSpindlePos = spindlePosAvg; // New
          accumulatedSteps  = 0; // New
          main->speedMax = LONG_MAX;
          opSubIndex = 2;
        }
        break;
      case 2: { // The Cut - Support for Tapered Threading
        // THE INCREMENTAL MATH
        // How many pulses did the spindle move since the last loop?
        long relativeSpindle = spindlePosAvg - lastSpindlePos; // New
        lastSpindlePos = spindlePosAvg; // New
        float stepsDelta = (float)relativeSpindle * main->motorSteps / main->screwPitch / SPINDLE_STEPS_FLOAT * dupr * starts;
        accumulatedSteps  += stepsDelta; // New
        long mainTargetPos = mainStartStop + (long)accumulatedSteps; // New
        //long mainTargetPos = posFromSpindle(main, spindlePosAvg, true); // Original
        long auxTargetPos = auxPos;
        // Taper Logic
        //if (mode == MODE_THREAD && optionThreadTaper && coneRatio != 0) { // NO Bolt Mode
        if ((mode == MODE_THREAD || (mode == MODE_BOLT_WIZ && boltWiz.phase == 3)) && optionThreadTaper && coneRatio != 0) {
          float coneEffectRatio = -coneRatio / 2 / main->motorSteps * aux->motorSteps / aux->screwPitch * main->screwPitch * (auxForward ? 1 : -1);
          auxTargetPos = auxPos + round(accumulatedSteps * coneEffectRatio); // New
          //auxTargetPos = auxPos + round(mainTargetPos * coneEffectRatio); // Original
        }
        // --- DRILL MODE CLAMPING ---
        // Ensure Z stops at currentZTarget (Peck depth OR Full depth)
        bool movingPositive  = (mainEndStop > mainStartStop);
        if (movingPositive ) {
          if (mainTargetPos > currentZTarget) mainTargetPos = currentZTarget;
        } else {
          if (mainTargetPos < currentZTarget) mainTargetPos = currentZTarget;
        }
        // Clamp Aux Limits
        if (auxTargetPos > aux->leftStop) auxTargetPos = aux->leftStop;
        if (auxTargetPos < aux->rightStop) auxTargetPos = aux->rightStop;

        stepToContinuous(main, mainTargetPos);
        stepToContinuous(aux, auxTargetPos);

        // Normal/Thread: Did we reach the end? (currentZTarget == mainEndStop)
        // Drill: Did we reach the peck depth? (currentZTarget == calculated peck)
        bool zFinished = (main->pos == currentZTarget);
        // Tapered Threading Only: We stop if X reaches the geometric end of the cone.
        bool xFinished = false;
        if ((mode == MODE_THREAD || (mode == MODE_BOLT_WIZ && boltWiz.phase == 3)) && coneRatio != 0) {
          long xLimit = (opDuprSign > 0 ? auxStartStop : auxEndStop);
          if (aux->pos == xLimit) xFinished = true;
        }
        if (zFinished || xFinished) {
          opSubIndex = 3;
        }
        break;
      } 
      case 3: { // Retract
        bool isThreading = (mode == MODE_THREAD || (mode == MODE_BOLT_WIZ && boltWiz.phase == 3));      
        long retPos = (isThreading ? auxStartStop : auxPos) + auxSafeDistance;
        stepToFinal(aux, retPos);
        if (aux->pos == retPos) {
           opSubIndex = 4;
        }
        break;
      }
      case 4: { // Return Z
        main->speedMax = main->speedManualMove;
        // Overstep by 1 so that "main" backlash is taken out before "opSubIndex == 2".
        long mainPos = mainStartStop + (opDuprSign > 0 ? -1 : 1);
        stepToFinal(main, mainPos);

        if (main->pos == mainPos) {
          stepToFinal(main, mainStartStop);
          if (optionAutoCut || forceWizardAutoCycle) {
            opSubIndex = 0;
            opIndex += starts;
          } else {
            opIndex += starts; 
            opSubIndex = 5;
          }
        }
        break;
      }
      case 5: // Wait for User
        if (opIndexAdvanceFlag) {
          opIndexAdvanceFlag = false;
          opSubIndex = 0;    
        }
        break;
    }
  } else { // Finish
    main->speedMax = main->speedManualMove;
    long auxPos = auxStartStop;
    long mainPos = mainStartStop;
    stepToFinal(main, mainPos);
    stepToFinal(aux, auxPos);
    if (main->pos == mainPos && aux->pos == auxPos) {
      setIsOnFromLoop(false);
      beep();
    }
  }
}

// --- CONE MODE ---
void modeCone() {
  bool useAuto = optionConeAuto || mode == MODE_CONE_WIZ;

  if (!useAuto) { // Legacy logic 
    if (z.movingManually || x.movingManually || coneRatio == 0 ||
        z.leftStop == LONG_MAX || z.rightStop == LONG_MIN) return; 

    static bool firstPlungeDone = false; 
    // If the ELS is turned OFF, reset the safety flag so it's ready for the next part
    if (!isOn) {
      firstPlungeDone = false;
      return; // Exit early
    }
    // Calculate the Ratio and the total geometry
    // Only opDuprSign > 0 available R->L
    float stepsRatio = abs((coneRatio / 2.0) * (x.motorSteps / x.screwPitch) / (z.motorSteps / z.screwPitch));
    long zFullLength = abs(z.leftStop - z.rightStop);
    long xFullDepth = round(zFullLength * stepsRatio);

    x.speedMax = LONG_MAX;
    z.speedMax = LONG_MAX;

    // Carriage follows the spindle encoder pulses. 
    long spindle = spindlePosAvg;
    long spindleMin = LONG_MIN;
    long spindleMax = LONG_MAX;

    if (z.leftStop != LONG_MAX) (dupr > 0 ? spindleMax : spindleMin) = spindleFromPos(&z, z.leftStop);
    if (z.rightStop != LONG_MIN) (dupr > 0 ? spindleMin : spindleMax) = spindleFromPos(&z, z.rightStop);
    if (spindle > spindleMax) spindle = spindleMax;
    else if (spindle < spindleMin) spindle = spindleMin;
    // This is where Z *wants* to be based on the spindle
    long zTarget = posFromSpindle(&z, spindle, true);
    // We anchor everything to x.rightStop (The Part Surface/Wall)
    long zStartStop = z.rightStop; // The Face
    long xStartStop = x.rightStop; // The Finish Surface (OD or ID)
    long zDistFromFace = zTarget - zStartStop;
    long currentTaperOffset = round(zDistFromFace * stepsRatio);
    // Instead of slaving X to Z, we slave BOTH to the Taper Bar.
    // Calculate the X target for that Z position.
    long xTarget = xStartStop + xFullDepth - (currentTaperOffset * (auxForward ? 1.0 : -1.0));
    // Final Clamping & Safety
    if (x.leftStop != LONG_MAX && xTarget > x.leftStop) xTarget = x.leftStop;
    if (x.rightStop != LONG_MIN && xTarget < x.rightStop) xTarget = x.rightStop;
    // SYNC REVERSE: Angle Preservation 
    // If X hit a limit, we must re-calculate Z so the tool doesn't cut a straight line
    if (xTarget == x.leftStop || xTarget == x.rightStop) {
      // Z_dist = (X_actually_moved) / stepsRatio
      long xMoved = abs(xTarget - (xStartStop + xFullDepth));
      zTarget = zStartStop + round((float)xMoved / stepsRatio);
    }
    if (!firstPlungeDone) {
      // Force X to move to the starting plunge depth first
      stepToFinal(&x, xTarget);
      // Wait until X is physically at the depth before allowing Z to move
      if (x.pos == xTarget && x.pendingPos == 0) firstPlungeDone = true;
      // Return here so the Z-Axis command below is NOT reached yet
      return; 
    }
    // This part only runs once firstPlungeDone is true
    // Execute
    stepToContinuous(&z, zTarget);
    stepToContinuous(&x, xTarget);
    return; 
  } // End Legacy logic

  // AUTOMATED MODE (Passes)
  // Since we are now always using the automated approach, we MUST have stops defined.
  if (z.movingManually || x.movingManually || coneRatio == 0 ||
      z.leftStop == LONG_MAX || z.rightStop == LONG_MIN || 
      x.leftStop == LONG_MAX || x.rightStop == LONG_MIN ||
      dupr == 0 || /*dupr != opDupr || */dupr * opDuprSign < 0) {
    setIsOnFromLoop(false);
    return; 
  }  

  // Z logic (Direction Aware)  
  long zStartStop = opDuprSign > 0 ? z.rightStop : z.leftStop;
  long zEndStop = opDuprSign > 0 ? z.leftStop : z.rightStop;
  // X Start/End depends on Internal vs External (auxForward)
  long xStartStop = auxForward ? x.rightStop : x.leftStop;
  long xEndStop = auxForward ? x.leftStop : x.rightStop;
  // Safe Retract Distance (0.5mm away from cut)
  long xSafeDistance = (auxForward ? -1 : 1) * SAFE_DISTANCE_DU * (x.motorSteps / x.screwPitch);
  // Correct Retract Target (Absolute Position)
  long xSafeRetract = xStartStop + xSafeDistance;
  /// Slope is always positive; direction is handled by the math later
  float stepsRatio = abs(coneRatio / 2.0 * (x.motorSteps / x.screwPitch) / (z.motorSteps / z.screwPitch));
  long zFullLength = abs(zEndStop - zStartStop);
  long xFullDepth = round(zFullLength * stepsRatio);

  static long coneStartAngle = 0;

  long zDeepStop = zEndStop;

  if (opIndex == 0) { // Initial Setup
    z.speedMax = z.speedManualMove;
    x.speedMax = x.speedManualMove;
    if (!auxForward && opDuprSign < 0) {
      stepToFinal(&z, zDeepStop); 
      stepToFinal(&x, xSafeRetract); // Start retracted      
      if (z.pos == zDeepStop && z.pendingPos == 0 &&
          x.pos == xSafeRetract && x.pendingPos == 0) {
        opIndex = 1;
        opSubIndex = 0;
      }
    } else {
      stepToFinal(&z, zStartStop);
      stepToFinal(&x, xSafeRetract); // Start retracted
      if (z.pos == zStartStop && z.pendingPos == 0 && 
          x.pos == xSafeRetract && x.pendingPos == 0) {
        opIndex = 1;
        opSubIndex = 0;
      }
    }
    return; 
  } else if (opIndex <= turnPasses) {
    float passRatio = (float)opIndex / (float)turnPasses;    
    // Calculate how far Z plunges into the face for this pass
    long zCurrentPassLength = round(zFullLength * passRatio);
    // Calculate how deep X needs to go to meet the taper line for this Z-length
    long xCurrentPassDepth = round(xFullDepth * passRatio);

    // Based on that X-depth, how long does the Z-axis travel?
    long zPassTravel = 0;
    if (stepsRatio > 0.00001) {
        zPassTravel = round((float)xCurrentPassDepth / stepsRatio);
    }
    // Safety clamp to ensure we never calculate a pass longer than the part
    if (zPassTravel > zFullLength) zPassTravel = zFullLength;

    // This is the absolute Z coordinate for the END of THIS specific pass
    long zPassTarget = 0;
    if (!auxForward && opDuprSign < 0) zPassTarget = zDeepStop - (zPassTravel * opDuprSign);
    else zPassTarget = zStartStop - (zPassTravel * opDuprSign);

    // Z starts deep and moves BACK to the Face
    long zDeepStart = zDeepStop - (zPassTravel * opDuprSign);

    // UNIFIED STATE MACHINE
    switch (opSubIndex) {
      case 0: { // Infeed: Move X to cut depth
        x.speedMax = x.speedManualMove;
        z.speedMax = z.speedManualMove;

        long xPlungeTarget = 0;
        // Sequence the plunge based on direction
        if (!auxForward && opDuprSign < 0) {
          // Internal Pull-Out: Move Z deep first, then plunge X
          stepToFinal(&z, zDeepStart);
          if (z.pos == zDeepStart && z.pendingPos == 0) {
            opSubIndex = 1;
          }
        } else {
          xPlungeTarget = xStartStop + (xCurrentPassDepth * (auxForward ? 1 : -1));
          // Standard (External / Internal Pos): Plunge X first at the face
          stepToFinal(&x, xPlungeTarget);
          if (x.pos == xPlungeTarget && x.pendingPos == 0) {
            opSubIndex = 1;
          }
        }
        break;
      }
      case 1: { // SPINDLE CHECK
        // Check if pulses received in last 100ms
        bool spindleIsRunning = (micros() - spindleEncTime < 100000); 
        if (spindleIsRunning) {
          //markOrigin(); 
          coneStartAngle = spindlePosAvg; 
          z.speedMax = LONG_MAX;
          x.speedMax = LONG_MAX;
          opSubIndex = 2; // Start Cut
        }
        break;
      }
      case 2: { // Cut: Move Z and X synchronously
        long relativeSpindle = spindlePosAvg - coneStartAngle;
        long zTravel = posFromSpindle(&z, relativeSpindle, false);
        // Calculate Z position. 
        long zInstant = 0;
        long zPassTarget = 0;
        long xTarget = 0;
        if (!auxForward && opDuprSign < 0) {
          // INTERNAL PULL-OUT (Parallel Roughing)
          // Z starts deep and moves BACK to the Face
          zInstant = zDeepStart + zTravel; // Subtracts travel as it moves right
          zPassTarget = zDeepStop; // The Face
          if (zInstant < zPassTarget) zInstant = zPassTarget; // Clamp to Face
          // X Math: X feeds outward as Z moves to face
          long zProgressFromDeep = abs(zInstant - zDeepStart);
          long xCurrentCut = round(zProgressFromDeep * stepsRatio);
          xTarget = xStartStop - xCurrentCut; 
        } else {
          // STANDARD (Parallel Roughing)
          zInstant = zStartStop + zTravel;
          zPassTarget = zStartStop + (zPassTravel * opDuprSign);
          if (opDuprSign > 0) { 
            if (zInstant > zPassTarget) zInstant = zPassTarget; 
          } else { 
            if (zInstant < zPassTarget) zInstant = zPassTarget; 
          }
          // Legacy Math
          long zProgress = abs(zInstant - zStartStop);
          long xCurrentCut = round(zProgress * stepsRatio);
          if (auxForward) { // External |__/ and \__| 
            xTarget = xStartStop + xCurrentPassDepth - xCurrentCut;
          } else if (!auxForward && opDuprSign > 0) { // Internal |--\ R->L
            xTarget = xStartStop - xCurrentPassDepth + xCurrentCut;
          }
        }
        // Clamp to physical limits
        if (x.leftStop != LONG_MAX && xTarget > x.leftStop) xTarget = x.leftStop;
        if (x.rightStop != LONG_MIN && xTarget < x.rightStop) xTarget = x.rightStop;
        // Move
        stepToContinuous(&z, zInstant);
        stepToContinuous(&x, xTarget);

        if (z.pos == zPassTarget && z.pendingPos == 0) opSubIndex = 3;
        break;
      }
      case 3: { // Retract
        x.speedMax = x.speedManualMove;
        stepToFinal(&x, xSafeRetract);
        if (x.pos == xSafeRetract && x.pendingPos == 0) opSubIndex = 4;
        break;
      }
      case 4: { // Return Z
        z.speedMax = z.speedManualMove;
        // For Internal Negative, the cut finished at the Face (zDeepStop). 
        // We stay at the face so Case 0 can plunge to the correct Z depth for the next pass.
        // For all other modes, we must return to zStartStop (The Face).
        long zReturnTarget = (!auxForward && opDuprSign < 0) ? zDeepStop : zStartStop;
        stepToFinal(&z, zReturnTarget);
        if (z.pos == zReturnTarget && z.pendingPos == 0) {
          if (optionAutoCut || forceWizardAutoCycle) {
            opSubIndex = 0;
            opIndex++;
          } else { 
            opIndex++;
            opSubIndex = 5;
          }
        }
        break;
      }
      case 5: // Wait for User
        if (opIndexAdvanceFlag) {
         opIndexAdvanceFlag = false;
          opSubIndex = 0;    
        }
        break;
    }
  } else { // All passes complete
    z.speedMax = z.speedManualMove;
    x.speedMax = x.speedManualMove;
    // Always retract X to a safe diameter FIRST
    stepToFinal(&x, xSafeRetract);
    // Only move Z when X is safe
    if (x.pos == xSafeRetract && x.pendingPos == 0) {
      // Determine the final safe resting place for Z
      // For Internal Negative, we are already at the face (zEndStop). Stay there!
      // For all others, we return to the starting face (zStartStop).
      long zFinalPos = (!auxForward && opDuprSign < 0) ? zEndStop : zStartStop;
      stepToFinal(&z, zFinalPos);
    }
    // Turn off when both are home
    long zFinalCheck = (!auxForward && opDuprSign < 0) ? zEndStop : zStartStop;
    if (z.pos == zFinalCheck && z.pendingPos == 0 && 
        x.pos == xSafeRetract && x.pendingPos == 0) {
      setIsOnFromLoop(false);
      beep();
    }
  }
}

// --- CUT MODE ---
void modeCut() {
  if (x.movingManually || turnPasses <= 0 || 
      x.leftStop == LONG_MAX || x.rightStop == LONG_MIN || 
      dupr == 0 || dupr * opDuprSign < 0) {
    setIsOnFromLoop(false);
    return; 
  }

  long startStop = opDuprSign > 0 ? x.rightStop : x.leftStop;
  long endStop = opDuprSign > 0 ? x.leftStop : x.rightStop;

  if (opIndex == 0) { // Move to back limit.
    long xPos = startStop;  
    x.speedMax = x.speedManualMove;
    stepToFinal(&x, xPos);
    if (x.pos == xPos) {
      opIndex = 1;
      opSubIndex = 0;
    }
  } else if (opIndex <= turnPasses) {
    switch (opSubIndex) {
      case 0: // Set spindlePos and x.pos in sync.
        spindlePosAvg = spindlePos = spindleFromPos(&x, x.pos);
        opSubIndex = 1;
        break;
      case 1: { // Doing the pass cut.
        x.speedMax = LONG_MAX;
        long endPos = endStop - (endStop - startStop) / turnPasses * (turnPasses - opIndex);
        long xPos = posFromSpindle(&x, spindlePosAvg, true);
        if (dupr > 0 && xPos > endPos) xPos = endPos;
        else if (dupr < 0 && xPos < endPos) xPos = endPos;
        stepToContinuous(&x, xPos);
        if (x.pos == endPos) {
          opSubIndex = 2;
        }
        break;
      }
      case 2: { // Returning to start.
        x.speedMax = x.speedManualMove;
        stepToFinal(&x, startStop);
        if (x.pos == startStop) {
          if (optionAutoCut || forceWizardAutoCycle) {
            opSubIndex = 0;
            opIndex++;
          } else { 
            opIndex++;
            opSubIndex = 3;
          }
        }
        break;
      }
      case 3: // Wait for User
        if (opIndexAdvanceFlag) {
          opIndexAdvanceFlag = false;
          opSubIndex = 0;    
        }
        break;
    }
  } else {
    setIsOnFromLoop(false);
    beep();
  }
}

// --- ELLIPSE MODE ---
void modeEllipse(Axis* main, Axis* aux) {
  if (main->movingManually || aux->movingManually || turnPasses <= 0 ||
      main->leftStop == LONG_MAX || main->rightStop == LONG_MIN ||
      aux->leftStop == LONG_MAX || aux->rightStop == LONG_MIN ||
      main->leftStop == main->rightStop || aux->leftStop == aux->rightStop ||
      dupr == 0 || dupr * opDuprSign < 0 || dupr != opDupr) {
    setIsOnFromLoop(false);
    return;
  }
  
  // Setup Variables
  long mainStartStop = opDuprSign > 0 ? main->rightStop : main->leftStop;
  long mainEndStop = opDuprSign > 0 ? main->leftStop : main->rightStop;
  // X Logic: Match modeTurn (Direction Aware)
  long auxStartStop = auxForward ? aux->rightStop : aux->leftStop;
  long auxEndStop   = auxForward ? aux->leftStop : aux->rightStop;  
  // Safe Distance (Standard)
  long auxSafeDistance = (auxForward ? -1 : 1) * SAFE_DISTANCE_DU * aux->motorSteps / aux->screwPitch;
  long auxSafeRetract = auxStartStop + auxSafeDistance;
  // Static variable for Ellipse Start
  static long ellipseStartAngle = 0;
  long zTarget = (!auxForward && opDuprSign < 0) ? mainEndStop : mainStartStop;

  main->speedMax = main->speedManualMove;
  aux->speedMax = aux->speedManualMove;

  if (opIndex == 0) { // Initial Setup
    if (auxForward) { // EXTERNAL
      // Move Z to Start (Clear the face)
      stepToFinal(main, mainStartStop);
      // Only move X to Start (Plunge) when Z is safe
      if (main->pos == mainStartStop && main->pendingPos == 0) {
        stepToFinal(aux, auxStartStop);
      }
    } else { // INTERNAL
      // Move X to Safe Retract (Clear the wall before entering bore)
      stepToFinal(aux, auxSafeRetract);
      // Only move Z into the hole when X is safe
      if (aux->pos == auxSafeRetract && aux->pendingPos == 0) {
        stepToFinal(main, zTarget);
      }
    }
    // When both are at their safe starting positions for Pass 1
    // (Note: For Internal, X is currently at auxSafeRetract, 
    // it will move to the actual auxStartStop in opSubIndex 0)
    if (main->pos == zTarget && 
       (auxForward ? aux->pos == auxStartStop : aux->pos == auxSafeRetract)) {
      opIndex = 1;
      opSubIndex = 0; // This will trigger X to plunge to depth for Pass 1
    }
    return;
  } else if (opIndex <= turnPasses) { // The Loop
    // Calculate Progress (0.0 to 1.0) for PASSES
    float passRatio = (float)opIndex / (float)turnPasses; 
    // Calculate Deltas
    long mainDelta = mainEndStop - mainStartStop;
    long auxDelta = auxEndStop - auxStartStop;
    long spindleDelta = spindleFromPos(main, mainDelta);
    switch (opSubIndex) {
      case 0: { // Move X to Start
        stepToFinal(aux, auxStartStop);
        if (aux->pos == auxStartStop && aux->pendingPos == 0) {
          opSubIndex = 1;
        }
        break;
      }
      case 1: { // Move Z to Start
        stepToFinal(main, zTarget);
        if (main->pos == zTarget && main->pendingPos == 0) {
          opSubIndex = 2;
          ellipseStartAngle = spindlePos; // Capture Start Angle
        }
        break;
      }
      case 2: { // The Cut (Interpolation)
        // Calculate Progress 'p' (0.0 to 1.0)
        long relativeSpindle = spindlePos - ellipseStartAngle;
        float p = 0;
        if (abs((float)spindleDelta) > 0) p = abs((float)relativeSpindle) / abs((float)spindleDelta);
        if (p > 1.0) p = 1.0;
        float mainCoeff = 0;
        float auxCoeff = 0;
        // Curve A: Sine Shape (Starts Slow, Ends Fast)
        float curveA = cos(HALF_PI * (3.0 + p));
        // Curve B: Versine Shape (Starts Fast, Ends Slow)
        float curveB = 1.0 + sin(HALF_PI * (p - 1.0));
        // Curve C: Std Sine (Starts Fast, Ends Slow)
        float curveC = sin(HALF_PI * p);
        // Curve D: Std Cos Inv (Starts Slow, Ends Fast)
        float curveD = 1.0 + sin(HALF_PI * (3.0 + p));
        // --- APPLY LOGIC FROM YOUR DATA TABLE ---
        if (auxForward) { // EXTERNAL
          if (ellipseShape == 0) { // SPHERE EXTERN
            mainCoeff = curveA; 
            auxCoeff = curveD;
          } else { // RADIUS EXTERN
            mainCoeff = curveB;
            auxCoeff = curveC;
          }
        } else { // INTERNAL
          if (opDuprSign < 0) { // --- NEGATIVE Z (Left-to-Right / Pulling Out) ---
            if (ellipseShape == 0) { // SPHERE INTERN NEGATIVE
              mainCoeff = curveB;
              auxCoeff = curveC;
            } else { // RADIUS INTERN NEGATIVE
              mainCoeff = curveA;
              auxCoeff = curveD;
            }
          } else {
            if (ellipseShape == 0) { // SPHERE INTERN POSITIVE
              mainCoeff = curveA;
              auxCoeff = curveD;
            } else { // RADIUS INTERN POSITIVE
              mainCoeff = curveB;
              auxCoeff = curveC;
            }
          }
        }
        // --- CALCULATE "ONION SKIN" POSITIONS ---
        // Scale Z-Movement for this specific pass (The "Onion" Logic)
        long currentMainDelta = ellipseCut == 0 ? round(mainDelta * passRatio) : mainDelta;
        long currentAuxDelta = round(auxDelta * passRatio);

        long newMainPos = 0;
        long newAuxPos = 0;
        // Calculate Positions
        // Formula: TargetEnd - ScaledDelta + (ScaledDelta * Coeff)
        if(!auxForward && opDuprSign < 0) { // Internal Negative (pull-out)
          newMainPos = mainEndStop - currentMainDelta + round(currentMainDelta * mainCoeff);
          newAuxPos = auxStartStop + round(currentAuxDelta * auxCoeff);
        } else if (!auxForward && opDuprSign > 0) { // Internal Positive
          newMainPos = mainStartStop + round(currentMainDelta * mainCoeff);
          newAuxPos = auxStartStop + currentAuxDelta - round(currentAuxDelta * auxCoeff);
        } else { // External (Standard)
          newMainPos = mainEndStop - currentMainDelta + round(currentMainDelta * mainCoeff);
          newAuxPos = auxStartStop + round(currentAuxDelta * auxCoeff);
        }

        stepToContinuous(main, newMainPos);
        stepToContinuous(aux, newAuxPos);

        if (p >= 1.0 && main->pos == newMainPos && aux->pos == newAuxPos) {
          opSubIndex = 3;
        }
        break;
      }
      case 3: { // Retract
        stepToFinal(aux, auxSafeRetract);
        if (aux->pos == auxSafeRetract && aux->pendingPos == 0) {
          opSubIndex = 4;
        }
        break;
      }
      case 4: { // Return Z
        main->speedMax = main->speedManualMove;
        stepToFinal(main, mainStartStop);
        if (main->pos == mainStartStop) {
          if (optionAutoCut || forceWizardAutoCycle) { 
            opSubIndex = 0;
            opIndex++;
          } else { 
            opIndex++; 
            opSubIndex = 5; 
          }
        }
        break;
      }
      case 5: // Wait
        if (opIndexAdvanceFlag) { 
          opIndexAdvanceFlag = false; 
          opSubIndex = 0; 
        }
        break;
    }
  } else { // Finish  
    main->speedMax = main->speedManualMove;
    stepToFinal(main, mainStartStop);
    stepToFinal(aux, auxStartStop);
    if (main->pos == mainStartStop && main->pendingPos == 0 &&
        aux->pos == auxStartStop && aux->pendingPos == 0) {
      setIsOnFromLoop(false);
      beep();
    }
  }
}

// --- GRIND MODE ---
void modeGrind() {
  if (z.movingManually || x.movingManually || turnPasses <= 0 ||
      z.leftStop == LONG_MAX || z.rightStop == LONG_MIN ||
      x.leftStop == LONG_MAX || x.rightStop == LONG_MIN ||
      dupr == 0 || dupr * opDuprSign < 0) {
    setIsOnFromLoop(false);
    return; 
  }  
  // Define the boundaries for this operation.
  long zStart = z.rightStop; // e.g., Z=0
  long zEnd = z.leftStop;    // e.g., Z=-50
  long xStart = auxForward ? x.rightStop : x.leftStop; // e.g., X=10 (away from part)
  long xEnd = auxForward ? x.leftStop : x.rightStop;   // e.g., X=8 (final depth)
  // Set the movement speed. Grinding is asynchronous, so we use a manual move speed.
  // You could later make this a separate configurable variable.
  z.speedMax = z.speedManualMove;
  x.speedMax = x.speedManualMove;

  // If coneRatio is 0 (set in menu), this becomes 0, resulting in a straight grind.
  float stepsRatio = 0;
  if (optionGrindTaper && coneRatio != 0) {
    stepsRatio = (coneRatio / 2.0) * (x.motorSteps / x.screwPitch) / (z.motorSteps / z.screwPitch) * (auxForward ? -1 : 1);
  }

  if (opIndex == 0 && opSubIndex != 3) {
    // Move to start positions immediately
    stepToFinal(&z, zStart);
    stepToFinal(&x, xStart);
    
    // Check if we have arrived
    if (z.pos == zStart && x.pos == xStart) {
      grindDirectionForward = true; // Ensure we start fresh
      opIndex = 1; // Set to "Pass 1" immediately
      if (optionAutoCut) {
        opSubIndex = 0; // Start Infeed
      } else {
        opSubIndex = 3; // Wait (Display will now show "Pass 1")
      }
    }
    return; // Done for this cycle, next cycle starts Pass 1
  } else if (opIndex <= turnPasses) { // opIndex tracks the current INFEED pass number (1 to turnPasses)
    // Only proceed if buttonOnOffPress set the flag while we were in Case 3  
    // Calculate the target X depth for the current infeed pass
    long xCurrentDepth = xStart + (xEnd - xStart) / (float)turnPasses * opIndex;

    switch (opSubIndex) {
      case 0: { // INFEED
        // Move X axis to the current depth for this pass.
        stepToFinal(&x, xCurrentDepth);
        if (x.pos == xCurrentDepth) {
          opSubIndex = 1; // Infeed complete, advance to the grinding stage.
        }
        break;
      }
      case 1: { // SPINDLE CHECK
        // Check if pulses received in last 100ms
        bool spindleIsRunning = (micros() - spindleEncTime < 100000); 
        if (spindleIsRunning) opSubIndex = 2; // Spindle OK, proceed to Cut
        break;
      }
      case 2: { // GRINDING PASS (bidirectional)
        long zTarget = grindDirectionForward ? zEnd : zStart;
        // Determine where X should be when Z gets there
        // Base position is the current Infeed Depth.
        // Add the Taper Offset based on how far Z is moving from its start.
        long xTarget = xCurrentDepth;

        if (optionGrindTaper && stepsRatio != 0) { // Calculate Taper Target
          long zDistFull = zTarget - zStart; // Total length of pass
          long xOffset = round(zDistFull * stepsRatio);
          xTarget = xCurrentDepth + xOffset;
        } 
        // Calculate the distance each axis needs to travel NOW
        long zTravel = abs(zTarget - z.pos);
        long xTravel = abs(xTarget - x.pos);
        // Base speed is Z Manual Speed
        z.speedMax = z.speedManualMove;
        if (zTravel > 0 && xTravel > 0) {
          // Calculate proportion: How much slower should X be?
          float ratio = (float)xTravel / (float)zTravel;
          // Set X speed proportional to Z speed
          x.speedMax = z.speedManualMove * ratio;
          // Safety checks
          if (x.speedMax < 5) x.speedMax = 5; // Minimum speed to prevent stall
          if (x.speedMax > x.speedManualMove) x.speedMax = x.speedManualMove; // Cap at max
        } else {
          // If only one axis moves, let it run full speed
          x.speedMax = x.speedManualMove;
        }
        // Command the continuous move for both axes.
        stepToContinuous(&z, zTarget);
        stepToContinuous(&x, xTarget);

        // Check if the Z-axis has reached its target for this pass.
        if (z.pos == zTarget) {
          // The pass is complete. Flip the direction for the next pass.
          grindDirectionForward = !grindDirectionForward;
          // If full cycle complete:
          if (grindDirectionForward == true) { 
            if (optionAutoCut) {
              opSubIndex = 0;
              opIndex++;
            } else {
              opIndex++; 
              opSubIndex = 3; // Go to Wait State
            }
          }
        }
        break;
      }
      case 3: // Wait for User
        if (opIndexAdvanceFlag) {
          opIndexAdvanceFlag = false; 
          opSubIndex = 0;            
        }
        break;
    }
  } else { // All passes are complete.
    // Retract the X-axis to a safe starting position.
    stepToFinal(&x, xStart);
    if (x.pos == xStart) {
      // Ensure Z is also back at its start before finishing.
      stepToFinal(&z, zStart);
      if (z.pos == zStart) {
        setIsOnFromLoop(false); // Operation complete.
        beep();
      }
    }
  }
}

// --- SHAPE MODE ---
void modeShape(Axis* main, Axis* aux) {
  if (main->movingManually || aux->movingManually || turnPasses <= 0 || 
    main->leftStop == LONG_MAX || main->rightStop == LONG_MIN || 
    aux->leftStop == LONG_MAX || aux->rightStop == LONG_MIN ||
    dupr == 0 || dupr * opDuprSign < 0) {
    setIsOnFromLoop(false);
    return; 
  }  
  // Note: Scraping usually pushes (Right->Left), but can pull.
  long mainStartStop = opDuprSign > 0 ? main->rightStop : main->leftStop;
  long mainEndStop = opDuprSign > 0 ? main->leftStop : main->rightStop;
  long auxStartStop = auxForward ? aux->rightStop : aux->leftStop;
  long auxEndStop = auxForward ? aux->leftStop : aux->rightStop;
  long auxSafeDistance = (auxForward ? -1 : 1) * SAFE_DISTANCE_DU * aux->motorSteps / aux->screwPitch;
  
  float stepsRatio = 0;
  if (optionShapeTaper && coneRatio != 0) {
    stepsRatio = (coneRatio / 2.0) * (aux->motorSteps / aux->screwPitch) / (main->motorSteps / main->screwPitch) * (auxForward ? -1 : 1);
  }

  if (opIndex == 0) {
    main->speedMax = main->speedManualMove;
    aux->speedMax = aux->speedManualMove;

    long auxPos = auxStartStop;
    long mainPos = mainStartStop; // Start exactly at the limit
    
    stepToFinal(main, mainPos);
    stepToFinal(aux, auxPos);
    
    if (main->pos == mainPos && aux->pos == auxPos) {
      opIndex = 1;
      opSubIndex = 6;
      beep();
    }
  } else if (opIndex <= turnPasses) { // 4. The Loop
    // Calculate Depth
    long auxPos = auxEndStop - (auxEndStop - auxStartStop) / (float)turnPasses * (turnPasses - opIndex);

    switch (opSubIndex) {
      case 0: { // Infeed (X)
        stepToFinal(aux, auxPos);
        if (aux->pos == auxPos) {
          opSubIndex = 1;
        }
        break;
      }
      case 1: { // SAFETY GATE (Check Spindle Stopped)
          // Check if pulses received in last 100ms
          bool spindleIsRunning = (micros() - spindleEncTime < 100000);
          if (!spindleIsRunning) { // Spindle is STOPPED. Safe to cut.
             opSubIndex = 2;
          }
          // If spindle is running, we wait here endlessly until it stops.
        break;
      }  
      case 2: { // The Cut (Z)
        long mainTarget = mainEndStop;
        long auxTarget = auxPos;
        // Calculate Taper Target
        if (optionShapeTaper && stepsRatio != 0) {
          long mainDist = mainTarget - main->pos;
          long auxOffset = round(mainDist * stepsRatio);
          auxTarget = auxPos + auxOffset;
        }
        // Coordinate Speeds (Sync X to Z)
        long mainTravel = abs(mainTarget - main->pos);
        long auxTravel = abs(auxTarget - aux->pos);

        main->speedMax = main->speedManualMove; // Master Speed

        if (mainTravel > 0 && auxTravel > 0) {
          float ratio = (float)auxTravel / (float)mainTravel;
          aux->speedMax = main->speedManualMove * ratio;
          // Safety clamps
          if (aux->speedMax < 5) aux->speedMax = 5;
          if (aux->speedMax > aux->speedManualMove) aux->speedMax = aux->speedManualMove;
        } else {
          aux->speedMax = aux->speedManualMove;
        }

        stepToFinal(main, mainTarget);
        stepToFinal(aux, auxTarget);
            
        if (main->pos == mainTarget) {
          opSubIndex = 3;
        }
        break;
      }
      case 3: { // Retract (X)
        // Reset speed to max for retraction
        aux->speedMax = aux->speedManualMove;
        long auxTargetPos = auxPos + auxSafeDistance;
        stepToFinal(aux, auxTargetPos);
        if (aux->pos == auxTargetPos) {
          opSubIndex = 4;
        }
        break;
      }
      case 4: { // Return (Z)
        main->speedMax = main->speedManualMove;
        stepToFinal(main, mainStartStop);
        if (main->pos == mainStartStop) {
          if (optionAutoCut) {
            // Warning: Auto Shaping is fast!
            opSubIndex = 0;
            opIndex++;    
          } else {
            opIndex++;
            opSubIndex = 5; // Wait for User
          }
        }
        break;
      }
      case 5: // Wait
        if (opIndexAdvanceFlag) {
          opIndexAdvanceFlag = false;
          opSubIndex = 0;    
        }
        break;
      case 6: // FIRST WARNING (Spindle Lock Check)
        if (opIndexAdvanceFlag) {
           opIndexAdvanceFlag = false;
           opSubIndex = 5; // Go to Final Confirmation
           beep();
        }
        break;
    }
  } else { // Finish 
    main->speedMax = main->speedManualMove;
    stepToFinal(main, mainStartStop);
    stepToFinal(aux, auxStartStop);
    if (main->pos == mainStartStop && aux->pos == auxStartStop) {
      setIsOnFromLoop(false);
      beep();
    }
  }
}
//##### MOTION.CPP #####