//##### INTERFACE_LCD.CPP ######
#include "interface_LCD.h"
#include <Preferences.h>
#include "globals.h"
#include "config_setup.h"
#include "config_hardware.h"
#include "menus_LCD.h"
#include "motion.h"
#include "gcode.h"
#include "interface_web.h" 
#include "types.h"
// --- HoldPlusMinus ---
Ticker plusButtonTicker;
Ticker minusButtonTicker;

// --- Keypad ---
Adafruit_TCA8418 keypad;

// Создайте основной список. Теперь это ЕДИНСТВЕННЫЙ ИСТОЧНИК ДОСТОВЕРНОЙ ИНФОРМАЦИИ о соотношениях конусов.
// Вы можете свободно добавлять или удалять элементы из этого списка.
const ConeSetting coneOptions[] = {  
  {"C", 0.0},       //Вводите любое значение с помощью цифровой клавиатуры.
  {"THRD", 0.0625}, //Metric threads
  {"MT2", 0.050},   //Morse Taper 2
  {"MT3", 0.052},   //Morse Taper 2
  {"BT", 0.2917},   //BT, NT, SK Taper
  {"ER", 0.281},    //ER Collets
  {"B", 0.050}      //B Taper for e.g drill chucks
};
const int NUM_CONE_OPTIONS = sizeof(coneOptions) / sizeof(coneOptions[0]);
int coneSelectionIndex = 0;
float coneRatioPreview = 1.0;

//##### МЕНЮ НАСТРОЙКИ РЕЖИМА #####
// Функции проверки
// Они зависят от символов 'x' и 'a1', которые видны через globals.h
bool isAlwaysActive() { return true; }
bool isXActive() { return x.active; }
bool isA1Active() { return a1.active; }

const ModeInfo allModes[] = {
  { "SHESTER", MODE_NORMAL,   isAlwaysActive },
  { "ASINHR",  MODE_ASYNC,    isAlwaysActive },
  { "KONUS",   MODE_CONE,     isAlwaysActive },
  { "TOCHIT",  MODE_TURN,     isAlwaysActive },
  { "TOREC",   MODE_FACE,     isAlwaysActive },
  { "OTREZ",   MODE_CUT,      isAlwaysActive },
  { "REZBA",   MODE_THREAD,   isAlwaysActive },
  { "ELLIPS",  MODE_ELLIPSE,  isXActive },
  { "SVERL",   MODE_DRILL,    isXActive },
  { "SHLIF",   MODE_GRIND,    isXActive },
  { "FORMA",   MODE_SHAPE,    isXActive },
  { "GCODE",   MODE_GCODE,    isXActive },
  { "A1",      MODE_A1,       isA1Active }
};

const int totalModeCount = sizeof(allModes) / sizeof(allModes[0]);
int modeConfigSelected = 0;
int modeConfigTopItem = 0;
bool modeEnabled[totalModeCount]; // Defaults to true.
bool savedModeEnabled[totalModeCount];
int visibleModeIndices[totalModeCount]; 
int numVisibleModes = 0;

// Helper to find the index of a mode in the master list
int getMasterModeIdx(int modeConst) {
  for (int i = 0; i < totalModeCount; i++) {
    if (allModes[i].mode_const == modeConst) return i;
  }
  return -1; // Not found
}

void updateVisibleModeList() {
  numVisibleModes = 0;
  for (int i = 0; i < totalModeCount; i++) {
    // FILTER: Only include modes that are NOT "Always Active"
    // (Meaning they require specific hardware like X or A1)
    if (allModes[i].isActive != isAlwaysActive) {
      visibleModeIndices[numVisibleModes] = i;
      numVisibleModes++;
    } else { // Safety: Force hidden modes to be enabled internally
      modeEnabled[i] = true;
    }
  }
}

// Основной список циклов для кнопки B_MODE_OTHER
const int modeCycleList[] = {
  MODE_ASYNC,
  MODE_NORMAL,
  MODE_ELLIPSE,
  MODE_DRILL,
  MODE_GRIND,
  MODE_SHAPE,
  MODE_GCODE,
  MODE_A1
};
const int modeCycleCount = sizeof(modeCycleList) / sizeof(modeCycleList[0]);

void beep() {
    digitalWrite(BUZZ, HIGH);
    delay(1300);   // длительность звука 1500 мс (можно изменить)
    digitalWrite(BUZZ, LOW);
}

void beepshort() {
    digitalWrite(BUZZ, HIGH);
    delay(750);   // длительность звука 750 мс (можно изменить)
    digitalWrite(BUZZ, LOW);
}

void updatePrecisionSettings() {
  if (optionFixedDecimals) { // --- FIXED DECIMAL VALUES ---
    prec.metric = 2;              // метрическая система с двумя десятичными знаками
    prec.imperial = 3;            // имперская система с тремя десятичными знаками
    prec.coneRatio = 4;           // Коэффициент конуса 4 десятичных знака
    prec.coneDivisor = 10000.0;;  // связано с коэффициентом конусности (10^prec.coneRatio)
    prec.axis = 0;                // специальный код "0" для printDeciMicros
    prec.dupr = 3;                // изменить значение на цифровой клавиатуре на 3 знака после запятой
  } else { // --- ДИНАМИЧЕСКИЕ ДЕСЯТИЧНЫЕ ЗНАЧЕНИЯ ---
    prec.metric = 5;
    prec.imperial = 5;
    prec.coneRatio = 5;
    prec.coneDivisor = 100000.0;
    prec.axis = 3;
    prec.dupr = 5;
  }
}

//##### STATE SEttERS #####
void setDupr(long value) {
  // Внести изменения сразу невозможно, так как мы можем находиться в процессе разработки логики движения.
  nextDupr = value;
  nextDuprFlag = true;
}

// Вызов должен производиться при удержании кнопки motionMutex.
void applyDupr() {
  if (nextDupr == dupr) return;
  dupr = nextDupr;
  markOrigin();
  if (mode == MODE_ASYNC || mode == MODE_A1) {
    updateAsyncTimerSettings();
  }
}

void setStarts(int value) {
  // Внести изменения сразу невозможно, так как мы можем находиться в процессе разработки логики движения.
  nextStarts = value;
  nextStartsFlag = true;
  lcdHashLine1 = LCD_HASH_INITIAL; // Invalidate Line 1 (Pitch)
  lcdHashLine3 = LCD_HASH_INITIAL; // Invalidate Line 3 ("Pass X of Y")
}

//Вызов должен производиться при удержании кнопки motionMutex.
void applyStarts() {
  if (starts == nextStarts) return;
  starts = nextStarts;
  markOrigin();
}

void setModeFromTask(int value) {
  if (mode == value) return;
  nextMode = value;
  nextModeFlag = true;
  lcdHashLine0 = LCD_HASH_INITIAL;
  lcdHashLine1 = LCD_HASH_INITIAL;
  lcdHashLine2 = LCD_HASH_INITIAL;
  lcdHashLine3 = LCD_HASH_INITIAL;
}

void setModeFromLoop(int value) {
  if (mode == value) return;
  if (isOn) setIsOnFromLoop(false);
  if (mode == MODE_THREAD) {
    setStarts(1);
  } else if (mode == MODE_ASYNC || mode == MODE_A1) {
    timerStop(async_timer);
  }
  mode = value;
  setupIndex = 0;
  if (mode == MODE_ASYNC || mode == MODE_A1) {
    if (!timerAttached) {
      timerAttached = true;
      timerAttachInterrupt(async_timer, &onAsyncTimer);
    }
    updateAsyncTimerSettings();
   
    timerStart(async_timer);
  }
}

void setTurnPasses(int value) {
  if (isOn) beep();
  else turnPasses = value;
}

void setConeRatio(float value) {
  // Can't apply changes right away since we might be in the middle of motion logic.
  nextConeRatio = value;
  nextConeRatioFlag = true;
}

void applyConeRatio() {
  if (nextConeRatio == coneRatio) return;
  coneRatio = nextConeRatio;
  markOrigin();
}

void setMeasure(int value) {
  if (measure == value)  return;
  measure = value;
  moveStep = measure == MEASURE_METRIC ? MOVE_STEP_1 : MOVE_STEP_IMP_1;
}

//##### DISPLAY HELPERS #####
void loadStandardCustomChars() {
  lcd.createChar(customCharMmCode, customCharMm);
  currentSlotBitmaps[0] = customCharMm;
  lcd.createChar(customCharLimUpCode, customCharLimUp);
  currentSlotBitmaps[1] = customCharLimUp;
  lcd.createChar(customCharLimDownCode, customCharLimDown);
  currentSlotBitmaps[2] = customCharLimDown;
  lcd.createChar(customCharLimLeftCode, customCharLimLeft);
  currentSlotBitmaps[3] = customCharLimLeft;
  lcd.createChar(customCharLimRightCode, customCharLimRight);
  currentSlotBitmaps[4] = customCharLimRight;
  lcd.createChar(customCharLimUpDownCode, customCharLimUpDown);
  currentSlotBitmaps[5] = customCharLimUpDown;
  lcd.createChar(customCharLimLeftRightCode, customCharLimLeftRight);
  currentSlotBitmaps[SLOT_DYN_AUX] = customCharLimLeftRight;
  // Reset dynamic slots to NULL so next load fires
  currentSlotBitmaps[SLOT_DYN_MAIN] = NULL; 
}

void loadDynamicIcon(int slot, byte* bitmap) {
  // call using loadDynamicIcon(myslot, myBitmap);
  // Safety check: Valid slot?
  if (slot < 0 || slot > 7) return;
  // Efficiency check: Is this bitmap already loaded in this slot?
  if (currentSlotBitmaps[slot] != bitmap) {
    // Safety Delay (I2C Bus)
    delayMicroseconds(100); 
    lcd.createChar(slot, bitmap);
    // Update tracker
    currentSlotBitmaps[slot] = bitmap;
    // Recovery Delay (LCD Controller Speed)
    delayMicroseconds(500); 
    // Nuclear Option: If writing to Slot 7 corrupts Slot 0, handle it here.
    if (slot == SLOT_DYN_MAIN || SLOT_DYN_AUX) {
      lcd.createChar(customCharMmCode, customCharMm);
      currentSlotBitmaps[0] = customCharMm;
    }
  }
}

// Returns number of letters printed.
int printDeciMicrons(long deciMicrons, int precisionPointsMax) {
  bool imperial = measure != MEASURE_METRIC;
  int points = 0;
  if (optionFixedDecimals) {
    // If precisionPointsMax is 0 (defined as AXIS_PRECISION in Fixed Mode),
    // we force the standard Fixed defaults.
    if (precisionPointsMax <= 0) {
      points = imperial ? prec.imperial : prec.metric;
    } else {
      points = precisionPointsMax;
    }
  } else { // === DYNAMIC MODE (Remove Trailing Zeros) ===
    if (deciMicrons == 0) return lcd.print("0");
    // If AXIS_PRECISION (0) was passed, default to 3 for dynamic mode
    int maxPts = (precisionPointsMax <= 0) ? 3 : precisionPointsMax;
    long v = imperial ? round(deciMicrons / 25.4) : deciMicrons;
      
    if (v == 0 && maxPts >= 5) { points = 5; }
    else if ((v % 10) != 0 && maxPts >= 4) { points = 4; }
    else if ((v % 100) != 0 && maxPts >= 3) { points = 3; }
    else if ((v % 1000) != 0 && maxPts >= 2) { points = 2; }
    else if ((v % 10000) != 0 && maxPts >= 1) { points = 1; }
    // else points stays 0
  }
  double valToPrint = deciMicrons / (imperial ? 254000.0 : 10000.0);
  int count = lcd.print(valToPrint, points);
  if (imperial) count += lcd.print("\"");
  else count += lcd.write(customCharMmCode);
  return count;
}

int printDegrees(long degrees10000) {
  int points = 0;
  if ((degrees10000 % 100) != 0) { points = 3; }
  else if ((degrees10000 % 1000) != 0) { points = 2; }
  else if ((degrees10000 % 10000) != 0) { points = 1; }
  int count = lcd.print(degrees10000 / 10000.0, points);
  count += lcd.print(char(223));
  return count;
}

int printDupr(long value, int precision) {
  int count = 0;
  if (measure != MEASURE_TPI) {
    count += printDeciMicrons(value, precision);
  } else {
    float tpi = 254000.0 / value;
    if (abs(tpi - round(tpi)) < TPI_ROUND_EPSILON) {
      count += lcd.print(int(round(tpi)));
    } else {
      int tpi100 = round(tpi * 100);
      int points = 0;
      if ((tpi100 % 10) != 0) { points = 2; }
      else if ((tpi100 % 100) != 0) { points = 1; }
      count += lcd.print(tpi, points);
    }
    count += lcd.print("tpi");
  }
  return count;
}

