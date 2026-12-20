//##### GLOBALS.H #####
#ifndef GLOBALS_H
#define GLOBALS_H

#include "config_setup.h"
#include "types.h"
#include <Arduino.h>
#include "driver/pulse_cnt.h"
#include <Adafruit_TCA8418.h> // Required for the type definition
#include <Ticker.h>           // Required for Ticker type
#include <FS.h>
#include <LittleFS.h>

// --- LCD EXTERN DECLARATION ---
#ifdef DISP_I2C
  #include <LiquidCrystal_I2C_pt.h> //Сначала необходимо добавить заголовок библиотеки.
  extern LiquidCrystal_I2C lcd;     // Объявите, что объект существует.
#else
  #include <LiquidCrystal.h>
  extern LiquidCrystal lcd;
#endif

// --- Shared Hardware Objects ---
extern Adafruit_TCA8418 keypad;

// --- Tickers ---
// Only extern these if main.ino needs to touch them. 
// If only interface.cpp uses them, you don't need to extern them here.
extern Ticker plusButtonTicker;
extern Ticker minusButtonTicker;

// --- System Status ---
extern UiSystemState currentState;
extern UiSystemState previousState;
extern HomingState currentHomingState;

// --- Display Variables ---
extern long lcdHashLine0;
extern long lcdHashLine1;
extern long lcdHashLine2;
extern long lcdHashLine3;
extern bool splashScreen;


// WiFi credentials
extern const char* DEFAULT_SSID;
extern const char* DEFAULT_PASS;

extern String wifiSSID;
extern String savedWifiSSID;
extern String wifiPassword;
extern String savedWifiPassword;
extern bool optionWifiEnable;
extern unsigned long buttonOnPressTime;
// --- Input / Keypad Variables ---
extern unsigned long keypadTimeUs;

// Raw input from Keypad/Nextion
volatile extern bool keypadLeftPressed;
volatile extern bool keypadRightPressed;
volatile extern bool keypadUpPressed;
volatile extern bool keypadDownPressed;
volatile extern bool keypadGearsPressed;
volatile extern bool keypadTurnPressed;

// Final "Composite" State for Motor Tasks
volatile extern bool buttonLeftPressed;
volatile extern bool buttonRightPressed;
volatile extern bool buttonUpPressed;
volatile extern bool buttonDownPressed;
volatile extern bool buttonGearsPressed;
volatile extern bool buttonTurnPressed;

extern bool buttonOffPressed;
extern bool buttonOnPressed;

extern bool inNumpad;
extern int numpadDigits[]; // Size defined in main
extern int numpadIndex;

extern unsigned long summaryScreenEndTime;
extern bool justExitedMenu;

// --- Machine State ---
extern bool isOn;
extern bool nextIsOn;
extern bool nextIsOnFlag;
extern unsigned long resetMillis;
extern int emergencyStop;
extern bool beepFlag;

// --- Motion & Threading ---
extern long dupr; // Pitch
extern long savedDupr;
extern long nextDupr;
extern bool nextDuprFlag;

extern SemaphoreHandle_t motionMutex;

extern int starts;
extern int savedStarts;
extern int nextStarts;
extern bool nextStartsFlag;

// --- Spindle & Encoder ---
extern unsigned long saveTime;
extern unsigned long spindleEncTime;
extern unsigned long spindleEncTimeDiffBulk;
extern unsigned long spindleEncTimeAtIndex0;
extern int spindleEncTimeIndex;
extern long SPINDLE_STEPS_INT;
extern float SPINDLE_STEPS_FLOAT;
extern long RPM_BULK;

extern long spindlePos;
extern long spindlePosAvg;
extern long savedSpindlePosAvg;
extern long savedSpindlePos;

extern int spindlePosSync;
extern int savedSpindlePosSync;

extern long spindlePosGlobal;
extern long savedSpindlePosGlobal;

// --- Display Configuration ---
extern bool showAngle;
extern bool showTacho;
extern bool savedShowAngle;
extern bool savedShowTacho;
extern int shownRpm;
extern unsigned long shownRpmTime;

// --- Movement Settings ---
extern long moveStep;
extern long savedMoveStep;

// --- Modes ---
extern volatile int mode;
extern int nextMode;
extern bool nextModeFlag;
extern int savedMode;
extern bool modeEnabled[];
extern int measure;
extern int savedMeasure;

// --- Cone ---
extern float coneRatio;
extern float savedConeRatio;
extern float nextConeRatio;
extern bool nextConeRatioFlag;

