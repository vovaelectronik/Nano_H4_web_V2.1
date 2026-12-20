//##### SETTINGS.CPP #####
#include "settings.h"
#include "globals.h"
#include "config_setup.h"
#include "config_hardware.h"
#include <Preferences.h>

void loadSettings() {
  Preferences pref;
  pref.begin(PREF_NAMESPACE);
  if (pref.getInt(PREF_VERSION) != PREFERENCES_VERSION) {
    pref.clear();
    pref.putInt(PREF_VERSION, PREFERENCES_VERSION);
  }

  isOn = false;
  savedDupr = dupr = pref.getLong(PREF_DUPR, 1);
  if (abs(dupr) < 100) { // Less than 0.01mm
      dupr = 1000; // Set to 0.1mm
      savedDupr = 1000;
  }
  savedStarts = starts = min(STARTS_MAX, max(static_cast<int32_t>(1), pref.getInt(PREF_STARTS)));
  savedMoveStep = moveStep = pref.getLong(PREF_MOVE_STEP, MOVE_STEP_1);
  setModeFromLoop(savedMode = pref.getInt(PREF_MODE, MODE_NORMAL));
  savedMeasure = measure = pref.getInt(PREF_MEASURE);
  savedConeRatio = coneRatio = pref.getFloat(PREF_CONE_RATIO, coneRatio);
  savedTurnPasses = turnPasses = pref.getInt(PREF_TURN_PASSES, turnPasses);
  savedAuxForward = auxForward = pref.getBool(PREF_AUX_FORWARD, true);
 // --- Spindle Position ---
  savedSpindlePos = spindlePos = pref.getLong(PREF_SPINDLE_POS);
  savedSpindlePosAvg = spindlePosAvg = pref.getLong(PREF_SPINDLE_POS_AVG);
  savedSpindlePosSync = spindlePosSync = pref.getInt(PREF_OUT_OF_SYNC);
  savedSpindlePosGlobal = spindlePosGlobal = pref.getLong(PREF_SPINDLE_POS_GLOBAL);
  savedShowAngle = showAngle = pref.getBool(PREF_SHOW_ANGLE);
  savedShowTacho = showTacho = pref.getBool(PREF_SHOW_TACHO);
  // Backlash
  z.savedBacklash = z.backlash = pref.getLong(PREF_BACKLASH_Z, BACKLASH_DU_Z);
  calculateBacklashSteps(&z);
  x.savedBacklash = x.backlash = pref.getLong(PREF_BACKLASH_X, BACKLASH_DU_X);
  calculateBacklashSteps(&x);
  a1.savedBacklash = a1.backlash = pref.getLong(PREF_BACKLASH_A1, BACKLASH_DU_A1);
  calculateBacklashSteps(&a1); 
  // --- Axis Z (Main Lead Screw) ---
  z.savedPos = z.pos = pref.getLong(PREF_POS_Z);
  z.savedPosGlobal = z.posGlobal = pref.getLong(PREF_POS_GLOBAL_Z);
  z.savedOriginPos = z.originPos = pref.getLong(PREF_ORIGIN_POS_Z);
  z.savedMotorPos = z.motorPos = pref.getLong(PREF_MOTOR_POS_Z);
  long loadedZLeft = pref.getLong(PREF_LEFT_STOP_Z, LONG_MAX);
  z.savedLeftStop = z.leftStop = z.stdLeftStop = loadedZLeft;
  long loadedZRight = pref.getLong(PREF_RIGHT_STOP_Z, LONG_MIN);
  z.savedRightStop = z.rightStop = z.stdRightStop = loadedZRight;
  z.savedDisabled = z.disabled = pref.getBool(PREF_DISABLED_Z, false);
  // Z Configuration
  z.active = z.savedActive = pref.getBool(PREF_Z_ACTIVE, ACTIVE_Z);
  z.rotational = z.savedRotational = pref.getBool(PREF_Z_ROTARY, ROTARY_Z);
  z.screwPitch = z.savedScrewPitch = pref.getFloat(PREF_Z_PITCH, SCREW_Z_DU); 
  z.invertStepper = z.savedInvertStepper = pref.getBool(PREF_Z_INVERT_DIR, INVERT_Z_DIR);
  z.invertEnable = z.savedInvertEnable = pref.getBool(PREF_Z_INVERT_ENA, INVERT_Z_ENA);
  z.invertDisplay = z.savedInvertDisplay = pref.getBool(PREF_Z_INVERT_DISP, false);
  // Gearing Logic 
  z.nativeSteps = z.savedNativeSteps = pref.getLong(PREF_Z_NATIVE_STEPS, NATIVE_STEPS_Z);
  z.motorGear = z.savedMotorGear = pref.getLong(PREF_Z_M_GEAR, MOTOR_GEAR_Z);
  z.axisGear = z.savedAxisGear = pref.getLong(PREF_Z_A_GEAR, AXIS_GEAR_Z);
  recalculateMotorSteps(&z); 
  z.savedMaxTravelMm = z.maxTravelMm = pref.getLong(PREF_Z_TRAVEL, MAX_TRAVEL_MM_Z);
  if (z.screwPitch != 0) {
    z.estopSteps = (long)((double)z.maxTravelMm * 10000.0 / z.screwPitch * z.motorSteps);
    recalculateEstopSteps(&z);
  } else {
    z.estopSteps = 0;
  }
  z.savedEstopSteps = z.estopSteps;
  z.speedStart = z.savedSpeedStart = pref.getLong(PREF_Z_SPEED_START, SPEED_START_Z);
  z.speedManualMove = z.savedSpeedManualMove = pref.getLong(PREF_Z_SPEED_MAX, SPEED_MANUAL_MOVE_Z);
  z.acceleration = z.savedAcceleration = pref.getLong(PREF_Z_ACCEL, ACCELERATION_Z);
  z.needsRest = z.savedNeedsRest = pref.getBool(PREF_Z_REST, NEEDS_REST_Z);
  // --- Axis X (Cross Slide) ---
  x.savedPos = x.pos = pref.getLong(PREF_POS_X);
  x.savedPosGlobal = x.posGlobal = pref.getLong(PREF_POS_GLOBAL_X);
  x.savedOriginPos = x.originPos = pref.getLong(PREF_ORIGIN_POS_X);
  x.savedMotorPos = x.motorPos = pref.getLong(PREF_MOTOR_POS_X);
  long loadedXLeft = pref.getLong(PREF_LEFT_STOP_X, LONG_MAX);
  x.savedLeftStop = x.leftStop = x.stdLeftStop = loadedXLeft;
  long loadedXRight = pref.getLong(PREF_RIGHT_STOP_X, LONG_MIN);
  x.savedRightStop = x.rightStop = x.stdRightStop = loadedXRight;
  x.savedDisabled = x.disabled = pref.getBool(PREF_DISABLED_X, false);
  // --- X Configuration ---
  x.active = x.savedActive = pref.getBool(PREF_X_ACTIVE, ACTIVE_X);
  x.rotational = x.savedRotational = pref.getBool(PREF_X_ROTARY, ROTARY_X);
  x.screwPitch = x.savedScrewPitch = pref.getFloat(PREF_X_PITCH, SCREW_X_DU); 
  x.invertStepper = x.savedInvertStepper = pref.getBool(PREF_X_INVERT_DIR, INVERT_X_DIR);
  x.invertEnable = x.savedInvertEnable = pref.getBool(PREF_X_INVERT_ENA, INVERT_X_ENA);
  x.invertDisplay = x.savedInvertDisplay = pref.getBool(PREF_X_INVERT_DISP, false);
  // --- Gearing Logic --- 
  x.nativeSteps = x.savedNativeSteps = pref.getLong(PREF_X_NATIVE_STEPS, NATIVE_STEPS_X);
  x.motorGear = x.savedMotorGear = pref.getLong(PREF_X_M_GEAR, MOTOR_GEAR_X);
  x.axisGear = x.savedAxisGear = pref.getLong(PREF_X_A_GEAR, AXIS_GEAR_X);
  recalculateMotorSteps(&x);
  x.savedMaxTravelMm = x.maxTravelMm = pref.getLong(PREF_X_TRAVEL, MAX_TRAVEL_MM_X);
  if (x.screwPitch != 0) {
    x.estopSteps = (long)((double)x.maxTravelMm * 10000.0 / x.screwPitch * x.motorSteps);
    recalculateEstopSteps(&x);
  } else {
    x.estopSteps = 0;
  }
  x.savedEstopSteps = x.estopSteps;
  x.speedStart = x.savedSpeedStart = pref.getLong(PREF_X_SPEED_START, SPEED_START_X);
  x.speedManualMove = x.savedSpeedManualMove = pref.getLong(PREF_X_SPEED_MAX, SPEED_MANUAL_MOVE_X);
  x.acceleration = x.savedAcceleration = pref.getLong(PREF_X_ACCEL, ACCELERATION_X);
  x.needsRest = x.savedNeedsRest = pref.getBool(PREF_X_REST, NEEDS_REST_X);
  // --- Axis A1 (Rotary/Aux) ---
  a1.savedPos = a1.pos = pref.getLong(PREF_POS_A1);
  a1.savedPosGlobal = a1.posGlobal = pref.getLong(PREF_POS_GLOBAL_A1);
  a1.savedOriginPos = a1.originPos = pref.getLong(PREF_ORIGIN_POS_A1);
  a1.savedMotorPos = a1.motorPos = pref.getLong(PREF_MOTOR_POS_A1);
  long loadedA1Left = pref.getLong(PREF_LEFT_STOP_A1, LONG_MAX);
  a1.savedLeftStop = a1.leftStop = a1.stdLeftStop = loadedA1Left;
  long loadedA1Right = pref.getLong(PREF_RIGHT_STOP_A1, LONG_MIN);
  a1.savedRightStop = a1.rightStop = a1.stdRightStop = loadedA1Right;
  a1.savedDisabled = a1.disabled = pref.getBool(PREF_DISABLED_A1, true);
  // --- A1 Configuration ---
  a1.active = a1.savedActive = pref.getBool(PREF_A1_ACTIVE, ACTIVE_A1);
  a1.rotational = a1.savedRotational = pref.getBool(PREF_A1_ROTARY, ROTARY_A1);
  a1.screwPitch = a1.savedScrewPitch = pref.getFloat(PREF_A1_PITCH, SCREW_A1_DU); 
  a1.invertStepper = a1.savedInvertStepper = pref.getBool(PREF_A1_INVERT_DIR, INVERT_A1_DIR);
  a1.invertEnable = a1.savedInvertEnable = pref.getBool(PREF_A1_INVERT_ENA, INVERT_A1_ENA);
  a1.invertDisplay = a1.savedInvertDisplay = pref.getBool(PREF_A1_INVERT_DISP, false);
  a1.nativeSteps = a1.savedNativeSteps = pref.getLong(PREF_A1_NATIVE_STEPS, NATIVE_STEPS_A1);
  // --- Gearing Logic --- 
  a1.motorGear = a1.savedMotorGear = pref.getLong(PREF_A1_M_GEAR, MOTOR_GEAR_A1);
  a1.axisGear = a1.savedAxisGear = pref.getLong(PREF_A1_A_GEAR, AXIS_GEAR_A1);
  recalculateMotorSteps(&a1);
  a1.savedMaxTravelMm = a1.maxTravelMm = pref.getLong(PREF_A1_TRAVEL, MAX_TRAVEL_MM_A1);
  if (a1.screwPitch != 0) {
    a1.estopSteps = (long)((double)a1.maxTravelMm * 10000.0 / a1.screwPitch * a1.motorSteps);
    recalculateEstopSteps(&a1);
  } else {
    a1.estopSteps = 0;
  }
  a1.savedEstopSteps = a1.estopSteps;
  a1.speedStart = a1.savedSpeedStart = pref.getLong(PREF_A1_SPEED_START, SPEED_START_A1);
  a1.speedManualMove = a1.savedSpeedManualMove = pref.getLong(PREF_A1_SPEED_MAX, SPEED_MANUAL_MOVE_A1);
  a1.acceleration = a1.savedAcceleration = pref.getLong(PREF_A1_ACCEL, ACCELERATION_A1);
  a1.needsRest = a1.savedNeedsRest = pref.getBool(PREF_A1_REST, NEEDS_REST_A1);
  // --- Spindle Config ---
  spindleSettings.invert = spindleSettings.savedInvert = pref.getBool(PREF_SPINDLE_E_INVERT, SPINDLE_ENC_INVERT);  
  spindleSettings.nativePpr = spindleSettings.savedNativePpr = pref.getLong(PREF_SPINDLE_NATIVE, SPINDLE_NATIVE_PPR);
  spindleSettings.encGear = spindleSettings.savedEncGear = pref.getLong(PREF_SPINDLE_E_GEAR, SPINDLE_ENC_GEAR);
  spindleSettings.spinGear = spindleSettings.savedSpinGear = pref.getLong(PREF_SPINDLE_S_GEAR, SPINDLE_SPIN_GEAR);
  spindleSettings.backlash = spindleSettings.savedBacklash = pref.getInt(PREF_SPINDLE_BACKLASH, SPINDLE_BACKLASH);
  spindleSettings.filter = spindleSettings.savedFilter = pref.getInt(PREF_SPINDLE_FILTER, SPINDLE_FILTER_NS);    
  recalculateSpindlePPR(); // <--- Calculate Total
  // --- Load Pulse 1 ---
  pulse1.label = "NAME_PULSE_1";
  pulse1.ppr = pulse1.savedPpr = pref.getLong(PREF_PULSE_1_PPR, PULSE_PER_REVOLUTION);
  pulse1.axisIndex = pulse1.savedAxisIndex = pref.getInt(PREF_PULSE_1_AXIS, PULSE_1_AXIS); // Default to Z (0)
  pulse1.active = pulse1.savedActive = pref.getBool(PREF_PULSE_1_ACTIVE, PULSE_1_ACTIVE);
  pulse1.invert = pulse1.savedInvert = pref.getBool(PREF_PULSE_1_INVERT, PULSE_1_INVERT);
  pulse1.filter = pulse1.savedFilter = pref.getLong(PREF_PULSE_1_FILTER, PULSE_MIN_WIDTH_US);
  // --- Load Pulse 2 ---
  pulse2.label = "NAME_PULSE_2";
  pulse2.ppr = pulse2.savedPpr = pref.getLong(PREF_PULSE_2_PPR, PULSE_PER_REVOLUTION);
  pulse2.axisIndex = pulse2.savedAxisIndex = pref.getInt(PREF_PULSE_2_AXIS, PULSE_2_AXIS); // Default to X (1)
  pulse2.active = pulse2.savedActive = pref.getBool(PREF_PULSE_2_ACTIVE, PULSE_2_ACTIVE);
  pulse2.invert = pulse2.savedInvert = pref.getBool(PREF_PULSE_2_INVERT, PULSE_2_INVERT);
  pulse2.filter = pulse2.savedFilter = pref.getLong(PREF_PULSE_2_FILTER, PULSE_MIN_WIDTH_US);  
  // --- Load Scale Z ---
  scaleZ.active = scaleZ.savedActive = pref.getBool(PREF_SCALE_Z_ACTIVE, SCALE_Z_ACTIVE);
  scaleZ.invert = scaleZ.savedInvert = pref.getBool(PREF_SCALE_Z_INVERT, SCALE_Z_INVERT);
  scaleZ.ppr = scaleZ.savedPpr = pref.getFloat(PREF_SCALE_Z_PPR, SCALE_Z_PPR);
  scaleZ.filter = scaleZ.savedFilter = pref.getInt(PREF_SCALE_Z_FILTER, SCALE_Z_FILTER);  
  // --- Load Scale X ---
  scaleX.active = scaleX.savedActive = pref.getBool(PREF_SCALE_X_ACTIVE, SCALE_X_ACTIVE);
  scaleX.invert = scaleX.savedInvert = pref.getBool(PREF_SCALE_X_INVERT, SCALE_X_INVERT);
  scaleX.ppr = scaleX.savedPpr = pref.getFloat(PREF_SCALE_X_PPR, SCALE_X_PPR);
  scaleX.filter = scaleX.savedFilter = pref.getInt(PREF_SCALE_X_FILTER, SCALE_X_FILTER);  
  // Load Joystick
  joystickActive = savedJoystickActive = pref.getBool("joy_act", false); // Default to disabled 
  joystickType = savedJoystickType = pref.getInt("joy_type", 1); // Default to Endswitch
  joystickFastMove = savedJoystickFastMove = pref.getInt("joy_fast", false); // Default to disabled
  fastMaxSpeed = pref.getInt("fast_max_spd", 2500);
savedFastMaxSpeed = fastMaxSpeed;

joySpeedFactorFastZ = pref.getFloat("joy_fast_spd_z", 2.0);
savedJoySpeedFactorFastZ = joySpeedFactorFastZ;
fastMaxSpeedZ = pref.getInt("fast_max_z", 5000);
savedFastMaxSpeedZ = fastMaxSpeedZ;

joySpeedFactorFastX = pref.getFloat("joy_fast_spd_x", 2.0);
savedJoySpeedFactorFastX = joySpeedFactorFastX;
fastMaxSpeedX = pref.getInt("fast_max_x", 5000);
savedFastMaxSpeedX = fastMaxSpeedX;

  // --- Feature Options ---
  optionConePreset = savedOptionConePreset = pref.getBool("opt_preset", false);
  optionConeAuto = savedOptionConeAuto = pref.getBool("opt_auto", false);
  optionThreadTaper = savedOptionThreadTaper = pref.getBool("opt_taper", false);
  optionThreadMulti = savedOptionThreadMulti = pref.getBool("opt_multi", false);
  optionGrindTaper = savedOptionGrindTaper = pref.getBool("opt_grtaper", false);
  optionShapeTaper = savedOptionShapeTaper = pref.getBool("opt_shtaper", false);    
  optionHoldZXEnable = savedOptionHoldZXEnable = pref.getBool("opt_zxena", false);   
  optionHoldBAHome = savedOptionHoldBAHome = pref.getBool("opt_bahome", false);  
  optionMessages = savedOptionMessages = pref.getBool("opt_msg", false);
  optionDynamicIcons = savedOptionDynamicIcons = pref.getBool("opt_dynicon", false);
  optionStepIcon = savedOptionStepIcon = pref.getBool("opt_stepicon", false);
  optionFixedDecimals = savedOptionFixedDecimals = pref.getBool("opt_fixdec", false);
  updatePrecisionSettings(); 
  optionWizards = savedOptionWizards = pref.getBool("opt_wiz", false);
  optionAutoCut = savedOptionAutoCut = pref.getBool("opt_autocut", false);
  // Load Mode Enables
  for (int i = 0; i < totalModeCount; i++) {
    String key = "mod" + String(i); // Generate key "m0", "m1"...
    bool val = pref.getBool(key.c_str(), true);
    if (!allModes[i].isActive()) val = false;
    modeEnabled[i] = savedModeEnabled[i] = val;
  }
  // Load Timer Settings
  timerHoldLong = savedTimerHoldLong = pref.getLong(PREF_TIMER_LONG, TIMER_HOLD_LONG);
  timerShowSummary = savedTimerShowSummary = pref.getLong(PREF_TIMER_SUM, TIMER_SHOW_SUMMARY);
  timerJogDelay = savedTimerJogDelay = pref.getLong(PREF_TIMER_JOG, TIMER_JOG_DELAY);
  // Bolt Wizard Settings
  boltWiz.rawDiam = boltWiz.savedRawDiam = pref.getLong(PREF_BOLT_WIZ_RAW, 120000); // Default 12mm
  boltWiz.targetDiam = boltWiz.savedTargetDiam = pref.getLong(PREF_BOLT_WIZ_TRG, 80000); // Default 8mm
  boltWiz.length = boltWiz.savedLength = pref.getLong(PREF_BOLT_WIZ_LEN, 200000); // Default 20mm
  boltWiz.pitch = boltWiz.savedPitch = pref.getLong(PREF_BOLT_WIZ_PIT, 12500); // Default 1.25mm
  boltWiz.maxCut = boltWiz.savedMaxCut = pref.getLong(PREF_BOLT_WIZ_CUT, 5000); // Default 0.5mm
  boltWiz.isInternal = boltWiz.savedIsInternal = pref.getBool(PREF_BOLT_WIZ_INT, false); // Default Bolt
  boltWiz.isLeftHand = boltWiz.savedIsLeftHand = pref.getBool(PREF_BOLT_WIZ_LH, false); // Default RH
  // Shaft Wizard Settings
  shaftWiz.rawDiam = shaftWiz.savedRawDiam = pref.getLong(PREF_SHAFT_WIZ_RAW, 120000); // Default 12mm
  shaftWiz.target1Diam = shaftWiz.savedTarget1Diam = pref.getLong(PREF_SHAFT_WIZ_TRG1, 80000); // Default 8mm
  shaftWiz.length1 = shaftWiz.savedLength1 = pref.getLong(PREF_SHAFT_WIZ_LEN1, 200000); // Default 20mm
  shaftWiz.target2Diam = shaftWiz.savedTarget2Diam = pref.getLong(PREF_SHAFT_WIZ_TRG2, 60000); // Default 6mm
  shaftWiz.length2 = shaftWiz.savedLength2 = pref.getLong(PREF_SHAFT_WIZ_LEN2, 100000); // Default 10mm
  shaftWiz.maxCut = shaftWiz.savedMaxCut = pref.getLong(PREF_SHAFT_WIZ_CUT, 5000); // Default 0.5mm
  shaftWiz.isInternal = shaftWiz.savedIsInternal = pref.getBool(PREF_SHAFT_WIZ_INT, false); // Default Shaft
  // Cone Wizard Settings
  coneWiz.rawDiam = coneWiz.savedRawDiam = pref.getLong(PREF_CONE_WIZ_RAW, 200000); // Default 20mm
  coneWiz.bigDiam = coneWiz.savedBigDiam = pref.getLong(PREF_CONE_WIZ_BIG, 180000); // Default 18mm
  coneWiz.turnLength = coneWiz.savedTurnLength = pref.getLong(PREF_CONE_WIZ_LENT, 200000); // Default 20mm
  coneWiz.coneLength = coneWiz.savedConeLength = pref.getLong(PREF_CONE_WIZ_LENC, 200000); // Default 20mm
  coneWiz.ratioIndex = coneWiz.savedRatioIndex = pref.getLong(PREF_CONE_WIZ_RIDX, 0); // Default 0
  coneWiz.customRatio = coneWiz.savedCustomRatio = pref.getFloat(PREF_CONE_WIZ_CUST, 0.0); // Default 0.0  
  coneWiz.maxCut = coneWiz.savedMaxCut = pref.getLong(PREF_CONE_WIZ_CUT, 5000); // Default 0.5mm
  coneWiz.isInternal = coneWiz.savedIsInternal = pref.getBool(PREF_CONE_WIZ_INT, false); // Default External
  // Ball Wizard Settings  
  ballWiz.rawDiam = ballWiz.savedRawDiam = pref.getLong(PREF_BALL_WIZ_RAW, 200000); // Default 20mm
  ballWiz.ballDiam = ballWiz.savedBallDiam = pref.getLong(PREF_BALL_WIZ_BALL, 180000); // Default 18mm
  ballWiz.stemDiam = ballWiz.savedStemDiam = pref.getLong(PREF_BALL_WIZ_STEM, 100000); // Default 10mm
  ballWiz.toolWidth = ballWiz.savedToolWidth = pref.getLong(PREF_BALL_WIZ_TOOL, 50000); // Default 5mm
  ballWiz.maxCut = ballWiz.savedMaxCut = pref.getLong(PREF_BALL_WIZ_CUT, 5000); // Default 0.5mm
  // WiFi Credentials
  savedWifiSSID = wifiSSID = pref.getString("wifi_ssid", DEFAULT_SSID);
  if (wifiSSID == "") wifiSSID = DEFAULT_SSID; 
  savedWifiPassword = wifiPassword = pref.getString("wifi_pass", DEFAULT_PASS);
  if (wifiPassword == "") wifiPassword = DEFAULT_PASS;

 pulse1.active = pulse1.savedActive = true;   
  pulse2.active = pulse2.savedActive = false;  
  joystickActive = savedJoystickActive = true; 

  pref.end();
  updateVisibleModeList(); 
}

