//##### MENUS_LCD.H #####
#ifndef NEW_MENUS_LCD_H
#define NEW_MENUS_LCD_H

#include <Arduino.h>
#include "types.h"

extern const int NUM_TABS_TOTAL;
extern const int NUM_WIZ_TABS;

// Context Switching
extern const MenuTab* activeTabList; 
extern int activeTabCount;
extern const MenuCell* cell;

// Global State Variables
extern int currentTab;
extern int currentRow;
extern int topVisibleRow;
extern long editValueInt;

extern bool isWizardMode;

// Menu Tabs
extern MenuTab menuMode;
extern MenuTab menuOptions;
extern MenuTab menuTimers;
extern MenuTab menuBacklash;
extern MenuTab menuAxisZ;
extern MenuTab menuAxisX;
extern MenuTab menuAxisA1;
extern MenuTab menuSpindle;
extern MenuTab menuPulse1;
extern MenuTab menuPulse2;
extern MenuTab menuFeatures;
extern MenuTab menuAxis;
extern MenuTab menuEncoder;
extern MenuTab menuJoystick;
extern MenuTab menuScales;
extern MenuTab menuWifi;
extern MenuTab menuSSID;
extern MenuTab menuPASS;
extern MenuTab menuReset;
extern MenuTab menuMain;

// Wizards Tabs
extern MenuTab menuBoltWizard;
extern MenuTab menuShaftWizard;
extern MenuTab menuConeWizard;
extern MenuTab menuBallWizard;
extern MenuTab menuWizard;

// VIRTUAL KEYBOARD
// Keyboard State
extern String wifiBuffer;
extern String vKbdSSID_Buf;
extern String vKbdPass_Buf;
// Typing state
extern int kbSet;    // 0:abc, 1:ABC, 2:#?!
extern int kbCursor; // 0-12
extern int kbRow ;    // 0-1

// --- Helper Macros for cleanliness ---
// {pointer, type, actual val, min val, max val, read only}
#define CELL_NONE                         { NULL, TYPE_NONE, 0, 0, 0, true }
#define CELL_NA                           { NULL, TYPE_NA, 0, 0, 0, true }
#define CELL_LOCKED                       { NULL, TYPE_LOCKED, 0, 0, 0, true } 
#define CELL_BOOL(ptr)                    { ptr,  TYPE_BOOL, 1, 0, 1, false }
#define CELL_INT(ptr, min, max)           { ptr,  TYPE_INT, 1, min, max, false }
#define CELL_FLOAT(ptr, mul, min, max)    { ptr,  TYPE_FLOAT, mul, min, max, false }
#define CELL_LONG_DEC(ptr, mul, min, max) { ptr,  TYPE_LONG_DEC, mul, min, max, false }
#define CELL_JOY_TYPE(ptr)                { ptr,  TYPE_JOY_TYPE,   1, 0, 1, false } // 0=Poti, 1=Switch
#define CELL_SELECT_AXIS(ptr)             { ptr,  TYPE_SELECT_AXIS, 1, 0, 2, false } // 0=Z, 1=X, 2=C
#define CELL_TEXT(ptr)                    { ptr,  TYPE_INT, 0, 0, 0, true } // Read-only int
#define CELL_WIZ_TOGGLE(ptr)              { ptr,  TYPE_WIZ_TOGGLE, 1, 0, 1, false }
#define CELL_WIZ_DIST(ptr, mx)            { ptr,  TYPE_WIZ_DIST, 1, 0, mx, false }
#define CELL_WIZ_PITCH(ptr)               { ptr,  TYPE_WIZ_PITCH, 0, 0, 999999, false }
#define CELL_WIZ_CONE_RATIO(ptr)          { ptr,  TYPE_WIZ_CONE_RATIO, 1, 0, 0, false  }
#define CELL_WIZ_CMD                      { NULL, TYPE_WIZ_CMD, 0, 0, 0, false }


// --- Summary Screen ---
void printAxisSummaryLine(int line, Axis* a, byte leftIcon, byte rightIcon);
void drawSummaryScreen();

// Function Prototypes
void populateModeMenu();

bool isWizardDiaValid(const MenuTab* pTab);
bool isWizardLenValid(const MenuTab* pTab);
bool isRowInvalid(const MenuTab* pTab, const MenuRow* pRow);
bool hasWizardErrors();

int printFormatedCellValue(const MenuCell* cell, const MenuRow* pRow, const MenuTab* pTab);
int drawNumpadOverlay();
void refreshMenuMetadata();
void enterMainSettings();
void enterWizardMenu();
void drawSettingsMenu();
void handleSettingsMenuKey(int event);
void drawVirtualKeyboard();
void handleKeyboardInput(int key);

// Reset 
void drawResetConfirm();
void handleResetConfirmKey(int event);

#endif
//##### MENUS_LCD.H #####