// --- Operation State (Turn, etc) ---
extern int turnPasses;
extern int savedTurnPasses;

extern long setupIndex;
extern bool auxForward;
extern bool savedAuxForward;

extern long opIndex;
extern bool opIndexAdvanceFlag;
extern long opSubIndex;
extern int opDuprSign;
extern long opDupr;
extern bool grindDirectionForward;

// --- Timer Settings ---
extern long timerHoldLong;
extern long savedTimerHoldLong;
extern long timerShowSummary;
extern long savedTimerShowSummary;
extern long timerJogDelay;
extern long savedTimerJogDelay;

// Hardware Timers
extern hw_timer_t *async_timer;
extern bool timerAttached;

// --- Shared boolean option variables ---
extern bool optionConePreset;
extern bool savedOptionConePreset;
extern bool optionConeAuto;
extern bool savedOptionConeAuto;
extern bool optionThreadTaper;
extern bool savedOptionThreadTaper;
extern bool optionThreadMulti;
extern bool savedOptionThreadMulti;
extern bool optionGrindTaper;
extern bool savedOptionGrindTaper;
extern bool optionShapeTaper;
extern bool savedOptionShapeTaper;
extern bool optionHoldZXEnable;
extern bool savedOptionHoldZXEnable;
extern bool optionHoldBAHome;
extern bool savedOptionHoldBAHome;
extern bool optionMessages;
extern bool savedOptionMessages;
extern bool optionDynamicIcons;
extern bool savedOptionDynamicIcons;
extern bool optionStepIcon;
extern bool savedOptionStepIcon;
extern bool optionFixedDecimals;
extern bool savedOptionFixedDecimals;
extern bool optionWizards;
extern bool savedOptionWizards;
extern bool optionAutoCut;
extern bool savedOptionAutoCut;

extern volatile bool limitZMinus;
extern volatile bool limitZPlus;
extern volatile bool limitXMinus;
extern volatile bool limitXPlus;

// --- Machine Control ---
void processHomingSequence();
void setIsOnFromTask(bool on);
void setIsOnFromLoop(bool on);
void setEmergencyStop(int kind);
void beep();
void beepshort();

// --- Core Motion Logic (Used by Modes/Wizards) ---
bool stepToFinal(Axis* a, long newPos);
bool stepToContinuous(Axis* a, long newPos);
long posFromSpindle(Axis* a, long s, bool respectStops);
long spindleFromPos(Axis* a, long p);
void markOrigin(); // Used by modes to sync
void markAxis0(Axis* a); // Used by Main Screen
void updateEnable(Axis* a); // Used when toggling active in menus
void zeroSpindlePos();
int getApproxRpm();
long getAxisPosDu(Axis* a);
long getAxisStopDiffDu(Axis* a);
long getStepMaxSpeed(Axis* a);
bool stepTo(Axis* a, long newPos, bool continuous);
unsigned int getTimerLimit();
void updateAsyncTimerSettings();

// --- Numpad Logic (Input Parsing) ---
void numpadPress(int digit);
void numpadBackspace();
void resetNumpad();
void numpadPlusMinus(bool plus);
bool processNumpad(int keyCode, bool isPress);
long getNumpadResult();
float numpadToConeRatio();
long numpadToDeciMicrons();
bool processNumpadResult(int keyCode); 

// --- Shared Motion Functions called by Wizards ---
void modeTurn(Axis* main, Axis* aux);
void modeCone();
void modeCut(); // For Ball Wizard Necking
void modeEllipse(Axis* main, Axis* aux);
void modeGrind();
void modeShape(Axis* main, Axis* aux);

// --- LCD Display & Icon Helpers ---
void printLcdSpaces(int charIndex);
int printDeciMicrons(long deciMicrons, int precisionPointsMax);
int printDegrees(long degrees10000);
int printDupr(long value, int precision = 0);
int printAxisPos(Axis* a);
int printAxisStopDiff(Axis* a, bool addTrailingSpace);
int printAxisPosWithName(Axis* a, bool addTrailingSpace);
int printNoTrailing0(float value);
int printMode();

// --- Unit & Conversion Helpers ---
long stepsToDu(Axis* a, long steps);
long spindleModulo(long value);
int getIndexForRatio(double ratio);
long getThreadDepthDu();
void recalculateMotorSteps(Axis* a);
void recalculateSpindlePPR();
void calculateBacklashSteps(Axis* a);
void recalculateEstopSteps(Axis* a);