bool saveIfChanged() {
  bool modesChanged = false;
  for (int i = 0; i < totalModeCount; i++) {
    if (modeEnabled[i] != savedModeEnabled[i]) {
      modesChanged = true;
      break;
    }
  }
  // Should avoid calling Preferences whenever possible to reduce memory wear and avoid ~20ms write delay that blocks interrupts.
  if (!modesChanged && dupr == savedDupr && starts == savedStarts && coneRatio == savedConeRatio && turnPasses == savedTurnPasses && savedAuxForward == auxForward &&
      spindlePos == savedSpindlePos && spindlePosAvg == savedSpindlePosAvg && spindlePosSync == savedSpindlePosSync && savedSpindlePosGlobal == spindlePosGlobal && 
      showAngle == savedShowAngle && showTacho == savedShowTacho && moveStep == savedMoveStep && mode == savedMode && measure == savedMeasure &&
      z.pos == z.savedPos && z.originPos == z.savedOriginPos && z.posGlobal == z.savedPosGlobal && z.motorPos == z.savedMotorPos && 
      z.stdLeftStop == z.savedLeftStop && z.stdRightStop == z.savedRightStop && z.disabled == z.savedDisabled && z.backlash == z.savedBacklash && 
      x.pos == x.savedPos && x.originPos == x.savedOriginPos && x.posGlobal == x.savedPosGlobal && x.motorPos == x.savedMotorPos && 
      x.stdLeftStop == x.savedLeftStop && x.stdRightStop == x.savedRightStop && x.disabled == x.savedDisabled && x.backlash == x.savedBacklash &&
      a1.pos == a1.savedPos && a1.originPos == a1.savedOriginPos && a1.posGlobal == a1.savedPosGlobal && a1.motorPos == a1.savedMotorPos && 
      a1.leftStop == a1.savedLeftStop && a1.rightStop == a1.savedRightStop && a1.disabled == a1.savedDisabled && a1.backlash == a1.savedBacklash &&
      z.active == z.savedActive && z.rotational == z.savedRotational && z.screwPitch == z.savedScrewPitch && 
      z.invertStepper == z.savedInvertStepper && z.invertEnable == z.savedInvertEnable && z.invertDisplay == z.savedInvertDisplay && z.estopSteps == z.savedEstopSteps && 
      x.active == x.savedActive && x.rotational == x.savedRotational && x.screwPitch == x.savedScrewPitch && 
      x.invertStepper == x.savedInvertStepper && x.invertEnable == x.savedInvertEnable && x.invertDisplay == x.savedInvertDisplay && x.estopSteps == x.savedEstopSteps &&
      a1.active == a1.savedActive && a1.rotational == a1.savedRotational && a1.screwPitch == a1.savedScrewPitch && 
      a1.invertStepper == a1.savedInvertStepper && a1.invertEnable == a1.savedInvertEnable && a1.invertDisplay == a1.savedInvertDisplay && a1.estopSteps == a1.savedEstopSteps &&
      pulse1.ppr == pulse1.savedPpr && pulse1.axisIndex == pulse1.savedAxisIndex && pulse1.active == pulse1.savedActive && pulse1.invert == pulse1.savedInvert &&
      pulse2.ppr == pulse2.savedPpr && pulse2.axisIndex == pulse2.savedAxisIndex && pulse2.active == pulse2.savedActive && pulse2.invert == pulse2.savedInvert &&
      spindleSettings.nativePpr == spindleSettings.savedNativePpr && spindleSettings.encGear == spindleSettings.savedEncGear &&  spindleSettings.spinGear == spindleSettings.savedSpinGear && 
      spindleSettings.backlash == spindleSettings.savedBacklash && spindleSettings.invert == spindleSettings.savedInvert &&
      z.nativeSteps == z.savedNativeSteps && z.motorGear == z.savedMotorGear && z.axisGear == z.savedAxisGear &&
      x.nativeSteps == x.savedNativeSteps && x.motorGear == x.savedMotorGear && x.axisGear == x.savedAxisGear &&
      a1.nativeSteps == a1.savedNativeSteps && a1.motorGear == a1.savedMotorGear && a1.axisGear == a1.savedAxisGear &&
      z.speedStart == z.savedSpeedStart && z.speedManualMove == z.savedSpeedManualMove && z.acceleration == z.savedAcceleration && z.needsRest == z.savedNeedsRest &&
      x.speedStart == x.savedSpeedStart && x.speedManualMove == x.savedSpeedManualMove && x.acceleration == x.savedAcceleration && x.needsRest == x.savedNeedsRest &&
      a1.speedStart == a1.savedSpeedStart && a1.speedManualMove == a1.savedSpeedManualMove && a1.acceleration == a1.savedAcceleration && a1.needsRest == a1.savedNeedsRest &&
      timerHoldLong == savedTimerHoldLong && timerShowSummary == savedTimerShowSummary && timerJogDelay == savedTimerJogDelay && 
      optionConePreset == savedOptionConePreset && optionConeAuto == savedOptionConeAuto && optionThreadTaper == savedOptionThreadTaper && 
      optionThreadMulti == savedOptionThreadMulti && optionGrindTaper == savedOptionGrindTaper && optionShapeTaper == savedOptionShapeTaper && 
      optionHoldZXEnable == savedOptionHoldZXEnable && optionHoldBAHome == savedOptionHoldBAHome && optionMessages == savedOptionMessages && 
      optionDynamicIcons == savedOptionDynamicIcons && optionStepIcon == savedOptionStepIcon && optionFixedDecimals == savedOptionFixedDecimals &&
      optionWizards == savedOptionWizards && optionAutoCut == savedOptionAutoCut &&
      joystickActive == savedJoystickActive && joystickType == savedJoystickType && joystickFastMove == savedJoystickFastMove && 
      boltWiz.rawDiam == boltWiz.savedRawDiam && boltWiz.targetDiam == boltWiz.savedTargetDiam && boltWiz.length == boltWiz.savedLength && boltWiz.pitch == boltWiz.savedPitch &&
      boltWiz.maxCut == boltWiz.savedMaxCut && boltWiz.isInternal == boltWiz.savedIsInternal && boltWiz.isLeftHand == boltWiz.savedIsLeftHand &&
      shaftWiz.rawDiam == shaftWiz.savedRawDiam && shaftWiz.target1Diam == shaftWiz.savedTarget1Diam && shaftWiz.length1 == shaftWiz.savedLength1 && 
      shaftWiz.target2Diam == shaftWiz.savedTarget2Diam && shaftWiz.length2 == shaftWiz.savedLength2 && 
      shaftWiz.maxCut == shaftWiz.savedMaxCut && shaftWiz.isInternal == shaftWiz.savedIsInternal && 
      coneWiz.rawDiam == coneWiz.savedRawDiam && coneWiz.bigDiam == coneWiz.savedBigDiam && coneWiz.turnLength == coneWiz.savedTurnLength && 
      coneWiz.coneLength == coneWiz.savedConeLength && coneWiz.ratioIndex == coneWiz.savedRatioIndex &&
      coneWiz.customRatio == coneWiz.savedCustomRatio && coneWiz.maxCut == coneWiz.savedMaxCut && coneWiz.isInternal == coneWiz.savedIsInternal &&
      ballWiz.rawDiam == ballWiz.savedRawDiam && ballWiz.ballDiam == ballWiz.savedBallDiam && ballWiz.stemDiam == ballWiz.savedStemDiam && 
      ballWiz.toolWidth == ballWiz.savedToolWidth && ballWiz.maxCut == ballWiz.savedMaxCut &&
      scaleZ.active == scaleZ.savedActive &&  scaleZ.invert == scaleZ.savedInvert && scaleZ.ppr == scaleZ.savedPpr && scaleZ.filter == scaleZ.savedFilter &&
      scaleX.active == scaleX.savedActive &&  scaleX.invert == scaleX.savedInvert && scaleX.ppr == scaleX.savedPpr && scaleX.filter == scaleX.savedFilter &&
      wifiSSID == savedWifiSSID && wifiPassword == savedWifiPassword
    ) return false;

  Preferences pref;
  pref.begin(PREF_NAMESPACE);
  if (dupr != savedDupr) pref.putLong(PREF_DUPR, savedDupr = dupr);
  if (starts != savedStarts) pref.putInt(PREF_STARTS, savedStarts = starts);
  if (z.pos != z.savedPos) pref.putLong(PREF_POS_Z, z.savedPos = z.pos);
  if (z.posGlobal != z.savedPosGlobal) pref.putLong(PREF_POS_GLOBAL_Z, z.savedPosGlobal = z.posGlobal);
  if (z.originPos != z.savedOriginPos) pref.putLong(PREF_ORIGIN_POS_Z, z.savedOriginPos = z.originPos);
  if (z.motorPos != z.savedMotorPos) pref.putLong(PREF_MOTOR_POS_Z, z.savedMotorPos = z.motorPos);
  if (z.leftStop != z.savedLeftStop) pref.putLong(PREF_LEFT_STOP_Z, z.savedLeftStop = z.leftStop);
  if (z.rightStop != z.savedRightStop) pref.putLong(PREF_RIGHT_STOP_Z, z.savedRightStop = z.rightStop);
  // Change z.leftStop to z.stdLeftStop
  if (z.stdLeftStop != z.savedLeftStop) pref.putLong(PREF_LEFT_STOP_Z, z.savedLeftStop = z.stdLeftStop);
  if (z.stdRightStop != z.savedRightStop) pref.putLong(PREF_RIGHT_STOP_Z, z.savedRightStop = z.stdRightStop);
  if (z.disabled != z.savedDisabled) pref.putBool(PREF_DISABLED_Z, z.savedDisabled = z.disabled);
  if (spindlePos != savedSpindlePos) pref.putLong(PREF_SPINDLE_POS, savedSpindlePos = spindlePos);
  if (spindlePosAvg != savedSpindlePosAvg) pref.putLong(PREF_SPINDLE_POS_AVG, savedSpindlePosAvg = spindlePosAvg);
  if (spindlePosSync != savedSpindlePosSync) pref.putInt(PREF_OUT_OF_SYNC, savedSpindlePosSync = spindlePosSync);
  if (spindlePosGlobal != savedSpindlePosGlobal) pref.putLong(PREF_SPINDLE_POS_GLOBAL, savedSpindlePosGlobal = spindlePosGlobal);
  if (showAngle != savedShowAngle) pref.putBool(PREF_SHOW_ANGLE, savedShowAngle = showAngle);
  if (showTacho != savedShowTacho) pref.putBool(PREF_SHOW_TACHO, savedShowTacho = showTacho);
  if (moveStep != savedMoveStep) pref.putLong(PREF_MOVE_STEP, savedMoveStep = moveStep);
  if (mode != savedMode) pref.putInt(PREF_MODE, savedMode = mode);
  if (measure != savedMeasure) pref.putInt(PREF_MEASURE, savedMeasure = measure);
  if (x.pos != x.savedPos) pref.putLong(PREF_POS_X, x.savedPos = x.pos);
  if (x.posGlobal != x.savedPosGlobal) pref.putLong(PREF_POS_GLOBAL_X, x.savedPosGlobal = x.posGlobal);
  if (x.originPos != x.savedOriginPos) pref.putLong(PREF_ORIGIN_POS_X, x.savedOriginPos = x.originPos);
  if (x.motorPos != x.savedMotorPos) pref.putLong(PREF_MOTOR_POS_X, x.savedMotorPos = x.motorPos);
  if (x.leftStop != x.savedLeftStop) pref.putLong(PREF_LEFT_STOP_X, x.savedLeftStop = x.leftStop);
  if (x.rightStop != x.savedRightStop) pref.putLong(PREF_RIGHT_STOP_X, x.savedRightStop = x.rightStop);
  // Change x.leftStop to x.stdLeftStop
  if (x.stdLeftStop != x.savedLeftStop) pref.putLong(PREF_LEFT_STOP_X, x.savedLeftStop = x.stdLeftStop);
  if (x.stdRightStop != x.savedRightStop) pref.putLong(PREF_RIGHT_STOP_X, x.savedRightStop = x.stdRightStop);
  if (x.disabled != x.savedDisabled) pref.putBool(PREF_DISABLED_X, x.savedDisabled = x.disabled);
  if (a1.posGlobal != a1.savedPosGlobal) pref.putLong(PREF_POS_GLOBAL_A1, a1.savedPosGlobal = a1.posGlobal);
  if (a1.originPos != a1.savedOriginPos) pref.putLong(PREF_ORIGIN_POS_A1, a1.savedOriginPos = a1.originPos);
  if (a1.motorPos != a1.savedMotorPos) pref.putLong(PREF_MOTOR_POS_A1, a1.savedMotorPos = a1.motorPos);
  if (a1.leftStop != a1.savedLeftStop) pref.putLong(PREF_LEFT_STOP_A1, a1.savedLeftStop = a1.leftStop);
  if (a1.rightStop != a1.savedRightStop) pref.putLong(PREF_RIGHT_STOP_A1, a1.savedRightStop = a1.rightStop);
  if (a1.disabled != a1.savedDisabled) pref.putBool(PREF_DISABLED_A1, a1.savedDisabled = a1.disabled);
  if (coneRatio != savedConeRatio) pref.putFloat(PREF_CONE_RATIO, savedConeRatio = coneRatio);
  if (turnPasses != savedTurnPasses) pref.putInt(PREF_TURN_PASSES, savedTurnPasses = turnPasses);
  if (auxForward != savedAuxForward) pref.putBool(PREF_AUX_FORWARD, savedAuxForward = auxForward);
  //$$$ SaveBacklash
  if (z.backlash != z.savedBacklash) {
    pref.putLong(PREF_BACKLASH_Z, z.savedBacklash = z.backlash);  // save backlash in pref
    calculateBacklashSteps(&z);
  }
  if (x.backlash != x.savedBacklash) {
    pref.putLong(PREF_BACKLASH_X, x.savedBacklash = x.backlash);  // save backlash in pref
    calculateBacklashSteps(&x);
  }
  if (a1.backlash != a1.savedBacklash) {
    pref.putLong(PREF_BACKLASH_A1, a1.savedBacklash = a1.backlash);  // save backlash in pref
    calculateBacklashSteps(&a1);
  }    
  // Z_SetupMenu
  if (z.active != z.savedActive) pref.putBool(PREF_Z_ACTIVE, z.savedActive = z.active);
  if (z.rotational != z.savedRotational) pref.putBool(PREF_Z_ROTARY, z.savedRotational = z.rotational);
  if (z.invertStepper != z.savedInvertStepper) pref.putBool(PREF_Z_INVERT_DIR, z.savedInvertStepper = z.invertStepper);
  if (z.invertEnable != z.savedInvertEnable) pref.putBool(PREF_Z_INVERT_ENA, z.savedInvertEnable = z.invertEnable);
  if (z.invertDisplay != z.savedInvertDisplay) pref.putBool(PREF_Z_INVERT_DISP, z.savedInvertDisplay = z.invertDisplay);
  if (z.estopSteps != z.savedEstopSteps) pref.putLong(PREF_Z_ESTOP, z.savedEstopSteps = z.estopSteps);
  if (z.nativeSteps != z.savedNativeSteps) {
    pref.putLong(PREF_Z_NATIVE_STEPS, z.savedNativeSteps = z.nativeSteps);
    recalculateMotorSteps(&z);
}
  if (z.motorGear != z.savedMotorGear) {
    pref.putLong(PREF_Z_M_GEAR, z.savedMotorGear = z.motorGear);
    recalculateMotorSteps(&z);
}
  if (z.axisGear != z.savedAxisGear) {
    pref.putLong(PREF_Z_A_GEAR, z.savedAxisGear = z.axisGear);
    recalculateMotorSteps(&z);
}
  if (z.speedStart != z.savedSpeedStart) pref.putLong(PREF_Z_SPEED_START, z.savedSpeedStart = z.speedStart);
  if (z.speedManualMove != z.savedSpeedManualMove) pref.putLong(PREF_Z_SPEED_MAX, z.savedSpeedManualMove = z.speedManualMove);
  if (z.acceleration != z.savedAcceleration) pref.putLong(PREF_Z_ACCEL, z.savedAcceleration = z.acceleration);
  if (z.needsRest != z.savedNeedsRest) pref.putBool(PREF_Z_REST, z.savedNeedsRest = z.needsRest);
  if (z.maxTravelMm != z.savedMaxTravelMm) {
    pref.putLong(PREF_Z_TRAVEL, z.savedMaxTravelMm = z.maxTravelMm);
    recalculateEstopSteps(&z);
  }
 if (z.screwPitch != z.savedScrewPitch) {
    pref.putFloat(PREF_Z_PITCH, z.savedScrewPitch = z.screwPitch);
    recalculateMotorSteps(&z);      // <-- добавить
    recalculateEstopSteps(&z);
    calculateBacklashSteps(&z);
}
  // X_SetupMenu
  if (x.active != x.savedActive) pref.putBool(PREF_X_ACTIVE, x.savedActive = x.active);
  if (x.rotational != x.savedRotational) pref.putBool(PREF_X_ROTARY, x.savedRotational = x.rotational);
  if (x.invertStepper != x.savedInvertStepper) pref.putBool(PREF_X_INVERT_DIR, x.savedInvertStepper = x.invertStepper);
  if (x.invertEnable != x.savedInvertEnable) pref.putBool(PREF_X_INVERT_ENA, x.savedInvertEnable = x.invertEnable);
  if (x.invertDisplay != x.savedInvertDisplay) pref.putBool(PREF_X_INVERT_DISP, x.savedInvertDisplay = x.invertDisplay);
  if (x.estopSteps != x.savedEstopSteps) pref.putLong(PREF_X_ESTOP, x.savedEstopSteps = x.estopSteps);
  if (x.nativeSteps != x.savedNativeSteps) pref.putLong(PREF_X_NATIVE_STEPS, x.savedNativeSteps = x.nativeSteps);
  if (x.motorGear != x.savedMotorGear) pref.putLong(PREF_X_M_GEAR, x.savedMotorGear = x.motorGear);
  if (x.axisGear != x.savedAxisGear) pref.putLong(PREF_X_A_GEAR, x.savedAxisGear = x.axisGear);
  if (x.speedStart != x.savedSpeedStart) pref.putLong(PREF_X_SPEED_START, x.savedSpeedStart = x.speedStart);
  if (x.speedManualMove != x.savedSpeedManualMove) pref.putLong(PREF_X_SPEED_MAX, x.savedSpeedManualMove = x.speedManualMove);
  if (x.acceleration != x.savedAcceleration) pref.putLong(PREF_X_ACCEL, x.savedAcceleration = x.acceleration);
  if (x.needsRest != x.savedNeedsRest) pref.putBool(PREF_X_REST, x.savedNeedsRest = x.needsRest);
  if (x.maxTravelMm != x.savedMaxTravelMm) {
    pref.putLong(PREF_X_TRAVEL, x.savedMaxTravelMm = x.maxTravelMm);
    recalculateEstopSteps(&x);
  }
  if (x.screwPitch != x.savedScrewPitch) {
    pref.putFloat(PREF_X_PITCH, x.savedScrewPitch = x.screwPitch);
    recalculateEstopSteps(&x);
    calculateBacklashSteps(&x);
  }
  // A1_SetupMenu
  if (a1.active != a1.savedActive) pref.putBool(PREF_A1_ACTIVE, a1.savedActive = a1.active);
  if (a1.rotational != a1.savedRotational) pref.putBool(PREF_A1_ROTARY, a1.savedRotational = a1.rotational);
  if (a1.invertStepper != a1.savedInvertStepper) pref.putBool(PREF_A1_INVERT_DIR, a1.savedInvertStepper = a1.invertStepper);
  if (a1.invertEnable != a1.savedInvertEnable) pref.putBool(PREF_A1_INVERT_ENA, a1.savedInvertEnable = a1.invertEnable);
  if (a1.invertDisplay != a1.savedInvertDisplay) pref.putBool(PREF_A1_INVERT_DISP, a1.savedInvertDisplay = a1.invertDisplay);
  if (a1.estopSteps != a1.savedEstopSteps) pref.putLong(PREF_A1_ESTOP, a1.savedEstopSteps = a1.estopSteps);
  if (a1.nativeSteps != a1.savedNativeSteps) pref.putLong(PREF_A1_NATIVE_STEPS, a1.savedNativeSteps = a1.nativeSteps);
  if (a1.motorGear != a1.savedMotorGear) pref.putLong(PREF_A1_M_GEAR, a1.savedMotorGear = a1.motorGear);
  if (a1.axisGear != a1.savedAxisGear) pref.putLong(PREF_A1_A_GEAR, a1.savedAxisGear = a1.axisGear);
  if (a1.speedStart != a1.savedSpeedStart) pref.putLong(PREF_A1_SPEED_START, a1.savedSpeedStart = a1.speedStart);
  if (a1.speedManualMove != a1.savedSpeedManualMove) pref.putLong(PREF_A1_SPEED_MAX, a1.savedSpeedManualMove = a1.speedManualMove);
  if (a1.acceleration != a1.savedAcceleration) pref.putLong(PREF_A1_ACCEL, a1.savedAcceleration = a1.acceleration);
  if (a1.needsRest != a1.savedNeedsRest) pref.putBool(PREF_A1_REST, a1.savedNeedsRest = a1.needsRest);
  if (a1.maxTravelMm != x.savedMaxTravelMm) {
    pref.putLong(PREF_A1_TRAVEL, a1.savedMaxTravelMm = a1.maxTravelMm);
    recalculateEstopSteps(&a1);
  }
  if (a1.screwPitch != a1.savedScrewPitch) {
    pref.putFloat(PREF_A1_PITCH, a1.savedScrewPitch = a1.screwPitch);
    recalculateEstopSteps(&a1);
    calculateBacklashSteps(&a1);
  }
  // Spindle
  if (spindleSettings.backlash != spindleSettings.savedBacklash) pref.putInt(PREF_SPINDLE_BACKLASH, spindleSettings.savedBacklash = spindleSettings.backlash);  
  // Inversion (Hardware Level)
  if (spindleSettings.invert != spindleSettings.savedInvert) {
    pref.putBool(PREF_SPINDLE_E_INVERT, spindleSettings.savedInvert = spindleSettings.invert);
    if (spindleSettings.unit != NULL) {
      applyHardwareInversion(spindleSettings.chanA, spindleSettings.chanB, spindleSettings.invert);
    }
  }
  // Glitch Filter (Hardware Level)
  if (spindleSettings.filter != spindleSettings.savedFilter) {
    pref.putInt(PREF_SPINDLE_FILTER, spindleSettings.savedFilter = spindleSettings.filter);
    if (spindleSettings.unit != NULL) {
      pcnt_glitch_filter_config_t filter_config = { .max_glitch_ns = (uint32_t)min((long)spindleSettings.filter, 1023L) };
      pcnt_unit_set_glitch_filter(spindleSettings.unit, &filter_config);
    }
  }
  // Gears & Native PPR (Logic Level)
  if (spindleSettings.nativePpr != spindleSettings.savedNativePpr ||
      spindleSettings.encGear != spindleSettings.savedEncGear ||
      spindleSettings.spinGear != spindleSettings.savedSpinGear) {
      pref.putLong(PREF_SPINDLE_NATIVE, spindleSettings.savedNativePpr = spindleSettings.nativePpr);
      pref.putLong(PREF_SPINDLE_E_GEAR, spindleSettings.savedEncGear = spindleSettings.encGear);
      pref.putLong(PREF_SPINDLE_S_GEAR, spindleSettings.savedSpinGear = spindleSettings.spinGear);
      recalculateSpindlePPR(); 
  }
  // Handwheel 1
  if (pulse1.ppr != pulse1.savedPpr) pref.putLong(PREF_PULSE_1_PPR, pulse1.savedPpr = pulse1.ppr);
  if (pulse1.axisIndex != pulse1.savedAxisIndex) pref.putInt(PREF_PULSE_1_AXIS, pulse1.savedAxisIndex = pulse1.axisIndex);
  if (pulse1.active != pulse1.savedActive) pref.putBool(PREF_PULSE_1_ACTIVE, pulse1.savedActive = pulse1.active);
  if (pulse1.invert != pulse1.savedInvert) pref.putBool(PREF_PULSE_1_INVERT, pulse1.savedInvert = pulse1.invert);
  if (pulse1.filter != pulse1.savedFilter) pref.putLong(PREF_PULSE_1_FILTER, pulse1.savedFilter = pulse1.filter);
  // Handwheel 2
  if (pulse2.ppr != pulse2.savedPpr) pref.putLong(PREF_PULSE_2_PPR, pulse2.savedPpr = pulse2.ppr);
  if (pulse2.axisIndex != pulse2.savedAxisIndex) pref.putInt(PREF_PULSE_2_AXIS, pulse2.savedAxisIndex = pulse2.axisIndex);
  if (pulse2.active != pulse2.savedActive) pref.putBool(PREF_PULSE_2_ACTIVE, pulse2.savedActive = pulse2.active);
  if (pulse2.invert != pulse2.savedInvert) pref.putBool(PREF_PULSE_2_INVERT, pulse2.savedInvert = pulse2.invert);
  if (pulse2.filter != pulse2.savedFilter) pref.putLong(PREF_PULSE_2_FILTER, pulse2.savedFilter = pulse2.filter);
  // Save Scale Z
  if (scaleZ.active != scaleZ.savedActive) pref.putBool(PREF_SCALE_Z_ACTIVE, scaleZ.savedActive = scaleZ.active);
  if (scaleZ.invert != scaleZ.savedInvert) pref.putBool(PREF_SCALE_Z_INVERT, scaleZ.savedInvert = scaleZ.invert);
  if (abs(scaleZ.ppr - scaleZ.savedPpr) > 0.001) pref.putFloat(PREF_SCALE_Z_PPR, scaleZ.savedPpr = scaleZ.ppr);
  if (scaleZ.filter != scaleZ.savedFilter) {
    pref.putInt(PREF_SCALE_Z_FILTER, scaleZ.savedFilter = scaleZ.filter);
    if (scaleZ.unit != NULL) {
      pcnt_glitch_filter_config_t filter_config = { .max_glitch_ns = (uint32_t)min((long)scaleZ.filter, 1023L) };
      pcnt_unit_set_glitch_filter(scaleZ.unit, &filter_config);
    }
  }
  // Save Scale X
  if (scaleX.active != scaleX.savedActive) pref.putBool(PREF_SCALE_X_ACTIVE, scaleX.savedActive = scaleX.active);
  if (scaleX.invert != scaleX.savedInvert) pref.putBool(PREF_SCALE_X_INVERT, scaleX.savedInvert = scaleX.invert);
  if (abs(scaleX.ppr - scaleX.savedPpr) > 0.001) pref.putFloat(PREF_SCALE_X_PPR, scaleX.savedPpr = scaleX.ppr);
  if (scaleX.filter != scaleX.savedFilter) {
    pref.putInt(PREF_SCALE_X_FILTER, scaleX.savedFilter = scaleX.filter);
    if (scaleX.unit != NULL) {
      pcnt_glitch_filter_config_t filter_config = { .max_glitch_ns = (uint32_t)min((long)scaleX.filter, 1023L) };
      pcnt_unit_set_glitch_filter(scaleX.unit, &filter_config);
    }
  }
  //Save Joystick
  if (joystickActive != savedJoystickActive) pref.putBool("joy_act", savedJoystickActive = joystickActive);
  if (joystickType != savedJoystickType) pref.putInt("joy_type", savedJoystickType = joystickType);
  if (joystickFastMove != savedJoystickFastMove) pref.putInt("joy_fast", savedJoystickFastMove = joystickFastMove);
  if (fastMaxSpeed != savedFastMaxSpeed) {
    pref.putInt("fast_max_spd", savedFastMaxSpeed = fastMaxSpeed);
} 

if (joySpeedFactorFastZ != savedJoySpeedFactorFastZ) {
    pref.putFloat("joy_fast_spd_z", savedJoySpeedFactorFastZ = joySpeedFactorFastZ);
}
if (fastMaxSpeedZ != savedFastMaxSpeedZ) {
    pref.putInt("fast_max_z", savedFastMaxSpeedZ = fastMaxSpeedZ);
}
if (joySpeedFactorFastX != savedJoySpeedFactorFastX) {
    pref.putFloat("joy_fast_spd_x", savedJoySpeedFactorFastX = joySpeedFactorFastX);
}
if (fastMaxSpeedX != savedFastMaxSpeedX) {
    pref.putInt("fast_max_x", savedFastMaxSpeedX = fastMaxSpeedX);
}

  // Save Feature Options
  if (optionConePreset != savedOptionConePreset) pref.putBool("opt_preset", savedOptionConePreset = optionConePreset);
  if (optionConeAuto != savedOptionConeAuto) pref.putBool("opt_auto", savedOptionConeAuto = optionConeAuto);
  if (optionThreadTaper != savedOptionThreadTaper) pref.putBool("opt_taper", savedOptionThreadTaper = optionThreadTaper);
  if (optionThreadMulti != savedOptionThreadMulti) pref.putBool("opt_multi", savedOptionThreadMulti = optionThreadMulti);
  if (optionGrindTaper != savedOptionGrindTaper) pref.putBool("opt_grtaper", savedOptionGrindTaper = optionGrindTaper); 
  if (optionShapeTaper != savedOptionShapeTaper) pref.putBool("opt_shtaper", savedOptionShapeTaper = optionShapeTaper);  
  if (optionHoldZXEnable != savedOptionHoldZXEnable) pref.putBool("opt_zxena", savedOptionHoldZXEnable = optionHoldZXEnable);
  if (optionHoldBAHome != savedOptionHoldBAHome) pref.putBool("opt_bahome", savedOptionHoldBAHome = optionHoldBAHome);
  if (optionMessages != savedOptionMessages) pref.putBool("opt_msg", savedOptionMessages = optionMessages);
  if (optionDynamicIcons != savedOptionDynamicIcons) pref.putBool("opt_dynicon", savedOptionDynamicIcons = optionDynamicIcons);
  if (optionStepIcon != savedOptionStepIcon) pref.putBool("opt_stepicon", savedOptionStepIcon = optionStepIcon);
  if (optionFixedDecimals != savedOptionFixedDecimals) {
    pref.putBool("opt_fixdec", savedOptionFixedDecimals = optionFixedDecimals);
    updatePrecisionSettings(); 
  }
  if (optionWizards != savedOptionWizards) pref.putBool("opt_wiz", savedOptionWizards = optionWizards);  
  if (optionAutoCut != savedOptionAutoCut) pref.putBool("opt_autocut", savedOptionAutoCut = optionAutoCut);
  // Save Mode Enables
  if (modesChanged) {
    for (int i = 0; i < totalModeCount; i++) {
      if (modeEnabled[i] != savedModeEnabled[i]) {
        String key = "mod" + String(i);
        pref.putBool(key.c_str(), modeEnabled[i]);
        savedModeEnabled[i] = modeEnabled[i];
      }
    }
    updateVisibleModeList();
  }
  // Timer Settings
  if (timerHoldLong != savedTimerHoldLong) pref.putLong(PREF_TIMER_LONG, savedTimerHoldLong = timerHoldLong);
  if (timerShowSummary != savedTimerShowSummary) pref.putLong(PREF_TIMER_SUM, savedTimerShowSummary = timerShowSummary);
  if (timerJogDelay != savedTimerJogDelay) pref.putLong(PREF_TIMER_JOG, savedTimerJogDelay = timerJogDelay);
  // Bolt Wizard Settings
  if (boltWiz.rawDiam != boltWiz.savedRawDiam) pref.putLong(PREF_BOLT_WIZ_RAW, boltWiz.savedRawDiam = boltWiz.rawDiam);
  if (boltWiz.targetDiam != boltWiz.savedTargetDiam) pref.putLong(PREF_BOLT_WIZ_TRG, boltWiz.savedTargetDiam = boltWiz.targetDiam);
  if (boltWiz.length != boltWiz.savedLength) pref.putLong(PREF_BOLT_WIZ_LEN, boltWiz.savedLength = boltWiz.length);
  if (boltWiz.pitch != boltWiz.savedPitch) pref.putLong(PREF_BOLT_WIZ_PIT, boltWiz.savedPitch = boltWiz.pitch);
  if (boltWiz.maxCut != boltWiz.savedMaxCut) pref.putLong(PREF_BOLT_WIZ_CUT, boltWiz.savedMaxCut = boltWiz.maxCut);
  if (boltWiz.isInternal != boltWiz.savedIsInternal) pref.putBool(PREF_BOLT_WIZ_INT, boltWiz.savedIsInternal = boltWiz.isInternal);
  if (boltWiz.isLeftHand != boltWiz.savedIsLeftHand) pref.putBool(PREF_BOLT_WIZ_LH, boltWiz.savedIsLeftHand = boltWiz.isLeftHand);
  // Shaft Wizard Settings
  if (shaftWiz.rawDiam != shaftWiz.savedRawDiam) pref.putLong(PREF_SHAFT_WIZ_RAW, shaftWiz.savedRawDiam = shaftWiz.rawDiam);
  if (shaftWiz.target1Diam != shaftWiz.savedTarget1Diam) pref.putLong(PREF_SHAFT_WIZ_TRG1, shaftWiz.savedTarget1Diam = shaftWiz.target1Diam);
  if (shaftWiz.length1 != shaftWiz.savedLength1) pref.putLong(PREF_SHAFT_WIZ_LEN1, shaftWiz.savedLength1 = shaftWiz.length1);
  if (shaftWiz.target2Diam != shaftWiz.savedTarget2Diam) pref.putLong(PREF_SHAFT_WIZ_TRG2, shaftWiz.savedTarget2Diam = shaftWiz.target2Diam);
  if (shaftWiz.length2 != shaftWiz.savedLength2) pref.putLong(PREF_SHAFT_WIZ_LEN2, shaftWiz.savedLength2 = shaftWiz.length2); 
  if (shaftWiz.maxCut != shaftWiz.savedMaxCut) pref.putLong(PREF_SHAFT_WIZ_CUT, shaftWiz.savedMaxCut = shaftWiz.maxCut);
  if (shaftWiz.isInternal != shaftWiz.savedIsInternal) pref.putBool(PREF_SHAFT_WIZ_INT, shaftWiz.savedIsInternal = shaftWiz.isInternal);
  // Cone Wizard Settings
  if (coneWiz.rawDiam != coneWiz.savedRawDiam) pref.putLong(PREF_CONE_WIZ_RAW, coneWiz.savedRawDiam = coneWiz.rawDiam);
  if (coneWiz.bigDiam != coneWiz.savedBigDiam) pref.putLong(PREF_CONE_WIZ_BIG, coneWiz.savedBigDiam = coneWiz.bigDiam);
  if (coneWiz.turnLength != coneWiz.savedTurnLength) pref.putLong(PREF_CONE_WIZ_LENT, coneWiz.savedTurnLength = coneWiz.turnLength);
  if (coneWiz.coneLength != coneWiz.savedConeLength) pref.putLong(PREF_CONE_WIZ_LENC, coneWiz.savedConeLength = coneWiz.coneLength);  
  if (coneWiz.ratioIndex != coneWiz.savedRatioIndex) pref.putLong(PREF_CONE_WIZ_RIDX, coneWiz.savedRatioIndex = coneWiz.ratioIndex);
  if (coneWiz.customRatio != coneWiz.savedCustomRatio) pref.putFloat(PREF_CONE_WIZ_CUST, coneWiz.savedCustomRatio = coneWiz.customRatio);
  if (coneWiz.maxCut != coneWiz.savedMaxCut) pref.putLong(PREF_CONE_WIZ_CUT, coneWiz.savedMaxCut = coneWiz.maxCut);
  if (coneWiz.isInternal != coneWiz.savedIsInternal) pref.putBool(PREF_CONE_WIZ_INT, coneWiz.savedIsInternal = coneWiz.isInternal);
  // Ball Wizard Settings
  if (ballWiz.rawDiam != ballWiz.savedRawDiam) pref.putLong(PREF_BALL_WIZ_RAW, ballWiz.savedRawDiam = ballWiz.rawDiam);
  if (ballWiz.ballDiam != ballWiz.savedBallDiam) pref.putLong(PREF_BALL_WIZ_BALL, ballWiz.savedBallDiam = ballWiz.ballDiam);
  if (ballWiz.stemDiam != ballWiz.savedStemDiam) pref.putLong(PREF_BALL_WIZ_STEM, ballWiz.savedStemDiam = ballWiz.stemDiam);
  if (ballWiz.toolWidth != ballWiz.savedToolWidth) pref.putLong(PREF_BALL_WIZ_TOOL, ballWiz.savedToolWidth = ballWiz.toolWidth);
  if (ballWiz.maxCut != ballWiz.savedMaxCut) pref.putLong(PREF_BALL_WIZ_CUT, ballWiz.savedMaxCut = ballWiz.maxCut);
  // Standard Stops
  if (pref.getLong("z_lstop") != z.stdLeftStop) pref.putLong("z_lstop", z.stdLeftStop);
  if (pref.getLong("z_rstop") != z.stdRightStop) pref.putLong("z_rstop", z.stdRightStop);
  if (pref.getLong("x_lstop") != x.stdLeftStop) pref.putLong("x_lstop", x.stdLeftStop);
  if (pref.getLong("x_rstop") != x.stdRightStop) pref.putLong("x_rstop", x.stdRightStop);
  // Save WiFi Credentials
  if (wifiSSID != savedWifiSSID) pref.putString("wifi_ssid", wifiSSID); savedWifiSSID = wifiSSID;
  if (wifiPassword != savedWifiPassword) pref.putString("wifi_pass", wifiPassword);savedWifiPassword = wifiPassword;
  pref.end();
  return true;
}