int printAxisPos(Axis* a) {
  if (a->rotational) return printDegrees(getAxisPosDu(a));
  return printDeciMicrons(getAxisPosDu(a), prec.axis);
}

int printAxisStopDiff(Axis* a, bool addTrailingSpace) {
  int count = 0;
  if (a->rotational) {
    count = printDegrees(getAxisStopDiffDu(a));
  } else {
    count = printDeciMicrons(getAxisStopDiffDu(a), prec.axis);
  }
  if (addTrailingSpace) count += lcd.print(' ');
  return count;
}

int printAxisPosWithName(Axis* a, bool addTrailingSpace) {
  if (!a->active || a->disabled) return 0;
  int count = lcd.print(a->name);
  count += printAxisPos(a);
  if (addTrailingSpace) count += lcd.print(' ');
  return count;
}

int printNoTrailing0(float value) {
  long v = round(value * 100000);
  int points = 0;
  if ((v % 10) != 0) { points = 5; }
  else if ((v % 100) != 0) { points = 4; }
  else if ((v % 1000) != 0) { points = 3; }
  else if ((v % 10000) != 0) { points = 2; }
  else if ((v % 100000) != 0) { points = 1; }
  return lcd.print(value, points);
}

int printMode() {
  // Loop through our master list to find the current mode.
  for (int i = 0; i < totalModeCount; i++) {
    if (allModes[i].mode_const == mode) {
      // Found it. Print its label and return the length.
      return lcd.print(allModes[i].label);
    }
  }
  return 0; // Failsafe: return 0 if mode not found
}

void printLcdSpaces(int charIndex) {
  // Our screen has width 20.
  for (; charIndex < 20; charIndex++) {
    lcd.print(" ");
  }
}

int getLastSetupIndex() {
  if (mode == MODE_CONE) { 
    if (optionConeAuto) return 4;
    else return 3;
  }
  if (mode == MODE_THREAD) { 
    if (optionThreadTaper && optionThreadMulti) return 5;
    else if (optionThreadTaper || optionThreadMulti) return 4;
    else return 3;
  }
  if (mode == MODE_GRIND) {
    if (optionGrindTaper) return 4;
    else return 3;
  }
  if (mode == MODE_SHAPE) {
    if (optionShapeTaper) return 4;
    else return 3;
  }
  //Remaining modes - Added Drill and Grind
  if (mode == MODE_ELLIPSE) return 5;
  if (mode == MODE_TURN || mode == MODE_FACE || mode == MODE_CUT) return 3;
  if (mode == MODE_GCODE || mode == MODE_DRILL) return 2;
  if (mode == MODE_BOLT_WIZ || mode == MODE_SHAFT_WIZ || 
      mode == MODE_CONE_WIZ || mode == MODE_BALL_WIZ) return 1; // Just "Go?" screen
  return 0;
}

long getPassModeZStart() { // Added AutoCone, DrillMode and GrindMode
  if (mode == MODE_TURN || mode == MODE_THREAD || mode == MODE_SHAPE) return dupr > 0 ? z.rightStop : z.leftStop;
  if (mode == MODE_FACE) return auxForward ? z.rightStop : z.leftStop;
  if (mode == MODE_ELLIPSE) return dupr > 0 ? z.leftStop : z.rightStop;
  if (mode == MODE_DRILL || mode == MODE_GRIND) return z.rightStop;
  if (mode == MODE_CONE && optionConeAuto) {
    if (!auxForward && dupr < 0) return dupr > 0 ? z.rightStop : z.rightStop;
    else return dupr > 0 ? z.rightStop : z.leftStop;
  }
  return z.pos;
}

long getPassModeXStart() { // Added AutoCone, DrillMode and GrindMode
  if (mode == MODE_CONE && optionConeAuto || mode == MODE_TURN || 
      mode == MODE_THREAD || mode == MODE_DRILL || mode == MODE_GRIND || 
      mode == MODE_ELLIPSE || mode == MODE_SHAPE) return auxForward ? x.rightStop : x.leftStop;
  if (mode == MODE_FACE || mode == MODE_CUT) return dupr > 0 ? x.rightStop : x.leftStop;
  return x.pos;
}

bool needZStops() { // Added AutoCone, DrillMode and GrindMode
  return (mode == MODE_CONE && optionConeAuto) || 
          mode == MODE_TURN || mode == MODE_FACE || 
          mode == MODE_THREAD || mode == MODE_ELLIPSE || 
          mode == MODE_DRILL || mode == MODE_GRIND ||
          mode == MODE_SHAPE;
}

bool isPassMode() { // Added AutoCone, DrillMode and GrindMode
  return (mode == MODE_CONE && optionConeAuto) || 
          mode == MODE_TURN || mode == MODE_FACE || 
          mode == MODE_CUT || mode == MODE_THREAD || 
          mode == MODE_ELLIPSE || mode == MODE_DRILL || 
          mode == MODE_GRIND || mode == MODE_SHAPE;
}

const char* getLabelForRatio(double ratio) {
  const double epsilon = 0.00001;
  for (int i = 1; i < NUM_CONE_OPTIONS; i++) {
    if (fabs(ratio - coneOptions[i].ratio) < epsilon) {
      return coneOptions[i].label;
    }
  }
  return "CUST";
}

int getIndexForRatio(double ratio) {
  const double epsilon = 0.00001;
  for (int i = 1; i < NUM_CONE_OPTIONS; i++) {
    if (fabs(ratio - coneOptions[i].ratio) < epsilon) {
      return i; // Return the matching index
    }
  }
  return 0; // Default to CUST if no match is found
}

long getThreadDepthDu() {
  long currentPitchDu = abs(dupr);
  if (currentPitchDu == 0) return 0; 
  float depthFactor = 0;
  if (auxForward) { // External thread
    depthFactor = 0.614; // for 60deg Thread
    //depthFactor = 0.640; // for 55deg Thread
  } else { // Internal thread
    depthFactor = 0.541; // for 60deg Thread
    //depthFactor = 0.565; // for 55deg Thread
  }
  return round(currentPitchDu * depthFactor);
}

//##### NUMPAD LOGIC #####
// Returns TRUE if a digit or backspace was successfully processed.
bool handleDigitEntry(int keyCode, bool isPress) {
  if (!isPress) return false;
  int digit = -1;
  bool isDigit = false;
  // Map KeyCodes to Integers
  switch (keyCode) {
    case B_0: digit = 0; isDigit = true; break;
    case B_1: digit = 1; isDigit = true; break;
    case B_2: digit = 2; isDigit = true; break;
    case B_3: digit = 3; isDigit = true; break;
    case B_4: digit = 4; isDigit = true; break;
    case B_5: digit = 5; isDigit = true; break;
    case B_6: digit = 6; isDigit = true; break;
    case B_7: digit = 7; isDigit = true; break;
    case B_8: digit = 8; isDigit = true; break;
    case B_9: digit = 9; isDigit = true; break;
  }

  if (isDigit) {
    // Auto-reset buffer if this is the start of a new number
    if (!inNumpad) numpadIndex = 0; 
    // Add digit to buffer
    if (numpadIndex < 7) {
      numpadDigits[numpadIndex] = digit;
      numpadIndex++;
    }
    inNumpad = true; // Mark system as "typing"
    return true;     // Key handled
  } else if (keyCode == B_BACKSPACE) {
    if (inNumpad && numpadIndex > 0) numpadIndex--;
    inNumpad = true; // Ensure we stay in typing mode
    return true;     // Key handled
  }
  return false; // Not a digit/backspace
}

bool processNumpad(int keyCode, bool isPress) {
  // This is the same boolean we use in processKeypadEvent. It identifies
  // if we are on ANY "Set Ratio" screen that uses the preset list.
  bool inConeRatioSetup = ((mode == MODE_CONE && !optionConeAuto && setupIndex == 1) ||
                          (mode == MODE_CONE && optionConeAuto && setupIndex == 2) ||
                          (mode == MODE_THREAD && optionThreadTaper && setupIndex == 3) ||
                          (mode == MODE_GRIND && optionGrindTaper && setupIndex == 2) ||
                          (mode == MODE_SHAPE && optionShapeTaper && setupIndex == 2));
  // If we are in a ratio setup screen AND a preset is currently selected (not CUST)...
  if (isPress && inConeRatioSetup && coneSelectionIndex != 0) {
    // ...then block any attempt to type a number.
    if ((keyCode >= B_0 && keyCode <= B_9) || keyCode == B_BACKSPACE) {
      beepshort(); //
      return true; // Consume the event and stop further processing.
    }
  }

  switch (keyCode) {
    case B_0: numpadPress(0); inNumpad = true; break;
    case B_1: numpadPress(1); inNumpad = true; break;
    case B_2: numpadPress(2); inNumpad = true; break;
    case B_3: numpadPress(3); inNumpad = true; break;
    case B_4: numpadPress(4); inNumpad = true; break;
    case B_5: numpadPress(5); inNumpad = true; break;
    case B_6: numpadPress(6); inNumpad = true; break;
    case B_7: numpadPress(7); inNumpad = true; break;
    case B_8: numpadPress(8); inNumpad = true; break;
    case B_9: numpadPress(9); inNumpad = true; break;
    case B_BACKSPACE: numpadBackspace(); inNumpad = true; break;
    case B_PLUS:
    case B_MINUS:
      if (inNumpad) {
        numpadPlusMinus(keyCode == B_PLUS);
        return true;
      }
      break;
    default:
      if (inNumpad) {
        inNumpad = false;
        return processNumpadResult(keyCode);
      }
      break;
  }
  return inNumpad;
}