// --- Mode/State Helpers ---
bool needZStops();
bool isPassMode();
bool manualMovesAllowedWhenOn();
int getLastSetupIndex();
long getPassModeZStart();
long getPassModeXStart();
bool isContinuousStep();
long getMoveStepForAxis(Axis* a);
void applySettings(); // If menus need to force update

// --- System & Save ---
void loadSettings();
bool saveIfChanged();
void reset(); // Soft Reset
void forceFactoryReset(); // Hard Reset
long normalizePitch(long pitch);

// --- ISR Interrupts ---
void IRAM_ATTR onAsyncTimer();
void setupQuadratureHardware(pcnt_unit_handle_t* unit, pcnt_channel_handle_t* hexA, pcnt_channel_handle_t* hexB, int pinA, int pinB, int filterNs);
void applyHardwareInversion(pcnt_channel_handle_t chanA, pcnt_channel_handle_t chanB, bool invert);
void IRAM_ATTR pulse1Enc();
void IRAM_ATTR pulse2Enc();
void initHandwheel();
void initAxisMotors();
void initSpindle();
void initDRO();
void initJoystick();
void processSpindleCounter();
void discountFullSpindleTurns();

// --- DRO Scales Handler ---
void checkAxisStall(Axis* a, DROScale* s);
void checkStallCondition();
void initScalesHardware(DROScale* s, int pinA, int pinB);
void initDRO();
void updateScales();
long getScalePosDu(DROScale* s);
void resetScaleAccumulator(DROScale* s);

// --- Joystick Handler ---
void initJoystick();
void processJoystick();

// --- Async Timer ---
unsigned int getTimerLimit();
void updateAsyncTimerSettings();

// --- Hardware/Interrupts ---
int getAndResetPulses(Axis* logicalAxis);

// --- State Setters ---
void setDupr(long value);
void applyDupr();
void setStarts(int value);
void applyStarts();
void setModeFromTask(int value);
void setModeFromLoop(int value);
void setTurnPasses(int value);
void setConeRatio(float value);
void applyConeRatio();
void setMeasure(int value);
void cycleToNextMode();

// -- Stops Logic ---
void setLeftStop(Axis* a, long value);
void setRightStop(Axis* a, long value);
void leaveStop(Axis* a, long oldStop);
void applyLeftStop(Axis* a);
void applyRightStop(Axis* a);

// --- Button Actions (The "Effect" of the button) ---
void buttonPlusMinusPress(bool plus);
void buttonOnOffPress(bool on);
void buttonOffRelease();
void buttonLeftStopPress(Axis* a);
void buttonRightStopPress(Axis* a);
void buttonDisplayPress();
void buttonMoveStepPress();
void buttonMeasurePress();
void buttonReversePress();

// --- Validation for Modes List ---
bool isAlwaysActive();
bool isXActive();
bool isA1Active();
extern const int totalModeCount;
extern bool modeEnabled[];
extern bool savedModeEnabled[];
extern const ModeInfo allModes[];
extern const int modeCycleList[];
extern const int modeCycleCount;
extern int visibleModeIndices[]; 
extern int numVisibleModes;
int getMasterModeIdx(int modeConst);
void updateVisibleModeList();

// --- Shared Wizard Data ---
extern BoltWizardData boltWiz;
extern ConeWizardData coneWiz;
extern ShaftWizardData shaftWiz;
extern BallWizardData ballWiz;
extern long duprWizard; // Wizard Feed
extern bool forceWizardAutoCycle;
void modeBoltWizard();
void modeConeWizard();
void modeShaftWizard();
void modeBallWizard();

extern volatile bool driverAlarm;

// --- Validation for Cone Preset ---
extern const ConeSetting coneOptions[];
extern const int NUM_CONE_OPTIONS;
extern int coneSelectionIndex;
extern float coneRatioPreview;

// --- Spindle Objects --
extern SpindleData spindleSettings;
extern pcnt_unit_handle_t spindle_pcnt_unit;

// --- Handwheel Objects ---
extern Handwheel pulse1;
extern Handwheel pulse2;
extern volatile long pulse1Delta;
extern volatile long pulse2Delta;

// --- DRO Scales Objects ---
extern DROScale scaleZ;
extern DROScale scaleX;