void reset() {
  z.leftStop = LONG_MAX;
  z.nextLeftStopFlag = false;
  z.rightStop = LONG_MIN;
  z.nextRightStopFlag = false;
  z.originPos = 0;
  z.posGlobal = 0;
  z.motorPos = 0;
  z.pendingPos = 0;
  z.disabled = false;
  x.leftStop = LONG_MAX;
  x.nextLeftStopFlag = false;
  x.rightStop = LONG_MIN;
  x.nextRightStopFlag = false;
  x.originPos = 0;
  x.posGlobal = 0;
  x.motorPos = 0;
  x.pendingPos = 0;
  x.disabled = false;
  a1.leftStop = LONG_MAX;
  a1.nextLeftStopFlag = false;
  a1.rightStop = LONG_MIN;
  a1.nextRightStopFlag = false;
  a1.originPos = 0;
  a1.posGlobal = 0;
  a1.motorPos = 0;
  a1.pendingPos = 0;
  a1.disabled = false;
  setDupr(0);
  setStarts(1);
  moveStep = MOVE_STEP_1;
  setModeFromTask(MODE_NORMAL);
  measure = MEASURE_METRIC;
  showTacho = false;
  showAngle = false;
  setConeRatio(1);
  auxForward = true;
}

void forceFactoryReset() {
  Preferences pref;
  pref.begin(PREF_NAMESPACE); // Open the memory storage
  pref.clear(); // This deletes ALL keys in the namespace
  pref.putLong(PREF_DUPR, 1);
  // --- Z_Defaults ---
  pref.putFloat(PREF_Z_PITCH, SCREW_Z_DU);
  pref.putBool(PREF_Z_INVERT_DIR, INVERT_Z_DIR);
  pref.putBool(PREF_Z_INVERT_ENA, INVERT_Z_ENA);
  pref.putBool(PREF_Z_INVERT_DISP, INVERT_Z_DISP);
  pref.putBool(PREF_Z_ACTIVE, ACTIVE_Z);
  pref.putBool(PREF_Z_ROTARY, ROTARY_Z);
  pref.putLong(PREF_BACKLASH_Z, BACKLASH_DU_Z);
  pref.putLong(PREF_POS_Z, 0);
  pref.putLong(PREF_Z_NATIVE_STEPS, NATIVE_STEPS_Z);
  pref.putLong(PREF_Z_M_GEAR, MOTOR_GEAR_Z);
  pref.putLong(PREF_Z_A_GEAR, AXIS_GEAR_Z);
  pref.putLong(PREF_Z_SPEED_START, SPEED_START_Z);
  pref.putLong(PREF_Z_SPEED_MAX, SPEED_MANUAL_MOVE_Z);
  pref.putLong(PREF_Z_ACCEL, ACCELERATION_Z);
  pref.putBool(PREF_Z_REST, NEEDS_REST_Z);
  pref.putLong(PREF_Z_TRAVEL, MAX_TRAVEL_MM_Z);   
  // --- X_Defaults ---
  pref.putFloat(PREF_X_PITCH, SCREW_X_DU);
  pref.putBool(PREF_X_INVERT_DIR, INVERT_X_DIR);
  pref.putBool(PREF_X_INVERT_ENA, INVERT_X_ENA);
  pref.putBool(PREF_X_INVERT_DISP, INVERT_X_DISP);
  pref.putBool(PREF_X_ACTIVE, ACTIVE_X);
  pref.putBool(PREF_X_ROTARY, ROTARY_X);
  pref.putLong(PREF_BACKLASH_X, BACKLASH_DU_X);
  pref.putLong(PREF_POS_X, 0); // Reset position
  pref.putLong(PREF_X_NATIVE_STEPS, NATIVE_STEPS_X);
  pref.putLong(PREF_X_M_GEAR, MOTOR_GEAR_X);
  pref.putLong(PREF_X_A_GEAR, AXIS_GEAR_X);
  pref.putLong(PREF_X_SPEED_START, SPEED_START_X);
  pref.putLong(PREF_X_SPEED_MAX, SPEED_MANUAL_MOVE_X);
  pref.putLong(PREF_X_ACCEL, ACCELERATION_X);
  pref.putBool(PREF_X_REST, NEEDS_REST_X);
  pref.putBool(PREF_X_REST, NEEDS_REST_X);
  // --- A1_Defaults ---
  pref.putFloat(PREF_A1_PITCH, SCREW_A1_DU);
  pref.putBool(PREF_A1_INVERT_DIR, INVERT_A1_DIR);
  pref.putBool(PREF_A1_INVERT_ENA, INVERT_A1_ENA);
  pref.putBool(PREF_A1_INVERT_DISP, INVERT_A1_DISP);
  pref.putBool(PREF_A1_ACTIVE, ACTIVE_A1);
  pref.putBool(PREF_A1_ROTARY, ROTARY_A1);
  pref.putLong(PREF_BACKLASH_A1, BACKLASH_DU_A1);
  pref.putLong(PREF_POS_A1, 0); // Reset position
  pref.putLong(PREF_A1_NATIVE_STEPS, NATIVE_STEPS_A1);
  pref.putLong(PREF_A1_M_GEAR, MOTOR_GEAR_A1);
  pref.putLong(PREF_A1_A_GEAR, AXIS_GEAR_A1);
  pref.putLong(PREF_A1_SPEED_START, SPEED_START_A1);
  pref.putLong(PREF_A1_SPEED_MAX, SPEED_MANUAL_MOVE_A1);
  pref.putLong(PREF_A1_ACCEL, ACCELERATION_A1);
  pref.putBool(PREF_A1_REST, NEEDS_REST_A1);
  // --- Spindle Defaults ---
  pref.putLong(PREF_SPINDLE_E_INVERT, SPINDLE_ENC_INVERT);
  pref.putLong(PREF_SPINDLE_NATIVE, SPINDLE_NATIVE_PPR);
  pref.putLong(PREF_SPINDLE_E_GEAR, SPINDLE_ENC_GEAR);
  pref.putLong(PREF_SPINDLE_S_GEAR, SPINDLE_SPIN_GEAR);
  pref.putInt(PREF_SPINDLE_BACKLASH, SPINDLE_BACKLASH);
  pref.putInt(PREF_SPINDLE_FILTER, SPINDLE_FILTER_NS);    
  // --- Pulse_1 Defaults ---
  pref.putLong(PREF_PULSE_1_PPR, PULSE_PER_REVOLUTION);
  pref.putInt(PREF_PULSE_1_AXIS, PULSE_1_AXIS); // Default to Z (0)
  pref.putBool(PREF_PULSE_1_ACTIVE, PULSE_1_ACTIVE);
  pref.putBool(PREF_PULSE_1_INVERT, PULSE_1_INVERT);
  pref.putLong(PREF_PULSE_1_FILTER, PULSE_MIN_WIDTH_US);  
  // --- Pulse_2 Defaults ---
  pref.putLong(PREF_PULSE_2_PPR, PULSE_PER_REVOLUTION);  
  pref.putInt(PREF_PULSE_2_AXIS, PULSE_2_AXIS); // Default to X (1)
  pref.putBool(PREF_PULSE_2_ACTIVE, PULSE_2_ACTIVE);
  pref.putBool(PREF_PULSE_2_INVERT, PULSE_2_INVERT);
  pref.putLong(PREF_PULSE_2_FILTER, PULSE_MIN_WIDTH_US);
 // --- Scale_Z Defaults ---
  pref.putBool(PREF_SCALE_Z_ACTIVE, SCALE_Z_ACTIVE);
  pref.putBool(PREF_SCALE_Z_INVERT, SCALE_Z_INVERT);
  pref.putFloat(PREF_SCALE_Z_PPR, SCALE_PPR);
  pref.putInt(PREF_SCALE_Z_FILTER, SCALE_FILTER_NS);
  // --- Scale_X Defaults ---
  pref.putBool(PREF_SCALE_X_ACTIVE, SCALE_X_ACTIVE);
  pref.putBool(PREF_SCALE_X_INVERT, SCALE_X_INVERT);
  pref.putFloat(PREF_SCALE_X_PPR, SCALE_PPR);
  pref.putInt(PREF_SCALE_X_FILTER, SCALE_FILTER_NS);
  // --- Restore Timer Defaults ---
  pref.putLong(PREF_TIMER_LONG, TIMER_HOLD_LONG);
  pref.putLong(PREF_TIMER_SUM, TIMER_SHOW_SUMMARY);
  pref.putLong(PREF_TIMER_JOG, TIMER_JOG_DELAY);
  pref.end();

  // Force RAM update immediately so the machine doesn't crash on this run
  dupr = 1;
  // Axis Z
  z.screwPitch = SCREW_Z_DU;
  z.invertStepper = INVERT_Z_DIR;
  z.invertEnable = INVERT_Z_ENA;
  z.invertDisplay = INVERT_Z_DISP;
  z.active = ACTIVE_Z;
  z.rotational = ROTARY_Z;
  z.backlash = BACKLASH_DU_Z;
  z.nativeSteps = NATIVE_STEPS_Z;
  z.motorGear = MOTOR_GEAR_Z;
  z.axisGear = AXIS_GEAR_Z;
  z.speedStart = SPEED_START_Z;
  z.speedManualMove = SPEED_MANUAL_MOVE_Z;
  z.acceleration = ACCELERATION_Z;
  z.needsRest = NEEDS_REST_Z;
  z.maxTravelMm = MAX_TRAVEL_MM_Z;
  calculateBacklashSteps(&z);
  recalculateMotorSteps(&z); 
  recalculateEstopSteps(&z);
  // Axis X
  x.screwPitch = SCREW_X_DU;
  x.invertStepper = INVERT_X_DIR;
  x.invertEnable = INVERT_X_ENA;
  x.invertDisplay = INVERT_X_DISP;
  x.active = ACTIVE_X;
  x.rotational = ROTARY_X;
  x.backlash = BACKLASH_DU_X;
  x.nativeSteps = NATIVE_STEPS_X;
  x.motorGear = MOTOR_GEAR_X;
  x.axisGear = AXIS_GEAR_X;
  x.speedStart = SPEED_START_X;
  x.speedManualMove = SPEED_MANUAL_MOVE_X;
  x.acceleration = ACCELERATION_X;
  x.needsRest = NEEDS_REST_X;
  x.maxTravelMm = MAX_TRAVEL_MM_X;
  calculateBacklashSteps(&x);
  recalculateMotorSteps(&x); 
  recalculateEstopSteps(&x);
  // Axis A1
  a1.screwPitch = SCREW_A1_DU;
  a1.invertStepper = INVERT_A1_DIR;
  a1.invertEnable = INVERT_A1_ENA;
  a1.invertDisplay = INVERT_A1_DISP;
  a1.active = ACTIVE_A1;
  a1.rotational = ROTARY_A1;
  a1.backlash = BACKLASH_DU_A1;
  a1.nativeSteps = NATIVE_STEPS_A1;
  a1.motorGear = MOTOR_GEAR_A1;
  a1.axisGear = AXIS_GEAR_A1;
  a1.speedStart = SPEED_START_A1;
  a1.speedManualMove = SPEED_MANUAL_MOVE_A1;
  a1.acceleration = ACCELERATION_A1;
  a1.needsRest = NEEDS_REST_A1;
  a1.maxTravelMm = MAX_TRAVEL_MM_A1;
  calculateBacklashSteps(&a1);
  recalculateMotorSteps(&a1); 
  recalculateEstopSteps(&a1);
  // Spindle
  spindleSettings.invert = SPINDLE_ENC_INVERT; 
  spindleSettings.ppr = SPINDLE_NATIVE_PPR;   
  spindleSettings.encGear = SPINDLE_ENC_GEAR;
  spindleSettings.spinGear = SPINDLE_SPIN_GEAR;
  spindleSettings.backlash = SPINDLE_BACKLASH;
  // Pulse 1
  pulse1.ppr = PULSE_PER_REVOLUTION;
  pulse1.axisIndex = PULSE_1_AXIS; // Default to Z (0)
  pulse1.active = PULSE_1_ACTIVE;
  pulse1.invert = PULSE_1_INVERT;
  pulse1.filter = PULSE_MIN_WIDTH_US;
  // Pulse 2
  pulse2.ppr = PULSE_PER_REVOLUTION;  
  pulse2.axisIndex = PULSE_2_AXIS; // Default to X (1)
  pulse2.active = PULSE_2_ACTIVE;
  pulse2.invert = PULSE_2_INVERT;
  pulse2.filter = PULSE_MIN_WIDTH_US; 
  // Scale Z  
  scaleZ.active = SCALE_Z_ACTIVE;
  scaleZ.invert = SCALE_Z_INVERT;  
  scaleZ.ppr = SCALE_PPR;
  scaleZ.filter = SCALE_FILTER_NS;
  // Scale X
  scaleX.active = SCALE_X_ACTIVE;
  scaleX.invert = SCALE_X_INVERT;  
  scaleX.ppr = SCALE_PPR;
  scaleX.filter = SCALE_FILTER_NS;
  // Timers  
  timerHoldLong = TIMER_HOLD_LONG;
  timerShowSummary = TIMER_SHOW_SUMMARY;
  timerJogDelay = TIMER_JOG_DELAY;
 
}

//##### SETTINGS.CPP #####