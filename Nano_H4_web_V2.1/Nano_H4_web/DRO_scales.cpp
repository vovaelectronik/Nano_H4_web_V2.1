//##### DRO_SCALES.CPP #####
#include "DRO_scales.h"
#include "config_hardware.h"
#include "config_setup.h"
#include "LiquidCrystal_I2C_pt.h"
#include "globals.h"

// Helper function to check a single axis
void checkAxisStall(Axis* a, DROScale* s) {
  if (!s->active) return; // Skip if scale not used

  long motor_du = stepsToDu(a, a->pos); 
  long scale_du = getScalePosDu(s); 

  if (abs(motor_du - scale_du) > 5000) {
    setEmergencyStop(ESTOP_POS); 
    beep();
   
  }
}

// Main function called by the loop
void checkStallCondition() {
  if (!isOn) return; // Only check while motors are supposed to be moving
  bool motorsMoving = (abs(z.pendingPos) > 10 || 
                       abs(x.pendingPos) > 10);
  if (!motorsMoving) return;
  checkAxisStall(&z, &scaleZ);
  checkAxisStall(&x, &scaleX);
}

void initScalesHardware(DROScale* s, int pinA, int pinB) {
  if (s->unit == NULL) {
    setupQuadratureHardware(
      &s->unit, 
      &s->chanA, &s->chanB, 
      pinA, pinB, 
      s->filter
    );
    applyHardwareInversion(s->chanA, s->chanB, s->invert);
  }
}

void initDRO() {
  // --- Z Scale ---
  if (scaleZ.active && scaleZ.unit == NULL) {
    // Port 1 is free only if A1 motor and MPG 1 are both OFF
    if (!a1.active && !pulse1.active && !joystickActive) {
      pinMode(A11, OUTPUT); 
      DLOW(A11); 
      pinMode(A12, INPUT); 
      pinMode(A13, INPUT);
      initScalesHardware(&scaleZ, A12, A13);
      
    } 
  }

  // --- X Scale ---
  if (scaleX.active && scaleX.unit == NULL) {
    // Port 2 is free only if MPG 2 is OFF
    if (!pulse2.active && !joystickActive) {
      pinMode(A21, OUTPUT); 
      DLOW(A21);
      pinMode(A22, INPUT); 
      pinMode(A23, INPUT);
      initScalesHardware(&scaleX, A22, A23);
      
    } 
  }
}

void updateScales() {
  int pulse_count = 0;
  if (scaleZ.active && scaleZ.unit != NULL) {
    pcnt_unit_get_count(scaleZ.unit, &pulse_count);
    if (pulse_count != 0) {
      scaleZ.accumulator += pulse_count;
      pcnt_unit_clear_count(scaleZ.unit);
      z.pos = round((float)scaleZ.accumulator / (scaleZ.ppr / z.screwPitch));
    }
  }
  if (scaleX.active && scaleX.unit != NULL) {
    pcnt_unit_get_count(scaleX.unit, &pulse_count);
    if (pulse_count != 0) {
      scaleX.accumulator += pulse_count;
      pcnt_unit_clear_count(scaleX.unit);
      x.pos = round((float)scaleX.accumulator / (scaleX.ppr / x.screwPitch));
    }
  }
}

long getScalePosDu(DROScale* s) {
    double mm = (double)s->accumulator / (double)(s->ppr);
    if (s->invert) mm = -mm;
    return (long)(mm * 10000.0);
}

//##### DRO_SCALES.CPP #####