// --- Joystick Objects ---
extern bool isUsedESP32_Dev;
extern bool joystickActive;           // false=disabled, true=enabled 
extern bool savedJoystickActive;
extern int joystickType;              // 0=Poti, 1=Switch 
extern int savedJoystickType;
extern bool joystickFastMove;         // false=disabled, true=enabled 
extern bool savedJoystickFastMove;
// State tracking for the button
extern unsigned long joyBtnPressTime; // When was the button first pressed?
extern bool joyBtnIsPressed;          // Is the button currently being held down?
extern bool joyFastMoveActive;        // Is the "Fast Move" (speed doubler) active?
// Speed Factors
extern volatile float joySpeedFactorZ;    // 0.0 to 1.0
extern volatile float joySpeedFactorX;    // 0.0 to 1.0
extern volatile float joySpeedFactorA1;   // 0.0 to 1.0
extern volatile float joySpeedFactorFast; // 2.0
extern int fastMaxSpeed;
extern int savedFastMaxSpeed;

// Joystick-specific direction flags
extern volatile bool joystickLeftPressed;
extern volatile bool joystickRightPressed;
extern volatile bool joystickUpPressed;
extern volatile bool joystickDownPressed;
extern volatile bool joystickGearsPressed;  // A1=C
extern volatile bool joystickTurnPressed;   // A1=C

extern float joySpeedFactorFastZ;
extern float savedJoySpeedFactorFastZ;
extern int fastMaxSpeedZ;
extern int savedFastMaxSpeedZ;
extern float joySpeedFactorFastX;
extern float savedJoySpeedFactorFastX;
extern int fastMaxSpeedX;
extern int savedFastMaxSpeedX;

// --- Axis Objects ---
void initAxis(Axis* a, char name, bool active, bool rotational, 
  long nativeSteps, long motorGear, long axisGear, float screwPitch, 
  long speedStart, long speedManualMove, long acceleration, 
  bool invertStepper, bool invertEnable,  bool invertDisplay, bool needsRest, 
  long maxTravelMm, long backlashDu, int ena, int dir, int step);

extern Axis z;
extern Axis x;
extern Axis a1;

// Allow main.ino to reset trackers if needed (e.g. currentSlotBitmaps[7] = NULL)
extern byte* currentSlotBitmaps[8]; 

// --- LCD Helper Functions ---
void loadStandardCustomChars();
void loadDynamicIcon(int slot, byte* bitmap);

// --- LCD Bitmap References ---
extern byte customCharMm[];
extern byte customCharLimUp[];
extern byte customCharLimDown[];
extern byte customCharLimLeft[];
extern byte customCharLimRight[];
extern byte customCharLimUpDown[];
extern byte customCharLimLeftRight[];

// --- LCD Dynamic Shapes ---
extern byte customCharSphereExtRight[];
extern byte customCharSphereExtLeft[];
extern byte customCharSphereInt[];
extern byte customCharRadiusInt[];
extern byte customCharRadiusExtLeft[];
extern byte customCharRadiusExtRight[];

// --- LCD Cone Icons ---
extern byte customCharConeExtRight[];
extern byte customCharConeExtLeft[];
extern byte customCharConeIntRight[];
extern byte customCharConeIntLeft[];

// --- LCD Mode Icons ---
extern byte customCharTurnExtRight[];
extern byte customCharTurnExtLeft[];
extern byte customCharTurnInt[];
extern byte customCharShaftExt[];
extern byte customCharBoreInt[];
extern byte customCharThreadExt[];
extern byte customCharThreadInt[];
extern byte customCharCutExt[];
extern byte customCharCutInt[];
extern byte customCharFaceRight[];
extern byte customCharFaceLeft[];
extern byte customCharDrill[];

// --- LCD Step Icons ---
extern byte customCharStep100[];
extern byte customCharStep010[];
extern byte customCharStep001[];

// --- Main Event Handlers ---
void drawSimPrompt();
void handleSimPromptKey(int event);
void drawMainScreen();
void handleMainScreenKey(int event);
void processKeypadEvent(); // The Master Router
void taskDisplay(void *param);
void taskKeypad(void *param);

void updatePrecisionSettings();
extern PrecisionSettings prec;

// --- DRO State Variables ---
extern bool dro_dia_mode; // X-Axis Display Mode: false = Rad, true = Dia
extern bool dro_inc_mode; // Coordinate Mode: false = Abs, true = Inc
// Offsets to store the zero point for Incremental mode
// We store these in STEPS to ensure precision
extern volatile long inc_offset_X; 
extern volatile long inc_offset_Z;
extern volatile long inc_offset_X_scale; 
extern volatile long inc_offset_Z_scale;

extern int ellipseShape; // 0=Sphere, 1=Radius
extern int ellipseCut; // 0=Onion, 1=Full

extern bool simulateSpindle;

extern const char* homingMsg;

#endif
//##### GLOBALS.H #####