bool processNumpadResult(int keyCode) {
  long newDu = numpadToDeciMicrons();
  float newConeRatio = numpadToConeRatio();
  long numpadResult = getNumpadResult();
  resetNumpad();

  // Ignore numpad input unless confirmed with ON.
  if (keyCode == B_ON) {
    if (isPassMode() && setupIndex == 1) {
      setTurnPasses(int(min(PASSES_MAX, numpadResult)));
    } else if (mode == MODE_THREAD && optionThreadMulti &&  
              ((!optionThreadTaper && setupIndex == 3) ||
              (optionThreadTaper && setupIndex == 4))) {
      setStarts(numpadResult);
    } else if ((mode == MODE_CONE && !optionConeAuto && setupIndex == 1) ||
              (mode == MODE_CONE && optionConeAuto && setupIndex == 2) || 
              (mode == MODE_GRIND && optionGrindTaper && setupIndex == 2) || 
              (mode == MODE_SHAPE && optionShapeTaper && setupIndex == 2) ||
              (mode == MODE_THREAD && optionThreadTaper && setupIndex == 3)){
      if (!optionConePreset || coneSelectionIndex == 0) {
        setConeRatio(newConeRatio);
        coneRatioPreview = newConeRatio; // Sync the preview
        // Synchrinize with Cone Wizard
        coneWiz.customRatio = newConeRatio; 
        // Force both indices to 0 (CUST) just to be absolutely safe
        coneWiz.ratioIndex = 0; 
        coneSelectionIndex = 0; 
      } else {
        // If they type a number while a Preset (like MT2) is selected,
        // we ignore it and beep, because you can only type into CUST.
        beepshort(); 
      }
    } else {
      //if (abs(newDu) <= DUPR_MAX) setDupr(newDu);
      if (abs(newDu) <= DUPR_MAX && abs(newDu) >= 10) setDupr(newDu);
      else beepshort(); // Reject 0
    }
    // Don't use this ON press for starting the motion
    resetNumpad(); // Reset numpad after a successful confirmation
    return true;
  }

  // A1 Buttons
  //mode == MODE_A1 && keyCode == 
  //B_MODE_GEARS    A1_LEFT
  //B_MODE_TURN     A1_RIGHT
  //B_MODE_FACE     A1_STOPL
  //B_MODE_CONE     A1_STOPR
  //B_MODE_THREAD   A1_ZERO
  //B_MODE_CUT      A1_ENA

  // Determine Axis for Actions
  Axis* a = &x; // Default
  if (keyCode == B_STOPL || keyCode == B_STOPR || 
      keyCode == B_LEFT || keyCode == B_RIGHT || 
      keyCode == B_Z || keyCode == B_B) {
    a = &z;
  } else if (mode == MODE_A1 && 
            (keyCode == B_MODE_GEARS || keyCode == B_MODE_TURN || 
            keyCode == B_MODE_FACE || keyCode == B_MODE_CONE || 
            keyCode == B_MODE_THREAD || keyCode == B_MODE_CUT)) {
    a = &a1;
  }

  // Calculate Distance in Steps
  // Note: posDiffAbs is the DISTANCE defined by the number you typed
  long posDiffAbs = 0;
  if (a->screwPitch != 0) {
     posDiffAbs = (long)((double)(a->rotational ? numpadResult * 10 : newDu) / a->screwPitch * a->motorSteps);
  }

  switch (keyCode) {
    case B_STOPL: 
      setLeftStop(&z, z.pos + posDiffAbs);
      spindlePosSync = 0; 
      return true;
    case B_STOPR: 
      setRightStop(&z, z.pos - posDiffAbs); 
      spindlePosSync = 0;
      return true;
    case B_STOPU: 
      setLeftStop(&x, x.pos + posDiffAbs); 
      spindlePosSync = 0;
      return true;
    case B_STOPD: 
      setRightStop(&x, x.pos - posDiffAbs); 
      spindlePosSync = 0;
      return true;
    case B_MODE_CONE: 
      if (a1.active) {
        setLeftStop(&a1, a1.pos + posDiffAbs); 
        spindlePosSync = 0;
        return true;
      }
    case B_MODE_FACE: 
      if (a1.active) {
        setRightStop(&a1, a1.pos - posDiffAbs); 
        spindlePosSync = 0;
        return true;
      }
  }

  if (!isOn && (keyCode == B_LEFT || keyCode == B_RIGHT || 
      keyCode == B_UP || keyCode == B_DOWN || 
    (mode == MODE_A1 && (keyCode == B_MODE_GEARS || keyCode == B_MODE_TURN)))) {
    
    int sign = (keyCode == B_LEFT || keyCode == B_UP || (mode == MODE_A1 && keyCode == B_MODE_GEARS)) ? 1 : -1;
    long targetPos = a->pos + (posDiffAbs * sign); // Relative (Distance)
    //long targetPos = posDiffAbs * sign; // Absolute (Coordinate)

    // Safety Limits
    if (targetPos < a->rightStop) { 
      targetPos = a->rightStop; 
      beep(); 
    } else if (targetPos > a->leftStop) { 
      targetPos = a->leftStop; 
      beep(); 
    } else if (abs(targetPos - a->pos) > a->estopSteps) { 
      beep(); 
      return true; 
    }
    a->speedMax = a->speedManualMove;
    stepToFinal(a, targetPos);
    return true;
  }

  // Handle ZEROING / ORIGIN SET
  // Standard Zero: Set Current Pos = Value Typed
  // Logic: newOrigin = TargetValue - currentMotorSteps
  if (keyCode == B_Z || keyCode == B_X || (mode == MODE_A1 && keyCode == B_MODE_THREAD)) {
    // This sets the coordinate system so the current location reads as "newDu"
    a->originPos = posDiffAbs - a->pos; 
    return true;
  }

  // Diameter Setting (Center Logic)
  // Set origin so current position is Radius (Diameter / 2)
  if (keyCode == B_A || keyCode == B_B || (mode == MODE_A1 && keyCode == B_MODE_CUT)) {
    long radiusSteps = posDiffAbs / 2;
    //a->originPos =  - a->pos + radiusSteps; // New Style positive
    a->originPos = -a->pos - radiusSteps; // Old Style negative
    return true;
  }

  if (keyCode == B_STEP) {
    if (newDu > 0) moveStep = newDu;
    else beepshort();
    return true;
  }
  return true;
}

long getNumpadResult() {
  long result = 0;
  for (int i = 0; i < numpadIndex; i++) {
    result += numpadDigits[i] * pow(10, numpadIndex - 1 - i);
  }
  return result;
}

float numpadToConeRatio() {
  return getNumpadResult() / prec.coneDivisor;
}

long numpadToDeciMicrons() {
  long result = getNumpadResult();
  if (result == 0) return 0;
  if (measure == MEASURE_INCH) {
    result = result * 254;
  } else if (measure == MEASURE_TPI) {
    result = round(254000.0 / result);
  } else { // Metric
    result = result * 10;
  }
  return result;
}

void numpadPress(int digit) {
  if (!inNumpad) numpadIndex = 0;
  numpadDigits[numpadIndex] = digit;
  if (numpadIndex < 7) numpadIndex++;
  else numpadIndex = 0;
}

void numpadBackspace() {
  if (inNumpad && numpadIndex > 0) numpadIndex--;
}

void resetNumpad() {
  numpadIndex = 0;
}

void numpadPlusMinus(bool plus) {
  if (numpadDigits[numpadIndex - 1] < 9 && plus) {
    numpadDigits[numpadIndex - 1]++;
  } else if (numpadDigits[numpadIndex - 1] > 1 && !plus) {
    numpadDigits[numpadIndex - 1]--;
  }
  // TODO: implement going over 9 and below 1.
}

//##### BUTTON ACTIONS #####

extern bool isJoyMoving;
extern long customSpeedZ;
extern long customSpeedX;

void buttonPlusMinusPress(bool plus) {
  // Mutex is aquired in setDupr() and setStarts().
  bool minus = !plus;

  if (mode == MODE_THREAD && !isOn && !inNumpad && 
              ((!optionThreadTaper && setupIndex == 3) ||
              (optionThreadTaper && setupIndex == 4))) {
    if (plus && starts < STARTS_MAX) setStarts(starts + 1);
    else if (minus && starts > 1) setStarts(starts - 1);
    return; // CRITICAL: Exit after handling starts.  
  } else if (isPassMode() && setupIndex == 1 && getNumpadResult() == 0) {
    if (minus && turnPasses > 1) setTurnPasses(turnPasses - 1);
    else if (plus && turnPasses < PASSES_MAX) setTurnPasses(turnPasses + 1);
  } else if (measure != MEASURE_TPI) {
    int delta = measure == MEASURE_METRIC ? MOVE_STEP_3 : MOVE_STEP_IMP_3;
    // Switching between mm/inch/tpi often results in getting non-0 3rd and 4th
    // precision points that can't be easily controlled. Remove them.
    long normalizedDupr = normalizePitch(dupr);
    if (minus && dupr > -DUPR_MAX) setDupr(max(-DUPR_MAX, normalizedDupr - delta));
    else if (plus && dupr < DUPR_MAX) setDupr(min(DUPR_MAX, normalizedDupr + delta));
  } else { // TPI
    if (dupr == 0) {
      setDupr(plus ? 1 : -1);
    } else {
      long currentTpi = round(254000.0 / dupr);
      long tpi = currentTpi + (plus ? 1 : -1);
      long newDupr = tpi == 0 ? (plus ? DUPR_MAX : -DUPR_MAX) : round(254000.0 / tpi);
      // Happens for small pitches like 0.01mm.
      if (newDupr == dupr) newDupr += plus ? -1 : 1;
      if (newDupr != dupr && newDupr < DUPR_MAX && newDupr > -DUPR_MAX) setDupr(newDupr);
    }
  }
}

void buttonOnOffPress(bool on) {
  resetMillis = millis();
  
  // If we are in the middle of a numpad entry, B_OFF should just cancel it
  if (!on) { 
    if (inNumpad) {
      inNumpad = false;
      resetNumpad();
      lcdHashLine3 = LCD_HASH_INITIAL; // Force a redraw to clear the numpad prompt
      return;
    }

    if (z.movingManually || x.movingManually || a1.movingManually) {
      setEmergencyStop(ESTOP_OFF_MANUAL_MOVE);
    } else {
      setIsOnFromTask(on);
    }   
    setIsOnFromTask(on);
    return;
  }

  bool missingZStops = needZStops() && z.active && (z.leftStop == LONG_MAX || z.rightStop == LONG_MIN);
  bool missingXStops = x.active && (x.leftStop == LONG_MAX || x.rightStop == LONG_MIN);
  bool missingStops = (missingZStops || missingXStops); 

  if (on) {
    if (isPassMode() && missingStops) {
      beep();
      return;
    }
    // Waitstates
    if (isOn && ((mode == MODE_CONE && optionConeAuto) || 
        mode == MODE_TURN || mode == MODE_FACE || mode == MODE_THREAD || 
        mode == MODE_DRILL || mode == MODE_GRIND || mode == MODE_CUT || 
        mode == MODE_ELLIPSE || mode == MODE_SHAPE || mode == MODE_BOLT_WIZ || 
        mode == MODE_SHAFT_WIZ || mode == MODE_CONE_WIZ || mode == MODE_BALL_WIZ)) {
      int waitState = 5; // Default for Turn, Face, Thread, Cone, Drill
      if (mode == MODE_CUT || mode == MODE_GRIND) {
        waitState = 3;
      }    
      if (mode == MODE_SHAPE) {
        if (opSubIndex == 5 || opSubIndex == 6) {
          opIndexAdvanceFlag = true;
        }
        return;
      }  
      if (opSubIndex == waitState) opIndexAdvanceFlag = true;
      return;
    }

    if (!isOn) {
      if (setupIndex < getLastSetupIndex()) {
        if (inNumpad) processNumpadResult(B_ON);

        if (optionConePreset) {
          bool isNextConeRatio = ((mode == MODE_CONE && !optionConeAuto && setupIndex == 0) ||
              (mode == MODE_CONE && optionConeAuto && setupIndex == 1) ||
              (mode == MODE_THREAD && optionThreadTaper && setupIndex == 2) ||
              (mode == MODE_GRIND && optionGrindTaper && setupIndex == 1) ||
              (mode == MODE_SHAPE && optionShapeTaper && setupIndex == 1));
          if (isNextConeRatio) { 
            coneSelectionIndex = getIndexForRatio(coneRatio);
            coneRatioPreview = coneRatio;
            // Synchronize with Cone Wizard
            coneWiz.ratioIndex = coneSelectionIndex;
            coneWiz.customRatio = coneRatio * prec.coneDivisor; 
          }  
        }
        setupIndex++; // Move to the next setup step
        lcdHashLine3 = LCD_HASH_INITIAL;
        return;
      } else if (mode == MODE_GCODE) { // Web Interface
        if (gcodeProgramIndex >= gcodeProgramCount) {
          beepshort(); 
          return; 
        } else {
          String name = getCurrentGcodeProgramName();
        // Ensure name has the correct extension for LittleFS
        if (!name.endsWith(".gcode") && !name.endsWith(".nc")) name += ".gcode";
        if (!name.startsWith("/")) name = "/" + name;

        if (activeGcodeFile) activeGcodeFile.close(); // Close any old file
        
        activeGcodeFile = LittleFS.open(name, "r");
        
        if (!activeGcodeFile) {
        
         beepshort();
          } else {
            isRunningFromFile = true;
            gcodeProgramCharIndex = 0;
            setIsOnFromTask(true);
            return;
          }
        }
      } else {
        setIsOnFromTask(true);
        return;
      }
    }
  }
}

void buttonOffRelease() {
  if (justExitedMenu) {
    justExitedMenu = false;
    return;
  }
  if (millis() - resetMillis > 3000) {
    reset();
    splashScreen = true;
  }
}

void buttonLeftStopPress(Axis* a) {
  setLeftStop(a, a->stdLeftStop == LONG_MAX ? a->pos : LONG_MAX);
}

void buttonRightStopPress(Axis* a) {
  setRightStop(a, a->stdRightStop == LONG_MIN ? a->pos : LONG_MIN);
}

void buttonDisplayPress() {
  if (!showAngle && !showTacho) {
    showAngle = true;
  } else if (showAngle) {
    showAngle = false;
    showTacho = true;
  } else {
    showTacho = false;
  }
}

void buttonMoveStepPress() {
  if (measure == MEASURE_METRIC) {
    if (moveStep == MOVE_STEP_1) moveStep = MOVE_STEP_2;
    else if (moveStep == MOVE_STEP_2) moveStep = MOVE_STEP_3;
    else moveStep = MOVE_STEP_1;
  } else {
    if (moveStep == MOVE_STEP_IMP_1) moveStep = MOVE_STEP_IMP_2;
    else if (moveStep == MOVE_STEP_IMP_2) moveStep = MOVE_STEP_IMP_3;
    else moveStep = MOVE_STEP_IMP_1;
  }
}

void buttonMeasurePress() {
  if (measure == MEASURE_METRIC) setMeasure(MEASURE_INCH);
  else if (measure == MEASURE_INCH) setMeasure(MEASURE_TPI);
  else setMeasure(MEASURE_METRIC);
}

void buttonReversePress() {
  setDupr(-dupr);
}

