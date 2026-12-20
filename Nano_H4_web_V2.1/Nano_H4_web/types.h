//##### TYPES.H #####
#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>
#include "driver/pulse_cnt.h"

// ##### Enumerations #####
// Menu System
enum UiSystemState {
  UI_STATE_SIM_PROMPT,
  UI_STATE_NORMAL,        // Normal DRO / Lathe operation
  UI_STATE_MENU_BROWSE,   // Navigating the settings grid
  UI_STATE_MENU_EDIT,     // Numpad active, editing a specific cell
  UI_STATE_RESET          // Factory Reset
};

// Safe Homing
enum HomingState {
  HOME_IDLE,
  // States for B_A (X Only)
  HOME_X_ONLY_START,
  HOME_X_ONLY_WAIT,
  // States for B_B (Sequence)
  HOME_SEQ_START_X,
  HOME_SEQ_WAIT_X,
  HOME_SEQ_START_Z,
  HOME_SEQ_WAIT_Z,
  HOME_COMPLETE
};

// --- Menu System Struct & Enum Definition ---
// Parameter Data Types
enum ParamType { 
  TYPE_NONE,            // Empty/Filler
  TYPE_NA,              // <NA> or <Inactive> (Read-only)
  TYPE_LOCKED,          // <Locked> 
  TYPE_BOOL,            // <Yes>/<No>
  TYPE_INT,             // Integer numbers
  TYPE_FLOAT,           // Float numbers (displayed with decimals)
  TYPE_LONG_DEC,        // (Long Integer displayed as Decimal)
  TYPE_MM_TRAVEL,       // Specific list for "maxTravelMm" recalculates eStopSteps  
  TYPE_JOY_TYPE,        // Specific list for "Joystick" (Poti, Switch)
  TYPE_SELECT_AXIS,     // Specific list for "Select Axis" (Z, X, Y)
  TYPE_WIZ_TOGGLE,      // For EXT/INT, RH/LH
  TYPE_WIZ_DIST,        // Normal distance (Length, Diameter, MaxCut)
  TYPE_WIZ_PITCH,       // Special handling for Pitch/TPI
  TYPE_WIZ_CONE_RATIO,  // Special handling for Cone Ratio
  TYPE_WIZ_CMD,         // The "GO" button
  TYPE_MENU_LINK        // Points to a sub-menu
};

// ##### STRUCTURES #####
// Data Structures for the Menu Grid
struct MenuCell {
  void* ptr;           // Pointer to the actual variable
  ParamType type;      // Data type
  float multiplier;    // For floats (e.g., 100 for 2 decimals)
  long minVal;         // Validation limits
  long maxVal;         // Validation limits
  bool readOnly;       // If true, cannot be edited
};

struct MenuRow {
  const char* label;   // Text for Column 0 (Label)
  MenuCell col;        // Data for Columns 1
};

struct MenuTab {
  const char* title;       // Tab Name
  const MenuRow* rows;     // Pointer to the array of rows
  int numRows;             // Number of rows
  const MenuTab* parent;   // Parent menu 
};

// --- Axis Struct Definition ---
struct Axis {
  SemaphoreHandle_t mutex;
  
  char name;
  bool active;
  bool savedActive; // <--- NEW
  bool rotational;
  bool savedRotational; // <--- NEW
  float motorSteps; // <--- motor steps per revolution of the axis
  // float savedMotorSteps; // <--- NEW This is now CALCULATED, not saved directly
  float screwPitch; // lead screw pitch in deci-microns (10^-7 of a meter)
  float savedScrewPitch; // <--- NEW
  long nativeSteps;      // <--- NEW The driver setting (e.g. 800)
  long savedNativeSteps; 
  long motorGear;        // <--- NEW Teeth on motor pulley
  long savedMotorGear;
  long axisGear;         // <--- NEW Teeth on leadscrew pulley
  long savedAxisGear;  

  long pos; // relative position of the tool in stepper motor steps
  long savedPos; // value saved in Preferences
  float fractionalPos; // fractional distance in steps that we meant to travel but couldn't
  long originPos; // relative position of the stepper motor to origin, in steps
  long savedOriginPos; // originPos saved in Preferences
  long posGlobal; // global position of the motor in steps
  long savedPosGlobal; // posGlobal saved in Preferences
  int pendingPos; // steps of the stepper motor that we should make as soon as possible
  long motorPos; // position of the motor in stepper motor steps, same as pos unless moving back, then differs by backlashSteps
  long savedMotorPos; // motorPos saved in Preferences
  bool continuous; // whether current movement is expected to continue until an unknown position

  long leftStop; // left stop value of pos
  long savedLeftStop; // value saved in Preferences
  long nextLeftStop; // left stop value that should be applied asap
  bool nextLeftStopFlag; // whether nextLeftStop required attention
  
  long rightStop; // right stop value of pos
  long savedRightStop; // value saved in Preferences
  long nextRightStop; // right stop value that should be applied asap
  bool nextRightStopFlag; // whether nextRightStop requires attention
  
  // --- Protected Standard Stops ---
  long stdLeftStop;
  long stdRightStop;

  long speed; // motor speed in steps / second
  long speedStart; // Initial speed of a motor, steps / second.
  long savedSpeedStart; // <--- NEW
  long speedMax; // To limit max speed e.g. for manual moves
  long speedManualMove; // Maximum speed of a motor during manual move, steps / second.
  long savedSpeedManualMove; // <--- NEW
  long acceleration; // Acceleration of a motor, steps / second ^ 2.
  long savedAcceleration; // <--- NEW
  long decelerateSteps; // Number of steps before the end position the deceleration should start.
 
