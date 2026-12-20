//##### INTERFACE_LCD.H ######
#ifndef INTERFACE_LCD_H
#define INTERFACE_LCD_H

#include <Arduino.h>
#include "types.h"

void beep();
void beepshort();
void updatePrecisionSettings();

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

// --- Display Helpers ---
void loadStandardCustomChars();
void loadDynamicIcon(int slot, byte* bitmap);
int printDeciMicrons(long deciMicrons, int precisionPointsMax);
int printDupr(long value, int precision);
int printAxisPos(Axis* a);
int printAxisStopDiff(Axis* a, bool addTrailingSpace);
int printAxisPosWithName(Axis* a, bool addTrailingSpace);
int printNoTrailing0(float value);
int printMode();
void printLcdSpaces(int charIndex);

// Interface Helpers
int getLastSetupIndex();
long getPassModeZStart();
long getPassModeXStart();
bool needZStops();
bool isPassMode();
const char* getLabelForRatio(double ratio);
int getIndexForRatio(double ratio);
long getThreadDepthDu();

// --- Numpad Logic ---
bool handleDigitEntry(int keyCode, bool isPress);
bool processNumpad(int keyCode, bool isPress);
bool processNumpadResult(int keyCode);
long getNumpadResult();
float numpadToConeRatio();
long numpadToDeciMicrons();
void numpadPress(int digit);
void numpadBackspace();
void numpadPlusMinus(bool plus);
void resetNumpad();

// --- Button Actions ---
void buttonPlusMinusPress(bool plus);
void buttonOnOffPress(bool on);
void buttonOffRelease();
void buttonLeftStopPress(Axis* a);
void buttonRightStopPress(Axis* a);
void buttonDisplayPress();
void buttonMoveStepPress();
void buttonMeasurePress();
void buttonReversePress();
void cycleToNextMode();

// --- Sequence ---
void applySettings(); //(This applies the "Next" variables to "Current").
long normalizePitch(long pitch);

// --- Main Event Handlers ---
void drawSimPrompt();
void handleSimPromptKey(int event);
void drawMainScreen();
void handleMainScreenKey(int event);
void processKeypadEvent(); // The Master Router
void taskDisplay(void *param);
void taskKeypad(void *param);

// --- Validation for Modes List ---
bool isAlwaysActive();
bool isXActive();
bool isA1Active();
extern const int totalModeCount; // interface_nextion
extern const ModeInfo allModes[];
int getMasterModeIdx(int modeConst);
void updateVisibleModeList();

// --- Validation for Cone Preset ---
extern const ConeSetting coneOptions[];
extern const int NUM_CONE_OPTIONS;
extern int coneSelectionIndex;
extern float coneRatioPreview;

#endif
//##### INTERFACE_LCD.H ######