void cycleToNextMode() {
  if (mode == -1) { 
    setModeFromTask(MODE_NORMAL); 
    return; 
  }
  // Find where we are in the cycle
  int currentIndex = -1;
  for (int i = 0; i < modeCycleCount; i++) {
    if (modeCycleList[i] == mode) {
      currentIndex = i;
      break;
    }
  }
  if (currentIndex == -1) currentIndex = 0;
  // Look for the next valid mode
  for (int i = 1; i <= modeCycleCount; i++) {
    int nextIdx = (currentIndex + i) % modeCycleCount;
    int nextModeConst = modeCycleList[nextIdx];
    // Find metadata and check validity
    for (int j = 0; j < totalModeCount; j++) {
      if (allModes[j].mode_const == nextModeConst) {
        // Mode is valid ONLY if Hardware is Active AND User enabled it
        if (allModes[j].isActive() && modeEnabled[j]) {
          setModeFromTask(nextModeConst);
          return;
        }
        break; // Found the constant, move to next cycle item
      }
    }
  }
  // Failsafe: Return to Gearbox
  setModeFromTask(MODE_NORMAL);
}

// Apply changes requested by the keyboard thread.
void applySettings() {
  if (nextDuprFlag) {
    applyDupr();
    nextDuprFlag = false;
  }
  if (nextStartsFlag) {
    applyStarts();
    nextStartsFlag = false;
  }
  if (z.nextLeftStopFlag) {
    applyLeftStop(&z);
    z.nextLeftStopFlag = false;
  }
  if (z.nextRightStopFlag) {
    applyRightStop(&z);
    z.nextRightStopFlag = false;
  }
  if (x.nextLeftStopFlag) {
    applyLeftStop(&x);
    x.nextLeftStopFlag = false;
  }
  if (x.nextRightStopFlag) {
    applyRightStop(&x);
    x.nextRightStopFlag = false;
  }
  if (a1.nextLeftStopFlag) {
    applyLeftStop(&a1);
    a1.nextLeftStopFlag = false;
  }
  if (a1.nextRightStopFlag) {
    applyRightStop(&a1);
    a1.nextRightStopFlag = false;
  }
  if (nextConeRatioFlag) {
    applyConeRatio();
    nextConeRatioFlag = false;
  }
  if (nextIsOnFlag) {
    setIsOnFromLoop(nextIsOn);
    nextIsOnFlag = false;
  }
  if (nextModeFlag) {
    setModeFromLoop(nextMode);
    nextModeFlag = false;
  }
}

long normalizePitch(long pitch) {
  int scale = 1;
  // Drop the 3rd and 4th precision point if any.
  if (measure == MEASURE_METRIC) scale = 100;
  // Always drop the 4th precision point in inch representation if any.
  else if (measure == MEASURE_INCH) scale = 254;
  return round(pitch / scale) * scale;
}

//##### SIMULATE SPINDLE HANDLERS #####
void drawSimPrompt() {
  // Line 0: Header
  lcd.setCursor(0, 0);
  lcd.print("--- DIAGNOSTICS ---");
  // Line 1: Warning
  lcd.setCursor(0, 1);
  lcd.print("WARNING: SPINDLE ON");
  // Line 2: Empty spacer
  lcd.setCursor(0, 2);
  printLcdSpaces(0);
  // Line 3: The Toggle
  lcd.setCursor(0, 3);
  int charCount = 0;
  charCount += lcd.print("Simul Spindle? ");
  if (simulateSpindle) {
    charCount += lcd.print("<Yes>");
  } else {
    charCount += lcd.print("<No>");
  }
  printLcdSpaces(charCount); // Clear the rest of the line
}

void handleSimPromptKey(int event) {
  int keyCode = event;
  bitWrite(keyCode, 7, 0);
  bool isPress = bitRead(event, 7) == 1;

  if (!isPress) {
    if (keyCode == B_ON || keyCode == B_OFF) {
      currentState = UI_STATE_NORMAL; // Return to normal screen
      justExitedMenu = true;
    }
    return; // Ignore all other release events
  }

  switch (keyCode) {
    case B_LEFT:
    case B_RIGHT:
      // Toggle the boolean
      simulateSpindle = !simulateSpindle;
      lcdHashLine3 = LCD_HASH_INITIAL;
      beepshort();
      break;
  }
}