  bool direction; // To reset speed when direction changes.
  bool directionInitialized;
  unsigned long stepStartUs;
  int stepperEnableCounter;

  bool disabled;
  bool savedDisabled;
  
  bool invertStepper; // change (true/false) if the carriage moves e.g. "left" when you press "right".
  bool savedInvertStepper; // <--- NEW
  bool invertEnable; // change (true/false) if the Enable pin is inverted
  bool savedInvertEnable; // <--- NEW 
  bool invertDisplay; // change (true/false) if Display is inverted
  bool savedInvertDisplay;
  bool needsRest; // set to false for closed-loop drivers, true for open-loop.
  bool savedNeedsRest; // <--- NEW
  bool movingManually; // whether stepper is being moved by left/right buttons
  long estopSteps; // amount of steps to exceed machine limits
  long savedEstopSteps; // <--- NEW
  long maxTravelMm;     // Human readable limit (Used by Menu)
  long savedMaxTravelMm;
  long backlashSteps; // amount of steps in reverse direction to re-engage the carriage
  long backlash;          // backlash (long decimicrons)
  long savedBacklash;     // backlash saved in pref (long decimicrons)
  long numpadBacklash;  // backlash saved temporarly to wait for button release (long decimicrons)
  long gcodeRelativePos; // absolute position in steps that relative GCode refers to

  int ena; // Enable pin of this motor
  int dir; // Direction pin of this motor
  int step; // Step pin of this motor
};

// --- Spindle Struct Definition ---
struct SpindleData {
  pcnt_unit_handle_t unit = NULL;
  pcnt_channel_handle_t chanA = NULL;
  pcnt_channel_handle_t chanB = NULL;
  bool invert;
  bool savedInvert;  
  float ppr; // Calculated Result (Used for math)
  long nativePpr; // Rating on the label
  long savedNativePpr;
  long encGear; // Pulley on Encoder
  long savedEncGear;
  long spinGear; // Pulley on Spindle
  long savedSpinGear;
  int backlash;
  int savedBacklash;
  long filter;
  long savedFilter;
};

// --- Handwheel Struct Definition ---
struct Handwheel {
  bool active;
  bool savedActive;  
  int axisIndex; // 0=Z, 1=X, 2=C
  int savedAxisIndex;
  bool invert;
  bool savedInvert;
  long ppr;
  long savedPpr;
  long filter;
  long savedFilter; 
  const char* label; // "Pulse 1" or "Pulse 2"
};

// Struct for Joystick Configuration PER AXIS
struct JoystickConfig {
  bool active;
  bool savedActive;
  int type;      // 0=Poti, 1=Switch
  int savedType;
  bool fastMove;
  bool savedFastMove;
};

// Define the structure for the scale
struct DROScale {
  pcnt_unit_handle_t unit = NULL;
  pcnt_channel_handle_t chanA;
  pcnt_channel_handle_t chanB;
  volatile double accumulator; 
  float ppr;           // Calibration: Pulses per mm
  float savedPpr;
  int filter;          // Glitch filter (nanoseconds)
  int savedFilter;
  bool active;
  bool savedActive;
  bool invert;
  bool savedInvert;
};

// --- Wizard Data Definition ---
struct BoltWizardData {
  long rawDiam;
  long savedRawDiam;
  long targetDiam;
  long savedTargetDiam;
  long length;
  long savedLength;
  long pitch;
  long savedPitch;
  long maxCut;
  long savedMaxCut;
  bool isInternal;
  bool savedIsInternal;
  bool isLeftHand;
  bool savedIsLeftHand;
  int phase;
};

struct ConeWizardData {
  long rawDiam;
  long savedRawDiam;
  long bigDiam;
  long savedBigDiam;
  long turnLength;
  long savedTurnLength;
  long coneLength;
  long savedConeLength;
  int ratioIndex;
  int savedRatioIndex;
  float customRatio;
  float savedCustomRatio;
  long maxCut;
  long savedMaxCut;
  bool isInternal;
  bool savedIsInternal;
  int phase;
};

struct ShaftWizardData {
  long rawDiam;
  long savedRawDiam;
  long target1Diam;
  long savedTarget1Diam;
  long length1;
  long savedLength1;
  long target2Diam;
  long savedTarget2Diam;
  long length2;
  long savedLength2;
  long maxCut;
  long savedMaxCut;
  bool isInternal;
  bool savedIsInternal;
  int phase;
};

struct BallWizardData {
  long rawDiam;
  long savedRawDiam;
  long ballDiam;
  long savedBallDiam;
  long stemDiam;
  long savedStemDiam;
  long toolWidth;
  long savedToolWidth;
  long maxCut;
  long savedMaxCut;
  int phase;
};

// --- Mode Struct Definition ---
struct ModeInfo {
  const char* label;      // The text label (e.g., "GEAR ")
  const int mode_const;   // The firmware constant (e.g., MODE_NORMAL)
  bool (*isActive)();     // A function pointer to a validation function
};

// --- Cone Preset Struct Definition ---
struct ConeSetting { 
  const char* label; 
  double ratio; 
};

struct PrecisionSettings {
  int metric;
  int imperial;
  int coneRatio;
  double coneDivisor;
  int axis;
  int dupr;
};

// Wireless
struct CircleBuffer {
  char* buffer;
  size_t head;
  size_t tail;
  size_t size;
};

#endif
//##### TYPES.H #####