//##### MAIN SCREEN HANDLERS #####
void drawMainScreen() {
  int rpm = showTacho ? getApproxRpm() : 0;
  int charIndex = 0;

  // --- First, handle the passive summary screen timer ---
  if (summaryScreenEndTime != 0) {
    if (millis() > summaryScreenEndTime) {
      summaryScreenEndTime = 0; // Timer expired
      lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL;
    } else {
      return; // Keep the static summary screen visible
    }
  }

  if (splashScreen) {
    splashScreen = false;
    lcd.clear();
    lcd.setCursor(3, 0);
    if (driverAlarm) {
    lcd.setCursor(0, 3);
    lcd.print("AVARIYA DRAIVERA!!! ");  // 20 символов с пробелами
    printLcdSpaces(15);                  // очистить остаток
    return;                              // не рисуем остальное на этой строке
}
    lcd.print("BELING & LUBKE.");
    lcd.setCursor(6, 1);
    lcd.print("NanoEls");
    lcd.setCursor(4, 2);
    lcd.print("H" + String(HARDWARE_VERSION) + " V" + String(SOFTWARE_VERSION) + " Web");
    lcd.setCursor(4, 3);
    lcd.print(RELEASE_VERSION);
    lcdHashLine0 = LCD_HASH_INITIAL;
    lcdHashLine1 = LCD_HASH_INITIAL;
    lcdHashLine2 = LCD_HASH_INITIAL;
    lcdHashLine3 = LCD_HASH_INITIAL;
    delay(2000);
  }

  if (lcdHashLine0 == LCD_HASH_INITIAL) {
    // First run after reset.
    lcd.clear();
    lcdHashLine1 = LCD_HASH_INITIAL;
    lcdHashLine2 = LCD_HASH_INITIAL;
    lcdHashLine3 = LCD_HASH_INITIAL;
  }

  long newHashLine0 = isOn + (z.leftStop - z.rightStop) + (x.leftStop - x.rightStop) + 
    spindlePosSync + moveStep + mode + measure + setupIndex * 10;
  if (lcdHashLine0 != newHashLine0) {
    // Prepare Slot 7 for PassMode and setupIndex > 0
    if (optionStepIcon && setupIndex > 0 && isPassMode()) {
      loadDynamicIcon(SLOT_DYN_MAIN, customCharLimLeftRight);
    }
    lcdHashLine0 = newHashLine0;
    charIndex = 0;
    lcd.setCursor(0, 0);
    if (setupIndex == 0 || !isPassMode()) {
      if (mode == MODE_BOLT_WIZ) charIndex += lcd.print("BOLT");
      else if (mode == MODE_SHAFT_WIZ) charIndex += lcd.print("VAL");
      else if (mode == MODE_CONE_WIZ) charIndex += lcd.print("CONUS");
      else if (mode == MODE_BALL_WIZ) charIndex += lcd.print("SHAR");
      else charIndex += printMode();
      charIndex += lcd.print(" ");
      charIndex += lcd.print(isOn ? "ON " : "off ");
      // =========================================================================
      // НАШ ОБНОВЛЕННЫЙ БЛОК: КОМАНДНАЯ ПОДСВЕТКА И ВЫВОД ЗНАЧКОВ ЛИМИТОВ (ON/OFF)
      // =========================================================================
      int beforeStops = charIndex;
      uint8_t ledMask = 0x00; // Свежая маска подсветки для текущего кадра экрана

      if (z.leftStop != LONG_MAX) {
        charIndex += lcd.write(customCharLimLeftCode);
        ledMask |= (1 << 4); // P4 - Физическая команда зажечь Левый лимит
      }
      
      if (x.leftStop != LONG_MAX && x.rightStop != LONG_MIN) {
        charIndex += lcd.write(customCharLimUpDownCode);
        ledMask |= (1 << 5); // P5 - Команда Нижнего лимита
        ledMask |= (1 << 7); // P7 - Команда Верхнего лимита
      } else if (x.leftStop != LONG_MAX) {
        charIndex += lcd.write(customCharLimUpCode);
        ledMask |= (1 << 7); // P7 - Команда Верхнего лимита
      } else if (x.rightStop != LONG_MIN) {
        charIndex += lcd.write(customCharLimDownCode);
        ledMask |= (1 << 5); // P5 - Команда Нижнего лимита
      }
      
      if (z.rightStop != LONG_MIN) {
        charIndex += lcd.write(customCharLimRightCode);
        ledMask |= (1 << 6); // P6 - Команда Правого лимита
      }

      // Жесткое правило одного чипа PCF8574: склеиваем подсветку и удерживаем входы тумблеров P0-P3 в HIGH
      uint8_t txByte = ledMask | 0x0F;

      // Отправляем байт в чип по шине дисплея только при реальном изменении состояния команд
      static uint8_t lastTxByte = 0xFF;
      if (txByte != lastTxByte) {
        lastTxByte = txByte;
        
        extern TwoWire I2C_disp;
        I2C_disp.beginTransmission((uint8_t)0x20);
        I2C_disp.write(txByte);
        I2C_disp.endTransmission();
      }
      // ===========================================================
      if (beforeStops != charIndex) {
        charIndex += lcd.print(" ");
      }
      if (spindlePosSync && !isPassMode()) {
        charIndex += lcd.print("SYN ");
      }
      if (!optionStepIcon) {
        charIndex += printDeciMicrons(moveStep, prec.axis);
      }
      if (optionStepIcon) {
        if (moveStep == MOVE_STEP_1 || moveStep == MOVE_STEP_IMP_1) loadDynamicIcon(SLOT_DYN_AUX, customCharStep100);
        if (moveStep == MOVE_STEP_2 || moveStep == MOVE_STEP_IMP_2) loadDynamicIcon(SLOT_DYN_AUX, customCharStep010);
        if (moveStep == MOVE_STEP_3 || moveStep == MOVE_STEP_IMP_3) loadDynamicIcon(SLOT_DYN_AUX, customCharStep001);
        while (charIndex < 19) charIndex += lcd.print(" ");
        lcd.setCursor(19, 0); 
        charIndex += lcd.write(SLOT_DYN_AUX);
      }
    } else {
      if (needZStops()) {
        if (optionStepIcon) { 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        } else {
          charIndex += lcd.write(customCharLimLeftRightCode);
        }
        charIndex += printAxisStopDiff(&z, true);
        while (charIndex < 10) charIndex += lcd.print(" ");
      }
      if (mode != MODE_DRILL) {
        charIndex += lcd.write(customCharLimUpDownCode);
        charIndex += printAxisStopDiff(&x, false);
      }
    }
    printLcdSpaces(charIndex);
    // Reset Slot 7 for DynamicIcons
    currentSlotBitmaps[SLOT_DYN_MAIN] = NULL;
  }

  long newHashLine1 = dupr + starts + mode + measure + setupIndex;

  if (lcdHashLine1 != newHashLine1) {
    lcdHashLine1 = newHashLine1;
    charIndex = 0;
    lcd.setCursor(0, 1);

    if (mode == MODE_NORMAL || mode == MODE_THREAD || 
       (mode == MODE_BOLT_WIZ && boltWiz.phase == 3)) {
      charIndex += lcd.print("SHAG ");
    } else {
      charIndex += lcd.print("Podacha ");
    }
    charIndex += printDupr(dupr);
    if (starts != 1) {
      charIndex += lcd.print(" x");
      charIndex += lcd.print(starts);
    }
    // Prepare for WiFi and AutoCut Indicator
    while (charIndex < 18) charIndex += lcd.print(" ");
    charIndex++; 
    if (optionWifiEnable && WiFi.status() == WL_CONNECTED) lcd.write(0xB7);
    else lcd.print(" ");
    charIndex++;
    lcd.print(optionAutoCut ? "A" : " ");        

    printLcdSpaces(charIndex);
  }

  long zDisplayVal = getAxisPosDu(&z);
  long xDisplayVal = getAxisPosDu(&x);
  long a1DisplayVal = getAxisPosDu(&a1);
  // =========================================================================
  // ИСПРАВЛЕНИЕ АВТОРСКОГО ХЭША: РАЗДЕЛЯЕМ ОСИ, ЧТОБЫ ЭКРАН НЕ ТОРМОЗИЛ
  // Умножение на 13 и 17 гарантирует, что координаты больше не будут взаимоуничтожаться
  // =========================================================================
  long newHashLine2 = (zDisplayVal * 13) + (xDisplayVal * 17) + a1DisplayVal + 
       measure + z.disabled + x.disabled + mode;
  // =========================================================================

  if (dro_inc_mode) newHashLine2 += (dro_inc_mode ? 100 : 0);
  if (dro_dia_mode) newHashLine2 += (dro_dia_mode ? 100 : 0);

  if (lcdHashLine2 != newHashLine2) {
    lcdHashLine2 = newHashLine2;
    charIndex = 0;
    lcd.setCursor(0, 2);
    charIndex += printAxisPosWithName(&z, true);
    if (dro_inc_mode) charIndex += lcd.print("I");
    while (charIndex < 10) charIndex += lcd.print(" ");
    charIndex += printAxisPosWithName(&x, true);
    if (dro_dia_mode) charIndex += lcd.print("D"); 
    printLcdSpaces(charIndex);
  }

  long gcodeCommandHash = 0;
  for (int i = 0; i < gcodeCommand.length(); i++) {
    gcodeCommandHash += gcodeCommand.charAt(i);
  }

  bool spindleStopped = micros() > spindleEncTime + 100000;
  long numpadVal = inNumpad ? getNumpadResult() : -1;
  long numpadResult =  getNumpadResult();

  long newHashLine3 = measure + dupr + turnPasses + opIndex + (setupIndex * 10)+ (ellipseShape * 100) + (ellipseCut * 1000) +
    (isOn ? 139 : -117) + (inNumpad ? 10 : 0) + (auxForward ? 17 : -31) + numpadVal + mode * 5 + 
    (showAngle ? spindlePos : -1) + (showTacho ? rpm : -2) + spindleStopped * 3 + 
    (mode == MODE_CONE ? round(coneRatio * prec.coneDivisor) : 0) +  
    z.pos + z.originPos + (z.leftStop == LONG_MAX ? 123 : z.leftStop) + (z.rightStop == LONG_MIN ? 1234 : z.rightStop) +
    x.pos + x.originPos + (x.leftStop == LONG_MAX ? 1235 : x.leftStop) + (x.rightStop == LONG_MIN ? 123456 : x.rightStop) +
    (mode == MODE_A1 ? a1.pos + a1.originPos + (a1.leftStop == LONG_MAX ? 123 : a1.leftStop) + 
    (a1.rightStop == LONG_MIN ? 1234 : a1.rightStop) + a1.disabled : 0) + joyFastMoveActive +
    gcodeProgramIndex + gcodeProgramCount + gcodeCommandHash;
  
  //$$$ ConePreset
  bool showConePreset = optionConePreset && 
    ((mode == MODE_CONE && !optionConeAuto && setupIndex == 1) ||
    (mode == MODE_CONE && optionConeAuto && setupIndex == 2) ||
    (mode == MODE_GRIND && optionGrindTaper && setupIndex == 2) ||
    (mode == MODE_SHAPE && optionShapeTaper && setupIndex == 2) ||           
    (mode == MODE_THREAD && optionThreadTaper && setupIndex == 3));
  if (showConePreset) newHashLine3 += coneSelectionIndex * 101; 

  if (lcdHashLine3 != newHashLine3) {
    lcdHashLine3 = newHashLine3;
    charIndex = 0;
    lcd.setCursor(0, 3);

    // Display Homing Status
    if (currentHomingState != HOME_IDLE) {
      charIndex += lcd.print(homingMsg);
    } 

    if (mode == MODE_A1 && !inNumpad) {
      if (a1.leftStop != LONG_MAX && a1.rightStop != LONG_MIN) {
        charIndex += lcd.write(customCharLimUpDownCode);
        charIndex += lcd.print(" ");
      } else if (a1.leftStop != LONG_MAX) {
        charIndex += lcd.write(customCharLimDownCode);
        charIndex += lcd.print(" ");
      } else if (a1.rightStop != LONG_MIN) {
        charIndex += lcd.write(customCharLimUpCode);
        charIndex += lcd.print(" ");
      }
      charIndex += printAxisPosWithName(&a1, false);
    } else if (mode == MODE_GCODE) {
      if (setupIndex == 1 && gcodeProgramCount == 0) { 
        charIndex += lcd.print("Net sohran program"); 
      } else if (setupIndex == 1) {
        if (gcodeProgramIndex >= gcodeProgramCount) { 
          charIndex += lcd.print("Program udalena"); 
        } else { 
          charIndex += lcd.print(getCurrentGcodeProgramName()); 
        }
      } else if (setupIndex == 2) {
        if (spindleStopped) charIndex += lcd.print("Vklyuchite shpindel'!");
        else charIndex += lcd.print("Shpindle on. Go?");
      } else if (isOn) {
        charIndex += lcd.print(gcodeCommand.substring(0, 20));
        //charIndex += lcd.print(getCurrentGcodeProgramName().substring(0, 20));
      }
    } else if (isPassMode()) {
      bool missingZStops = needZStops() && (z.leftStop == LONG_MAX || z.rightStop == LONG_MIN);
      bool missingXStops = x.active && (x.leftStop == LONG_MAX || x.rightStop == LONG_MIN);
      bool missingStops = (missingZStops || missingXStops); 
      
      if (!inNumpad && missingStops) {
        charIndex += lcd.print(needZStops() ? "Ustanov vseh limitov" : "Ustanov X limitov");
      } else if (!isOn) {
        if (mode == MODE_THREAD) {
          if (setupIndex == 1) {
            if (inNumpad) { 
              long passes = min(PASSES_MAX, numpadResult);
              charIndex += lcd.print(passes);
              charIndex += lcd.print(passes == 1 ? " prohod?" : " prahodov?");
            } else if (!isOn) {
              charIndex += lcd.print(turnPasses);
              charIndex += lcd.print(turnPasses == 1 ? " prohod?" : " prahodov?");
            }
          } else if (setupIndex == 2) { 
            charIndex += lcd.print(auxForward ? "NARUJNA?" : "Vnutren?"); 
          } else if (setupIndex == 3) { // Tapered Thread Ratio
            if (optionThreadTaper) {
              if (optionConePreset) { //$$$ ConePreset 
                if (inNumpad) { 
                  charIndex += lcd.print("Sootnosh ");
                  charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
                  charIndex += lcd.print(" Polz?");
                // If not in numpad, show the current selection (CUST or preset)        
                } else if (coneSelectionIndex == 0) { // CUST selected 
                  charIndex += lcd.print("Sootnosh "); 
                  charIndex += printNoTrailing0(coneRatioPreview); 
                  charIndex += lcd.print(" Polz?"); 
                } else { // Preset selected 
                  charIndex += lcd.print("Sootnosh "); 
                  charIndex += printNoTrailing0(coneRatioPreview); 
                  charIndex += lcd.print(" ");
                  charIndex += lcd.print(coneOptions[coneSelectionIndex].label);
                  charIndex += lcd.print("?");
                }
              } else { // NO ConePreset
                if (inNumpad) { 
                  charIndex += lcd.print("Sootnosh ");
                  charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
                  charIndex += lcd.print("?"); 
                } else { 
                  charIndex += lcd.print("Sootnosh "); 
                  charIndex += printNoTrailing0(coneRatio); 
                  charIndex += lcd.print("?"); 
                }
              }
            } else if (optionThreadMulti) { // Multi-Start
              if (inNumpad) { 
                long s = getNumpadResult(); 
                charIndex += lcd.print(String(s) + (s == 1 ? " start?" : " starts?")); 
              } else { 
                charIndex += lcd.print(String(starts) + (starts == 1 ? " start?" : " starts?")); 
              }
            }
          } else if (optionThreadMulti && setupIndex == 4) { // Multi-Start
            if (inNumpad) { 
              long s = getNumpadResult(); 
              charIndex += lcd.print(String(s) + (s == 1 ? " start?" : " starts?")); 
            } else { 
              charIndex += lcd.print(String(starts) + (starts == 1 ? " start?" : " starts?")); 
            }
          }
        } else if ((mode == MODE_CONE && optionConeAuto) || 
                   (mode == MODE_GRIND && optionGrindTaper) ||
                   (mode == MODE_SHAPE && optionShapeTaper)) {
          if (setupIndex == 1) {
            if (inNumpad) { 
              long passes = min(PASSES_MAX, numpadResult);
              charIndex += lcd.print(passes);
              charIndex += lcd.print(passes == 1 ? " prohod?" : " prohodov?");
            } else if (!isOn) {
              charIndex += lcd.print(turnPasses);
              charIndex += lcd.print(turnPasses == 1 ? " prohod?" : " prohodov?");
            }
          } else if (setupIndex == 2) { // Ratio prompt for AutoCone
            if (optionConePreset) { //$$$ ConePreset
              if (inNumpad) { 
                charIndex += lcd.print("Sootnosh ");
                charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
                charIndex += lcd.print(" Polz?");
              // If not in numpad, show the current selection (CUST or preset).
              } else if (coneSelectionIndex == 0) { // CUST selected 
                charIndex += lcd.print("Sootnosh "); 
                charIndex += printNoTrailing0(coneRatioPreview); 
                charIndex += lcd.print(" PolzT?"); 
              } else { // Preset selected 
                charIndex += lcd.print("Sootnosh "); 
                charIndex += printNoTrailing0(coneRatioPreview); 
                charIndex += lcd.print(" ");
                charIndex += lcd.print(coneOptions[coneSelectionIndex].label);
                charIndex += lcd.print("?");
              }
            } else { // NO ConePreset
              if (inNumpad) { 
                charIndex += lcd.print("Sootnosh ");
                charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
                charIndex += lcd.print("?"); 
              } else { 
                charIndex += lcd.print("Sootnosh "); 
                charIndex += printNoTrailing0(coneRatio); 
                charIndex += lcd.print("?"); 
              }
            }
          } else if (setupIndex == 3) { 
            charIndex += lcd.print(auxForward ? "Narujna?" : "Vnutrenya?"); 
          }
        } else if (mode == MODE_ELLIPSE) {
          if (setupIndex == 1) {
            if (inNumpad) { 
              long passes = min(PASSES_MAX, numpadResult);
              charIndex += lcd.print(passes);
              charIndex += lcd.print(passes == 1 ? " prohod?" : " prohodov?");
            } else if (!isOn) {
              charIndex += lcd.print(turnPasses);
              charIndex += lcd.print(turnPasses == 1 ? " prohod?" : " prohodov?");
            }
          } else if (setupIndex == 2) { 
            charIndex += lcd.print(auxForward ? "Narujna?" : "Vnutrenya?");
          } else if (setupIndex == 3) {
            charIndex += lcd.print("Forma: ");
            if (ellipseShape == 0) charIndex += lcd.print("<Sfera>");
            else if (ellipseShape == 1) charIndex += lcd.print("<Radius>");
          } else if (setupIndex == 4) {
            charIndex += lcd.print("Stil: ");
            if (ellipseCut == 0) charIndex += lcd.print("<lukovi>");
            else if (ellipseCut == 1) charIndex += lcd.print("<Polni>");
          }
        } else { // Generic, simple menu for all Modes
          if (setupIndex == 1) {
            if (inNumpad) { 
              long passes = min(PASSES_MAX, numpadResult);
              charIndex += lcd.print(passes);
              charIndex += lcd.print(passes == 1 ? " prohod?" : " prohodov?");
            } else { 
              charIndex += lcd.print(turnPasses);
              charIndex += lcd.print(turnPasses == 1 ? " prohod?" : " prohodov?");
            }
          } else if (setupIndex == 2 && mode != MODE_DRILL) {
            if (mode == MODE_FACE) { 
              charIndex += lcd.print(auxForward ? "Pravi to levi?" : "Levi to pravi?"); 
            } else if (mode == MODE_CUT) { 
              charIndex += lcd.print(dupr >= 0 ? "Podacha > 0, narujn" : "Podacha < 0, vnutren"); 
            } else {
              charIndex += lcd.print(auxForward ? "Narujna?" : "Vnutreny?"); 
            }
          }
        }
        // UNIVERSAL "Go?" prompt for ALL pass modes at their final setup step.
        if (charIndex == 0 && setupIndex == getLastSetupIndex()) {
          long zOffset = getPassModeZStart() - z.pos; 
          long xOffset = getPassModeXStart() - x.pos;
          charIndex += lcd.print("Go");
          if (zOffset != 0) { 
            charIndex += lcd.print(" "); 
            charIndex += lcd.print(z.name); 
            charIndex += printDeciMicrons(stepsToDu(&z, zOffset), 2); 
          }
          if (xOffset != 0) { 
            charIndex += lcd.print(" "); 
            charIndex += lcd.print(x.name); 
            charIndex += printDeciMicrons(stepsToDu(&x, xOffset), 2); 
          }
          charIndex += lcd.print("?");
        }
      } else if (isOn) {
        if (numpadResult == 0) {
          if (mode == MODE_DRILL) {
            if (opSubIndex == 5 && opIndex == 1) { 
              charIndex += lcd.print("X0 K CENTRU!!!");
            } else { // For subsequent passes, just show progress
              charIndex += lcd.print("Prohod ");
              charIndex += lcd.print(opIndex);
              charIndex += lcd.print(" of ");
              charIndex += lcd.print(turnPasses);
            }       
          } else if (mode == MODE_SHAPE) {
            if (opSubIndex == 6) {
              charIndex += lcd.print("SPDL OFF&LOCKED!!!");
            } else if (opSubIndex == 5) {
              if (opIndex == 1) {
                charIndex += lcd.print("Gotovy nachat? <ON>");
              }
            } else { // Running
              charIndex += lcd.print("Prohod ");
              charIndex += lcd.print(opIndex);
              charIndex += lcd.print(" of ");
              charIndex += lcd.print(turnPasses);
            }
          } else { // Original logic for all other modes
            charIndex += lcd.print("Prohod ");
            charIndex += lcd.print(opIndex);
            charIndex += lcd.print(" of ");
            charIndex += lcd.print(max(opIndex, long(turnPasses * starts)));
          }
          if (optionDynamicIcons) {
            if (mode == MODE_ELLIPSE) {
              const char* shapeText = ""; 
              // Use the 3-state variable to decide Icon and Text
              // This works for BOTH External and Internal modes automatically
              if (auxForward) {
                if (ellipseShape == 0) { // SPHERE
                  loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharSphereExtLeft : customCharSphereExtRight);
                  shapeText = "Sph ";
                } else if (ellipseShape == 1) { // RADIUS
                  loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharRadiusExtLeft : customCharRadiusExtRight);
                  shapeText = "Rad ";
                }
              } else { // FILLET (Shape 2)
                if (ellipseShape == 0) { // SPHERE
                  loadDynamicIcon(SLOT_DYN_MAIN, customCharSphereInt);
                  shapeText = "Sph ";
                } else if (ellipseShape == 1) { // RADIUS
                  loadDynamicIcon(SLOT_DYN_MAIN, customCharRadiusInt);
                  shapeText = "Rad ";
                }
                // Handles External Fillets AND Internal Fillets
                //loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharConcaveRight : customCharConcaveLeft);
                //shapeText = "Fil ";
              }
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(15, 3); 
              charIndex += lcd.print(shapeText);
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
            bool showTaperIcon = false;
            if (coneRatio != 0) {
              if (mode == MODE_CONE) showTaperIcon = true;
              else if  (mode == MODE_THREAD && optionThreadTaper) showTaperIcon = true;
              else if (mode == MODE_GRIND && optionGrindTaper) showTaperIcon = true;
              else if (mode == MODE_SHAPE && optionShapeTaper) showTaperIcon = true;
            }
            if (optionConePreset && showTaperIcon) { //$$$ ConePreset
              bool showingWarning = ((mode == MODE_SHAPE && opSubIndex == 6) || 
                (mode == MODE_DRILL && opSubIndex == 5 && opIndex == 1));

              if (!showingWarning) {
                charIndex += lcd.print(" ");
                charIndex += lcd.print(coneOptions[coneSelectionIndex].label);
              }
            } else {
              //charIndex += lcd.print(" cone ");
              //charIndex += lcd.print(" R ");
              //charIndex += printNoTrailing0(coneRatio);
            }
            if (mode == MODE_TURN) { 
              if (auxForward) {
                loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharTurnExtRight : customCharTurnExtLeft);
              } else {
                loadDynamicIcon(SLOT_DYN_MAIN, customCharTurnInt);
              }
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }      
            if (mode == MODE_THREAD) { 
              loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharThreadExt : customCharThreadInt);
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(17, 3); 
              charIndex += lcd.print(dupr > 0 ? "RH" : "LH");
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
            if (mode == MODE_FACE) { 
              loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharFaceRight : customCharFaceLeft);
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
            if (mode == MODE_CUT) { 
              loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharCutExt : customCharCutInt);
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
            if (mode == MODE_DRILL) { 
              loadDynamicIcon(SLOT_DYN_MAIN, customCharDrill);
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
            if (mode == MODE_GRIND || mode == MODE_SHAPE) { 
              if (auxForward) {
                loadDynamicIcon(SLOT_DYN_MAIN, customCharTurnExtRight);
              } else {
                loadDynamicIcon(SLOT_DYN_MAIN, customCharTurnInt);
              }
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }       
            if (showTaperIcon) { // --- DYNAMIC ICONS ---
              if (mode == MODE_CONE) {  
                if (auxForward) {
                  loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharConeExtRight : customCharConeExtLeft);
                } else {
                  loadDynamicIcon(SLOT_DYN_MAIN, dupr > 0 ? customCharConeIntRight : customCharConeIntRight);
                }
              } else {
                loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharConeExtRight : customCharConeIntRight);
              }
              while (charIndex < 19) charIndex += lcd.print(" ");
              lcd.setCursor(19, 3); 
              charIndex += lcd.write(SLOT_DYN_MAIN);
            }
          }
        }
      } // End of isPassMode()
    } else if (mode == MODE_CONE && !optionConeAuto) {
      if (setupIndex == 1) { // Ratio prompt
        if (optionConePreset) { //ConePreset
          if (inNumpad) { 
            charIndex += lcd.print("Sootnsh ");
            charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
            charIndex += lcd.print(" Polz?");
          // If not in numpad, show the current selection (CUST or preset).        
          } else if (coneSelectionIndex == 0) { 
            charIndex += lcd.print("Sootnsh "); 
            charIndex += printNoTrailing0(coneRatioPreview); 
            charIndex += lcd.print(" Polz?"); 
          } else { 
            charIndex += lcd.print("Sootnsh "); 
            charIndex += printNoTrailing0(coneRatioPreview); 
            charIndex += lcd.print(" ");
            charIndex += lcd.print(coneOptions[coneSelectionIndex].label);
            charIndex += lcd.print("?");
          }
        } else { // NO ConePreset
          if (inNumpad) { 
            charIndex += lcd.print("Sootnsh ");
            charIndex += lcd.print(numpadToConeRatio(), prec.coneRatio);
            charIndex += lcd.print("?");
          } else { 
            charIndex += lcd.print("Sootnsh "); 
            charIndex += printNoTrailing0(coneRatio); 
            charIndex += lcd.print("?"); 
          }
        }
      } else if (setupIndex == 2) { 
        charIndex += lcd.print(auxForward ? "Narujna?" : "Vnutreny?"); 
      } else if (!isOn && setupIndex == 3) {
        charIndex += lcd.print("Go?");
      } else if (isOn && numpadResult == 0) {
        charIndex += lcd.print("Sootnsh ");
        charIndex += printNoTrailing0(coneRatio);
        if (optionConePreset) { //$$$ ConePreset
          charIndex += lcd.print(" ");
          charIndex += lcd.print(coneOptions[coneSelectionIndex].label);
        }
        if (optionDynamicIcons) { // --- DYNAMIC ICONS ---
          if (auxForward) {
            loadDynamicIcon(SLOT_DYN_MAIN, customCharConeExtRight);
          } else {
            loadDynamicIcon(SLOT_DYN_MAIN, customCharConeIntRight);
          }
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }       
      }
    } else if (mode == MODE_BOLT_WIZ && optionWizards) {
      if (boltWiz.phase == 0) {
        charIndex += lcd.print("Gotovi? <ON>");
      } else if (boltWiz.phase == 1) {
        charIndex += lcd.print("Povorot ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharTurnExtRight : customCharTurnInt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (boltWiz.phase == 2) {
        // This is the important instruction
        charIndex += lcd.print("Chg Tool/Zero/<ON>");
      } else if (boltWiz.phase == 3) {
        charIndex += lcd.print("Nitok ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharThreadExt : customCharThreadInt);
          while (charIndex < 17) charIndex += lcd.print(" ");
          lcd.setCursor(17, 3); 
          charIndex += lcd.print(dupr > 0 ? "RH" : "LH");
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (boltWiz.phase == 4) {
        charIndex += lcd.print(shaftWiz.isInternal ? "Nut " : "Bolt ");
        charIndex += lcd.print("Polnyy!");
      }
    } else if (mode == MODE_SHAFT_WIZ && optionWizards) {
      if (shaftWiz.phase == 0) {
        charIndex += lcd.print("Gotovi1? <ON>");
      } else if (shaftWiz.phase == 1) {
        charIndex += lcd.print("Povorot ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharTurnExtRight : customCharTurnInt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (shaftWiz.phase == 2) {
        // This is the important instruction
        charIndex += lcd.print("Gotovi2? <ON>");
      } else if (shaftWiz.phase == 3) {
        charIndex += lcd.print("Povorot ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharShaftExt : customCharBoreInt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (shaftWiz.phase == 4) {
        charIndex += lcd.print(shaftWiz.isInternal ? "Bore " : "Shaft ");
        charIndex += lcd.print("Polnyy!");
      }
    } else if (mode == MODE_CONE_WIZ && optionWizards) {
      if (coneWiz.phase == 0) {
        charIndex += lcd.print("Gotovi? <ON>");
      } else if (coneWiz.phase == 1) {
        charIndex += lcd.print("Povorot ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharTurnExtRight : customCharTurnInt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (coneWiz.phase == 2) {
        charIndex += lcd.print("Rez Konusa? <ON>");
      } else if (coneWiz.phase == 3) {
        charIndex += lcd.print("Konus ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharConeExtRight : customCharConeIntRight);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (coneWiz.phase == 4) {
        charIndex += lcd.print("Konus gotov!");
      }
    } else if (mode == MODE_BALL_WIZ && optionWizards) {
      if (ballWiz.phase == 0) {
        charIndex += lcd.print("Gotovi? <ON>");
      } else if (ballWiz.phase == 1) {
        charIndex += lcd.print("Povorot ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, auxForward ? customCharTurnExtRight : customCharTurnInt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (ballWiz.phase == 2) {
        charIndex += lcd.print("Pravi shar? <ON>");
      } else if (ballWiz.phase == 3) {
        charIndex += lcd.print("Pravi Shar ");
        charIndex += lcd.print(opIndex); 
        charIndex += lcd.print(" of "); 
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, customCharSphereExtRight);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (ballWiz.phase == 4) {
        charIndex += lcd.print("Sheika? <ON>");
      } else if (ballWiz.phase == 5) { 
        charIndex += lcd.print("Obr ");
        charIndex += lcd.print(opIndex);
        charIndex += lcd.print(" of ");
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, customCharCutExt);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }       
      } else if (ballWiz.phase == 6) {
        charIndex += lcd.print("Levi shar? <ON>");
      } else if (ballWiz.phase == 7) {
        charIndex += lcd.print("Levi Shar ");
        charIndex += lcd.print(opIndex); 
        charIndex += lcd.print(" of "); 
        charIndex += lcd.print(turnPasses);
        if (optionDynamicIcons) {
          loadDynamicIcon(SLOT_DYN_MAIN, customCharSphereExtLeft);
          while (charIndex < 19) charIndex += lcd.print(" ");
          lcd.setCursor(19, 3); 
          charIndex += lcd.write(SLOT_DYN_MAIN);
        }
      } else if (ballWiz.phase == 8) {
        charIndex += lcd.print("Shar Sdelan!");
      }
    }

    if (inNumpad  && charIndex == 0) { // Also show for 0 input to allow setting limits to 0.
      charIndex += lcd.print("Use ");
      charIndex += printDupr(numpadToDeciMicrons(), prec.dupr);
      charIndex += lcd.print("?");
    }

    //$$$ Messages 
    if (optionMessages) {
      if (!isOn && charIndex == 0 && setupIndex == 0 &&
        !showAngle && !showTacho && !a1.active) {
        long dupr = 1000; // 0.1 mm in DeciMicron
        long depthDu = getThreadDepthDu();
        if (mode == MODE_THREAD) { 
          charIndex += lcd.print("Glub Rez: ");
          charIndex += printDeciMicrons(depthDu, 0);
        } else if (mode == MODE_CUT || mode == MODE_FACE || 
                  mode == MODE_TURN || mode == MODE_CONE || 
                  mode == MODE_ELLIPSE || mode == MODE_DRILL || 
                  mode == MODE_GRIND || mode == MODE_SHAPE) {
          charIndex += lcd.print("Rcmd Podach <");
          charIndex += printDupr(dupr); // 0.1 mm
        }
      }
    }

    if (charIndex > 0) {
      // No space for shared RPM/angle text.
    } else if (showAngle) {
      charIndex += lcd.print("Ugol ");
      charIndex += lcd.print(spindleModulo(spindlePos) * 360 / SPINDLE_STEPS_FLOAT, 2);
      charIndex += lcd.print(char(223));
      while (charIndex < 19) charIndex += lcd.print(" ");
    } else if (showTacho) {
      charIndex += lcd.print("Tacho ");
      charIndex += lcd.print(rpm);
      charIndex += lcd.print("rpm");
      while (charIndex < 19) charIndex += lcd.print(" ");
    }

    // Joystick Fast Move
    if (joystickActive && joyFastMoveActive && !isOn) { 
      while (charIndex < 16) charIndex += lcd.print(" ");
      lcd.setCursor(16, 3); 
      charIndex += lcd.print("USKR");
    }

    // Wifi Status
    if (charIndex == 0 && 
       (millis() - wifiStatusMillis < 5000 || 
        !x.active || x.disabled)) {
      charIndex += lcd.print(String(wifiStatus));
    }
    printLcdSpaces(charIndex);
  }
}

void handleMainScreenKey(int event) {
  int keyCode = event;
  bitWrite(keyCode, 7, 0);
  bool isPress = bitRead(event, 7) == 1;
  keypadTimeUs = micros();
  // === ПРИНУДИТЕЛЬНО ОСТАНАВЛИВАЕМ ТАЙМЕРЫ ПРИ ОТПУСКАНИИ КНОПОК ===
if (!isPress) {
    if (keyCode == B_PLUS)  plusButtonTicker.detach();
    if (keyCode == B_MINUS) minusButtonTicker.detach();
}

  // ========================================================
  // ФИЛЬТР КОРОТКОГО КЛИКА ДЛЯ ВСЕХ КНОПОК ПУЛЬТА (0.2 - 1.0 сек)
  // ========================================================
  static unsigned long keyStartTime = 0;
  static int activeKey = -1;

  if (isPress) {
    if (keyCode != activeKey) {
      keyStartTime = millis(); // Запомнили время, когда кнопку физически зажали
      activeKey = keyCode;
    }
  } 
  else if (!isPress && keyCode == activeKey) {
    unsigned long duration = millis() - keyStartTime;
    activeKey = -1; // Сбросили активную кнопку

    // Фильтр дребезга: если клик был быстрее 0.2 сек (200 мс) — полностью его игнорируем
    if (duration < 50) {
      return; 
    }

    // Фильтр ложного короткого клика: если кнопку удерживали дольше 1 секунды (1000 мс), 
    // но при этом не додержали до длинного режима (меньше 2 сек) — 
    // мы стираем это событие, чтобы станок случайно не переключил режим!
    if (duration > 500 && duration < 1000) {
      return; 
    }
  } 

  // --- Numpad Handler ---
  if (handleDigitEntry(keyCode, isPress)) return;
  
  if (inNumpad) {
    // These keys accept the typed number and apply it
    if (keyCode == B_ON || keyCode == B_STEP || 
        keyCode == B_Z || keyCode == B_B ||
        keyCode == B_X ||  keyCode == B_A ||
        keyCode == B_LEFT || keyCode == B_RIGHT || 
        keyCode == B_UP || keyCode == B_DOWN ||
        keyCode == B_STOPL || keyCode == B_STOPR || 
        keyCode == B_STOPU || keyCode == B_STOPD ||
        keyCode == B_MODE_GEARS || keyCode == B_MODE_TURN ||
        keyCode == B_MODE_FACE || keyCode == B_MODE_CONE) 
    {
      if (isPress) {
        processNumpadResult(keyCode); // Apply the value
        inNumpad = false;
        resetNumpad();
        return; // Event handled
      }
    }
  }

 // ========================================================
// ОБРАБОТКА КНОПКИ ON (как OFF, но с перезагрузкой)
// ========================================================
if (keyCode == B_ON) {
    if (inNumpad) {
        // Если активен ввод чисел – ON подтверждает ввод
        if (isPress) {
            processNumpadResult(B_ON);
            inNumpad = false;
            resetNumpad();
        }
    } else {
        // Обычное поведение ON
        if (isPress) {
            buttonOnPressed = true;
            buttonOnPressTime = millis();
            // Включение станка (короткое нажатие)
            buttonOnOffPress(true);
        } else {
            // Отпускание кнопки
            buttonOnPressed = false;
            // Если удержание больше 5 секунд – перезагрузка
            if (millis() - buttonOnPressTime > 5000) {
                
                delay(100);
                ESP.restart();
            }
        }
    }
    return; // Чтобы не обрабатывать дальше
}
// ========================================================

  if (keyCode == B_OFF) {
    if (inNumpad) {
      // If typing, OFF just cancels the number, doesn't stop machine/reset
      if (isPress) {
        inNumpad = false;
        resetNumpad();
        resetMillis = millis();
      }
    } else {
      // Обычное выключение (остановка машины / длительное нажатие для сброса)
      buttonOffPressed = isPress;
      if (isPress) {
        resetMillis = millis(); 
        if (isOn) buttonOnOffPress(false);
        currentHomingState = HOME_IDLE; // Kills any active sequence
        if (xSemaphoreTake(motionMutex, 10) == pdTRUE) {
          if (x.active) { x.pendingPos = 0; x.speed = x.speedStart; }
          if (z.active) { z.pendingPos = 0; z.speed = z.speedStart; }
          if (a1.active) { a1.pendingPos = 0; a1.speed = a1.speedStart; }
          xSemaphoreGive(motionMutex); 
        }
        if (!isOn && setupIndex > 0) {
          setupIndex = 0; // Exit directly
          lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL; 
        }
        if (mode == MODE_BOLT_WIZ || mode == MODE_SHAFT_WIZ || 
            mode == MODE_CONE_WIZ || mode == MODE_BALL_WIZ) {
          // RESTORE FROM PROTECTED MEMORY
          z.leftStop = z.stdLeftStop;
          z.rightStop = z.stdRightStop;
          x.leftStop = x.stdLeftStop;
          x.rightStop = x.stdRightStop;
          setModeFromTask(MODE_NORMAL);
        }
      } else {
        buttonOffRelease();
      }
    }
    return;
  }


  // Cone Navigation must be handled before anything else.
  //$$$ ConePreset
  bool inConeRatioSetup = optionConePreset &&
    ((mode == MODE_CONE && !optionConeAuto && setupIndex == 1) ||
    (mode == MODE_CONE && optionConeAuto && setupIndex == 2) ||
    (mode == MODE_GRIND && optionGrindTaper && setupIndex == 2) ||
    (mode == MODE_SHAPE && optionShapeTaper && setupIndex == 2) ||
    (mode == MODE_THREAD && optionThreadTaper && setupIndex == 3));

  if (isPress && inConeRatioSetup) {
    if (keyCode == B_LEFT || keyCode == B_RIGHT) {
      if (inNumpad) { 
        inNumpad = false; 
        resetNumpad(); 
      }
      if (keyCode == B_LEFT) {
        coneSelectionIndex--;
        if (coneSelectionIndex < 0) coneSelectionIndex = NUM_CONE_OPTIONS - 1;
      } else { // B_RIGHT
        coneSelectionIndex++;
        if (coneSelectionIndex >= NUM_CONE_OPTIONS) coneSelectionIndex = 0;
      }
      // Synchronize with Cone Wizard
      coneWiz.ratioIndex = coneSelectionIndex;

      if (coneSelectionIndex == 0) { // CUST
        coneRatioPreview = coneWiz.customRatio / prec.coneDivisor; 
      } else { // Preset
        coneRatioPreview = coneOptions[coneSelectionIndex].ratio;
      }
      lcdHashLine3 = LCD_HASH_INITIAL;
      return; // Event handled
    }
  }

  if (mode == MODE_GCODE && isOn) {
    if (isPress && keyCode != B_OFF) beep();
    return;
  }

  // Keyboard may not send release event if another button is pressed before first one is released.
  keypadLeftPressed = false;
  keypadRightPressed = false;
  keypadUpPressed = false;
  keypadDownPressed = false;
  keypadGearsPressed = false;
  keypadTurnPressed = false;

  // Original setup wizard navigation
  if (isPress && 
    (setupIndex == 2 || 
    (setupIndex == 3 && mode == MODE_CONE && optionConeAuto) ||
    (setupIndex == 3 && mode == MODE_GRIND && optionGrindTaper) ||
    (setupIndex == 3 && mode == MODE_SHAPE && optionShapeTaper)) && 
    (keyCode == B_LEFT || keyCode == B_RIGHT)) {
    auxForward = !auxForward;
    return;
  }

  if (isPress && mode == MODE_ELLIPSE &&
      (keyCode == B_LEFT || keyCode == B_RIGHT)) {
    if (setupIndex == 3) {
      ellipseShape = (ellipseShape == 0) ? 1 : 0; // Simple toggle
    } else if (setupIndex == 4) {
      ellipseCut = (ellipseCut == 0) ? 1 : 0; // Simple toggle
    }
    return;
  }

  if (isPress && mode == MODE_GCODE && setupIndex == 1) {
    switch (keyCode) {
      case B_UP:
        if (gcodeProgramIndex > 0) gcodeProgramIndex--;
        else if (gcodeProgramCount > 0) gcodeProgramIndex = gcodeProgramCount - 1;
        break;
      case B_DOWN:
        if (gcodeProgramIndex < gcodeProgramCount - 1) gcodeProgramIndex++;
        else gcodeProgramIndex = 0;
        break;
      case B_MINUS:
        removeGcodeByName(getCurrentGcodeProgramName()); // Web Interface
        return;
    }
  }

  switch (keyCode) {
    // Movement buttons
    case B_LEFT: keypadLeftPressed = isPress; break;
    case B_RIGHT: keypadRightPressed = isPress; break;
    case B_UP: keypadUpPressed = isPress; break;
    case B_DOWN: keypadDownPressed = isPress; break;
    case B_X:
      if (optionHoldZXEnable) {
        static unsigned long buttonXPressTime = 0;
        if (isPress) {
          buttonXPressTime = millis(); // Record start time
        } else { // On Release
          if (millis() - buttonXPressTime > timerHoldLong) {
            x.disabled = !x.disabled; 
            updateEnable(&x);
            beepshort(); // Feedback that mode changed 
          } else { // Short Press
            markAxis0(&x);
          }
          buttonXPressTime = 0;
        }
      } else { // Original Short Press
        if (isPress) markAxis0(&x);
      }
      break;
    case B_Z:
      if (optionHoldZXEnable) {
        static unsigned long buttonZPressTime = 0;
        if (isPress) {
          buttonZPressTime = millis(); // Record start time
        } else { // On Release
          if (millis() - buttonZPressTime > timerHoldLong) {
            z.disabled = !z.disabled;
            updateEnable(&z);
            beepshort(); // Feedback that mode changed
          } else { // Short Press
            markAxis0(&z);
          }
          buttonZPressTime = 0;
        }
      } else { // Original Short Press
        if (isPress) markAxis0(&z);
      }
      break;
    case B_A: {
      if (optionHoldBAHome) {
        static unsigned long buttonAPressTime = 0;
        if (isPress) {
          buttonAPressTime = millis(); // Record start time
        } else { // On Release GO TO ZERO
          if (millis() - buttonAPressTime > timerHoldLong) {
            if (x.active && !x.disabled) {
              currentHomingState = HOME_X_ONLY_START;
            } else {
              beepshort();
            }
          } else { // Short Press
            if (!optionHoldZXEnable) {
              x.disabled = !x.disabled; 
              updateEnable(&x);
            } else { // TOGGLE RAD / DIA 
              dro_dia_mode = !dro_dia_mode;
            }
          }
          buttonAPressTime = 0;
        }
      } else { // Short Press
        if (isPress) {
          if (!optionHoldZXEnable) {
            x.disabled = !x.disabled; 
            updateEnable(&x);
          } else { // TOGGLE RAD / DIA 
            dro_dia_mode = !dro_dia_mode;
          }
        }
      }
      break;
    }
    case B_B: {
      if (optionHoldBAHome) {
        static unsigned long buttonBPressTime = 0;
        if (isPress) {
          buttonBPressTime = millis(); // Record start time
        } else { // On Release Start Safe Home Movement
          if (millis() - buttonBPressTime > timerHoldLong) {
            if (x.active && !x.disabled) {
              currentHomingState = HOME_SEQ_START_X;
             } else if (z.active && !z.disabled) {
              currentHomingState = HOME_SEQ_START_Z;
            } else {
              beepshort();
            }            
          } else { // Short Press
            if (!optionHoldZXEnable) {
              z.disabled = !z.disabled; 
              updateEnable(&z);
            } else { // TOGGLE INC / ABS 
              dro_inc_mode = !dro_inc_mode;
              if (dro_inc_mode) {
                inc_offset_X = x.pos + x.originPos;
                inc_offset_Z = z.pos + z.originPos;
              }
            }
          }
          buttonBPressTime = 0;
        }
      } else { // Short Press
        if (isPress) {
          if (!optionHoldZXEnable) {
            z.disabled = !z.disabled; 
            updateEnable(&z);
          } else { // TOGGLE INC / ABS 
            dro_inc_mode = !dro_inc_mode;
          }
        }
      }
      break;
    }
    case B_SETTINGS: { // SettingsMenu
      if (isOn) {
        beepshort();
        return; 
      }
      static unsigned long settingsPressTime = 0;
      if (isPress) {
        settingsPressTime = millis(); // Record press time
      } else { // On release
        if (millis() - settingsPressTime > timerHoldLong) { // Long press
          currentState = UI_STATE_MENU_BROWSE;
          enterMainSettings();
          resetNumpad();
        } else { // Short press
          drawSummaryScreen();
          summaryScreenEndTime = millis() + timerShowSummary;
        }
        settingsPressTime = 0;
      } 
      break;
    }
    case B_PLUS: // HoldPlusMinus Ticker buttons 
      if (isPress) {
        buttonPlusMinusPress(true); 
        plusButtonTicker.once_ms(250, [](){ 
          plusButtonTicker.attach_ms(100, [](){ buttonPlusMinusPress(true); });
        });
      } else {
        plusButtonTicker.detach();
      }
       break;
    case B_MINUS: // HoldPlusMinus Ticker buttons
      if (isPress) {
        buttonPlusMinusPress(false);
        minusButtonTicker.once_ms(250, [](){
          minusButtonTicker.attach_ms(100, [](){ buttonPlusMinusPress(false); });
        });
      } else {
        minusButtonTicker.detach();
      }
      break;
    case B_DISPL: {
      static unsigned long displayPressTime = 0;
      if (isPress) {
        displayPressTime = millis(); // Record press time
      } else { // On release
        if (millis() - displayPressTime > timerHoldLong) {
          if (showAngle) { 
            zeroSpindlePos(); 
            beepshort();
          } else { 
           beepshort(); 
          }
        } else { // Short press
          buttonDisplayPress();
        }
        displayPressTime = 0;
        lcdHashLine3 = LCD_HASH_INITIAL; 
      }
      break;
    }
    case B_MODE_OTHER: { // Wizard Menu, MasterModeList
      if (optionWizards) {
        if (isPress) {
          resetMillis = millis(); // Record press time
        } else { // On release   
          if (millis() - resetMillis > timerHoldLong) { // Long press
            currentState = UI_STATE_MENU_BROWSE;
            enterWizardMenu();
          } else { // Short Press
            cycleToNextMode();
          }
        }
      } else { // Short Press
        cycleToNextMode();
      }
      break;
    }
    case B_MEASURE: { // Simulate Spindle
      static unsigned long measurePressTime = 0;    
      if (isPress) {
        measurePressTime = millis(); // Start the long-press timer
      } else { // Long Press: Open Simulator Prompt
        // Button Released
        if (millis() - measurePressTime > timerHoldLong) {
          currentState = UI_STATE_SIM_PROMPT;
          lcdHashLine3 = LCD_HASH_INITIAL;
        } else { // Short Press
          buttonMeasurePress(); 
        }
        measurePressTime = 0;
      }
      break;
    }
    case B_STEP: { // WiFi Connect
      static unsigned long stepPressTime = 0;
      int charIndex = 0;
      if (isPress) {
        stepPressTime = millis(); // Start the long-press timer
      } else { // Wifi Connect / Disconnect
        // Button Released
        if (millis() - stepPressTime > timerHoldLong) {
          optionWifiEnable = !optionWifiEnable;
          if (optionWifiEnable == true) {
            setWiFiStatus("Starting WiFi...");
            xTaskCreatePinnedToCore(taskWiFi, "taskWiFI", 10000, NULL, 0, NULL, 0);
          } else {
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);
            setWiFiStatus("WiFi Off");
          }
          saveIfChanged(); 
          beepshort();
          lcdHashLine1 = lcdHashLine3 = LCD_HASH_INITIAL;
        } else { // Short Press
          buttonMoveStepPress(); 
        }
        stepPressTime = 0;
      }
      break;
    }
    case B_REVERSE: { // Enable Auto Cut
      static unsigned long reversePressTime = 0;
      if (isPress) {
        reversePressTime = millis(); // Start the long-press timer
      } else { // Auto Cut
        // Button Released
        if (millis() - reversePressTime > timerHoldLong) {
          optionAutoCut = !optionAutoCut;
          saveIfChanged(); 
         beepshort();
          lcdHashLine1 = LCD_HASH_INITIAL;          
        } else { // Short Press
          if (isOn && !manualMovesAllowedWhenOn()) {
            buttonOnOffPress(false); 
          } else { // Otherwise (Stopped OR Manual Mode) -> FLIP.
            buttonReversePress();
            lcdHashLine3 = LCD_HASH_INITIAL;
          }
        }
        reversePressTime = 0;
      }
      break;
    }

    // Single Press Actions
    default:
    if (isPress) {
        switch (keyCode) {
          case B_STOPL:   buttonLeftStopPress(&z); break;
          case B_STOPR:   buttonRightStopPress(&z); break;
          case B_STOPU:   buttonLeftStopPress(&x); break;
          case B_STOPD:   buttonRightStopPress(&x); break;
          //case B_STEP:    buttonMoveStepPress(); break;
          /*case B_REVERSE:
            // If machine is ON, and we are NOT in a safe manual mode -> STOP 
            if (isOn && !manualMovesAllowedWhenOn()) {
              buttonOnOffPress(false); 
            } else {
              // Otherwise (Stopped OR Manual Mode) -> FLIP.
              buttonReversePress();
              lcdHashLine3 = LCD_HASH_INITIAL;
            }
            break;*/
          //case B_MEASURE: buttonMeasurePress(); break;
          // --- Mode Selection or A1 Settings ---
          case B_MODE_GEARS: // Move Minus
            if (mode == MODE_A1) keypadGearsPressed = isPress;
            else if (isPress) setModeFromTask(MODE_NORMAL);
            break;
          case B_MODE_TURN:// Move Plus
            if (mode == MODE_A1) keypadTurnPressed = isPress;
            else if (isPress) setModeFromTask(MODE_TURN);
            break;
          case B_MODE_THREAD: // Zero A1
            if (mode == MODE_A1 || (mode == MODE_GCODE && a1.active)) markAxis0(&a1);
            else setModeFromTask(MODE_THREAD);
            break;
          case B_MODE_FACE: // Left Stop A1
            if (mode == MODE_A1) buttonRightStopPress(&a1); 
            else setModeFromTask(MODE_FACE);
            break;
          case B_MODE_CONE: // Right Stop A1
            if (mode == MODE_A1) buttonLeftStopPress(&a1);
            else setModeFromTask(MODE_CONE);
            break;
          case B_MODE_CUT: // Ena A1
            if (mode == MODE_A1) {
              a1.disabled = !a1.disabled; 
              updateEnable(&a1);
            } else {
              setModeFromTask(MODE_CUT);
            }
            break;
        }
      }
      break;
  }
}

void processKeypadEvent() {
  int event = 0;  
  if (wsKeycode != 0) { 
    event = wsKeycode; 
    wsKeycode = 0; 
  } else if (keypad.available() > 0) {
    event = keypad.getEvent(); 
  } 

  // --- Handle the Summary Timer ---
  if (summaryScreenEndTime != 0) {
    if (millis() > summaryScreenEndTime) {
      summaryScreenEndTime = 0; // Timer expire
      lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL;
    } else {
      if (event != 0) return; // A key was pressed, consume it and do nothing.
    }
  }

// ===== ИЗВЛЕЧЕНИЕ КОДА КНОПКИ И СОСТОЯНИЯ =====
int keyCode = event & 0x7F;
bool isPress = bitRead(event, 7) == 1;
// ===============================================

// ===== ДОЛГОЕ НАЖАТИЕ ON (перехват в любом состоянии) =====
if (keyCode == B_ON) {
    if (isPress) {
        buttonOnPressed = true;
        buttonOnPressTime = millis();
    } else {
        buttonOnPressed = false;
        if (millis() - buttonOnPressTime > 5000) {
           
            delay(100);
            ESP.restart();
        }
    }
    // НЕ делаем return, чтобы короткое нажатие обработалось дальше
}
// =============================================================

  if (event == 0) return;


  // --- MASTER KEYPAD ROUTER ---
  switch (currentState) {
    case UI_STATE_SIM_PROMPT:
      handleSimPromptKey(event);
      break;
    case UI_STATE_MENU_BROWSE:
    case UI_STATE_MENU_EDIT:
      handleSettingsMenuKey(event);
      break;
    case UI_STATE_RESET:
      handleResetConfirmKey(event);
      break;
    case UI_STATE_NORMAL:
      handleMainScreenKey(event);
      break;
  }
}

void taskDisplay(void *param) {
  while (emergencyStop == ESTOP_NONE) {
    if (currentState != previousState) {
      lcd.clear(); 
      previousState = currentState;
    }

    switch (currentState) {
      case UI_STATE_SIM_PROMPT: 
        drawSimPrompt(); 
        break;
      case UI_STATE_MENU_BROWSE:      
      case UI_STATE_MENU_EDIT: 
        drawSettingsMenu(); 
        break;
      case UI_STATE_RESET: 
        drawResetConfirm(); 
        break;
      case UI_STATE_NORMAL:  
      default: { // UI_STATE_NORMAL
        if (justExitedMenu) { // Use your working lockout flag, repurposed slightly
          lcd.clear();
          lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL;
          justExitedMenu = false; // Reset the flag
        }
        drawMainScreen();
        break;
      }
    }

    // Calling Preferences.commit() blocks all interrupts for 30ms, don't call saveIfChanged() if
    // encoder is likely to move soon.
    unsigned long now = micros();
    

     // ЖЕСТКАЯ БЛОКИРОВКА: Если джойстик или РГИ в движении, либо мы крутим меню —
    // вообще не тратим время процессора на проверку и запись флеш-памяти!
    if (currentState == UI_STATE_NORMAL && !stepperIsRunning(&z) && !stepperIsRunning(&x)) {
      if (now > spindleEncTime + SAVE_DELAY_US && 
          (now < saveTime || now > saveTime + SAVE_DELAY_US) && 
          (now < keypadTimeUs || now > keypadTimeUs + SAVE_DELAY_US)) {
        if (saveIfChanged()) saveTime = now;
      }
    }
    
    if (beepFlag) {
      beepFlag = false;
      beep();
    }
    if (abs(z.pendingPos) > z.estopSteps || abs(x.pendingPos) > x.estopSteps) {
      setEmergencyStop(ESTOP_POS);
    }
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("AVARIYA STOP");
  lcd.setCursor(0, 1);
  if (emergencyStop == ESTOP_KEY) {
    lcd.print("Key down at power-up");
    lcd.setCursor(0, 2);
    lcd.print("Sboi stanka?");
  } else if (emergencyStop == ESTOP_POS) {
    lcd.print("Vne predelov");
    lcd.setCursor(0, 2);
    lcd.print("outside machine");
  } else if (emergencyStop == ESTOP_MARK_ORIGIN) {
    lcd.print("Nelzya");
    lcd.setCursor(0, 2);
    lcd.print("mark origin");
  } else if (emergencyStop == ESTOP_ON_OFF) {
    lcd.print("Unable to");
    lcd.setCursor(0, 2);
    lcd.print("turn on/off");
  } else if (emergencyStop == ESTOP_OFF_MANUAL_MOVE) {
    lcd.print("Off during");
    lcd.setCursor(0, 2);
    lcd.print("manual move");
  }
  vTaskDelete(NULL);
}

void taskKeypad(void *param) {
  while (emergencyStop == ESTOP_NONE) {
    processKeypadEvent();

    if (joystickActive) processJoystick();
    buttonLeftPressed = keypadLeftPressed || joystickLeftPressed;
    buttonRightPressed = keypadRightPressed || joystickRightPressed;
    buttonUpPressed = keypadUpPressed || joystickUpPressed;
    buttonDownPressed = keypadDownPressed || joystickDownPressed;
    buttonGearsPressed = keypadGearsPressed || joystickGearsPressed;
    buttonTurnPressed = keypadTurnPressed || joystickTurnPressed;

    taskYIELD();
  }
  vTaskDelete(NULL);
}

//##### INTERFACE_LCD.CPP ######