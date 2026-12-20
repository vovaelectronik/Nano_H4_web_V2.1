//##### MENUS_LCD.CPP #####
#include "menus_LCD.h"
#include "interface_LCD.h"
#include "interface_web.h"
#include "config_setup.h"
#include "config_hardware.h"
#include "globals.h"
#include <Preferences.h>
#include "settings.h"

// Context Switching
const MenuTab* currentMenu = NULL; //&menuMain; // Pointer to the active menu
const MenuTab* activeTabList = NULL; 
int activeTabCount = 0;

// Global State Variables
int currentTab = 0;  
int currentRow = 0;
int topVisibleRow = 0; 
long editValueInt = 0;

bool isWizardMode = false;

// VIRTUAL KEYBOARD
// Keyboard State
String wifiBuffer ="";
String vKbdSSID_Buf = "";
String vKbdPass_Buf = "";
// Typing state
int kbSet = 0;    // 0:abc, 1:ABC, 2:#?!
int kbCursor = 0; // 0-12
int kbRow = 0;    // 0-1

const char* charSets[3][2] = {
  {"abcdefghijklm", "nopqrstuvwxyz"},
  {"ABCDEFGHIJKLM", "NOPQRSTUVWXYZ"},
  {"!@#$%&*()-+/=", "?<>|{}[]_,.;:"}
};

// --- MENU DEFINITIONS ---
// --- LEVEL 2 (Actual Settings) ---
// Options Config
MenuRow rowsOptions[] = {
  { "NASRT KONUS", { &optionConePreset,    TYPE_BOOL, 1, 0, 1, false } },
  { "AUTO KONUS",  { &optionConeAuto,      TYPE_BOOL, 1, 0, 1, false } },
  { "REZBA KONUS", { &optionThreadTaper,   TYPE_BOOL, 1, 0, 1, false } },
  { "REZBA MNGZAH",{ &optionThreadMulti,   TYPE_BOOL, 1, 0, 1, false } },
  { "SHLIF KONUS", { &optionGrindTaper,    TYPE_BOOL, 1, 0, 1, false } },
  { "FORMA KONUS", { &optionShapeTaper,    TYPE_BOOL, 1, 0, 1, false } },
  { "Hold ZX Ena", { &optionHoldZXEnable,  TYPE_BOOL, 1, 0, 1, false } },
  { "Hold BA Home",{ &optionHoldBAHome,    TYPE_BOOL, 1, 0, 1, false } },
  { "SOOBSH",      { &optionMessages,      TYPE_BOOL, 1, 0, 1, false } },
  { "Dynam Icons", { &optionDynamicIcons,  TYPE_BOOL, 1, 0, 1, false } },
  { "Step Icon",   { &optionStepIcon,      TYPE_BOOL, 1, 0, 1, false } },
  { "Fixed Deci",  { &optionFixedDecimals, TYPE_BOOL, 1, 0, 1, false } },
  { "MASTERA",     { &optionWizards,       TYPE_BOOL, 1, 0, 1, false } }
};
MenuTab menuOptions = { NULL, rowsOptions, sizeof(rowsOptions)/sizeof(MenuRow),  &menuFeatures };

// Timers Config
MenuRow rowsTimers[] = {
  { "Dolg Najt",  { &timerHoldLong,    TYPE_INT, 1, 100, 10000, false } },
  { "Show Summ",  { &timerShowSummary, TYPE_INT, 1, 100, 10000, false } },
  { "Zaderjka",   { &timerJogDelay,    TYPE_INT, 1, 100, 10000, false } }
};
MenuTab menuTimers = { NULL, rowsTimers, sizeof(rowsTimers)/sizeof(MenuRow),   &menuFeatures };

// Axis Config Menu
// MACROS FOR REPETITIVE MENUS (Axes)
#define AXIS_ROWS(ax) \
  { "AKTIV",     { &ax.active,           TYPE_BOOL,      1, 0, 1, false } }, \
  { "VRASH",     { &ax.rotational,       TYPE_BOOL,      1, 0, 1, false } }, \
  { "INV NAPR",  { &ax.invertStepper,    TYPE_BOOL,      1, 0, 1, false } }, \
  { "INV VKL",   { &ax.invertEnable,     TYPE_BOOL,      1, 0, 1, false } }, \
  { "SHAG",      { &ax.screwPitch,       TYPE_FLOAT,     0, 0, 99999, false } }, \
  { "MAX HOD",   { &ax.maxTravelMm,      TYPE_MM_TRAVEL, 1, 0, 5000, false } }, \
  { "Mikro SHAG",{ &ax.nativeSteps,      TYPE_INT,       1, 200, 50000, false } }, \
  { "MOT PER",   { &ax.motorGear,        TYPE_INT,       1, 1, 1000, false } }, \
  { "OS PER",    { &ax.axisGear,         TYPE_INT,       1, 1, 1000, false } }, \
  { "START SK", { &ax.speedStart,       TYPE_INT,       1, 100, 100000, false } }, \
  { "MAX SKOR", { &ax.speedManualMove,  TYPE_INT,       1, 100, 100000, false } }, \
  { "RAZGON",   { &ax.acceleration,     TYPE_INT,       1, 1000, 1000000, false } }, \
  { "OTDYKH",    { &ax.needsRest,        TYPE_BOOL,      1, 0, 1, false } }, \
  { "INV EKR",   { &ax.invertDisplay,    TYPE_BOOL,      1, 0, 1, false } }

// Use the macro to instantly generate unique arrays for Z, X, and Y!
MenuRow rowsAxisZ[] =  { AXIS_ROWS(z) };
MenuRow rowsAxisX[] =  { AXIS_ROWS(x) };
MenuRow rowsAxisA1[] = { AXIS_ROWS(a1) };
MenuTab menuAxisZ =  { NULL, rowsAxisZ, sizeof(rowsAxisZ)/sizeof(MenuRow),    &menuAxis };
MenuTab menuAxisX =  { NULL, rowsAxisX, sizeof(rowsAxisX)/sizeof(MenuRow),    &menuAxis };
MenuTab menuAxisA1 = { NULL, rowsAxisA1, sizeof(rowsAxisA1)/sizeof(MenuRow),   &menuAxis };

// Backlash Config
MenuRow rowsBacklash[] = {
  { "bZ",  { &z.backlash,   TYPE_LONG_DEC,  0, 0, 10000, false } },
  { "bX",  { &x.backlash,   TYPE_LONG_DEC,  0, 0, 10000, false } },
  { "bC",  { &a1.backlash,  TYPE_LONG_DEC,  0, 0, 10000, false } }
};
MenuTab menuBacklash = { NULL, rowsBacklash, sizeof(rowsBacklash)/sizeof(MenuRow), &menuAxis };

// Spindle Config
MenuRow rowsSpindle[] = {
  { "NAT PPR",   { &spindleSettings.nativePpr,  TYPE_INT,  1, 1, 10000, false } },
  { "ENK PER",   { &spindleSettings.encGear,    TYPE_INT,  1, 1, 1000, false } },
  { "SHP PER",   { &spindleSettings.spinGear,   TYPE_INT,  1, 1, 1000, false } },
  { "LYFT",      { &spindleSettings.backlash,   TYPE_INT,  1, 0, 1000, false } },
  { "FILTR ns",  { &spindleSettings.filter,     TYPE_INT,  1, 0, 1023, false } },
  { "INV NAPR",  { &spindleSettings.invert,     TYPE_BOOL, 1, 0, 1, false } }
};

MenuTab menuSpindle = { NULL, rowsSpindle, sizeof(rowsSpindle)/sizeof(MenuRow),  &menuEncoder };

// Pulse 1 Config
MenuRow rowsPulse1[] = {
  { "AKTIV",     { &pulse1.active,     TYPE_BOOL,        1, 0, 1, false } },
  { "OS",        { &pulse1.axisIndex,  TYPE_SELECT_AXIS, 1, 0, 2, false } },
  { "IMPLS",     { &pulse1.ppr,        TYPE_INT,         1, 1, 10000, false } },
  { "INV",       { &pulse1.invert,     TYPE_BOOL,        1, 0, 1, false } },
  { "FILTR us",  { &pulse1.filter,     TYPE_INT,         1, 0, 1023, false } }
};
MenuTab menuPulse1 = { NULL, rowsPulse1, sizeof(rowsPulse1)/sizeof(MenuRow),   &menuEncoder };

// Pulse 2 Config
MenuRow rowsPulse2[] = {
  { "Active",       { &pulse2.active,     TYPE_BOOL,        1, 0, 1, false } },
  { "Axis",         { &pulse2.axisIndex,  TYPE_SELECT_AXIS, 1, 0, 2, false } },
  { "Pulses",       { &pulse2.ppr,        TYPE_INT,         1, 1, 10000, false } },
  { "Invert",       { &pulse2.invert,     TYPE_BOOL,        1, 0, 1, false } },
  { "Filter us",    { &pulse2.filter,     TYPE_INT,         1, 0, 1023, false } }
};
MenuTab menuPulse2 = { NULL, rowsPulse2, sizeof(rowsPulse2)/sizeof(MenuRow),   &menuEncoder };

// Joystick Config
MenuRow rowsJoystick[] = {
  { "Active",       { &joystickActive,     TYPE_NA,     1, 0, 1, true } },
  { "Fast Move",    { &joystickFastMove,   TYPE_BOOL,   1, 0, 1, false } },
  // ---- FAST для Z ----
  { "Fast Speed Z",  { &joySpeedFactorFastZ,  TYPE_FLOAT, 100, 100, 500, false } },
  { "Fast Max Z",    { &fastMaxSpeedZ,        TYPE_INT,   1, 500, 20000, false } },
  // ---- FAST для X ----
  { "Fast Speed X",  { &joySpeedFactorFastX,  TYPE_FLOAT, 100, 100, 500, false } },
  { "Fast Max X",    { &fastMaxSpeedX,        TYPE_INT,   1, 500, 20000, false } }
};
MenuTab menuJoystick = { NULL, rowsJoystick, sizeof(rowsJoystick)/sizeof(MenuRow), &menuMain };

#define SCALE_ROWS(s) { \
  { "Active",     { &s.active,  TYPE_BOOL,  1,   0, 1,     false } }, \
  { "Invert",     { &s.invert,  TYPE_BOOL,  1,   0, 1,     false } }, \
  { "PPR",        { &s.ppr,     TYPE_FLOAT, 100, 1, 10000, false } }, \
  { "Filter ns",  { &s.filter,  TYPE_INT,   1,   0, 1023,  false } }  \
}

MenuRow rowsScaleZ[] = SCALE_ROWS(scaleZ);
MenuRow rowsScaleX[] = SCALE_ROWS(scaleX);
MenuTab menuScaleZ = { NULL, rowsScaleZ, sizeof(rowsScaleZ)/sizeof(MenuRow), &menuScales };
MenuTab menuScaleX = { NULL, rowsScaleX, sizeof(rowsScaleX)/sizeof(MenuRow), &menuScales };

// --- LEVEL 1 (Sub-Menus) ---
MenuRow rowsFeatures[] = {
  { "REJIMI",      { (void*)&menuMode,    TYPE_MENU_LINK, 0, 0, 0, false } },
  { "NASTROYKI",   { (void*)&menuOptions, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "TAIMERY",     { (void*)&menuTimers,  TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuFeatures = { NULL, rowsFeatures, sizeof(rowsFeatures)/sizeof(MenuRow), &menuMain };

MenuRow rowsAxis[] = {
  { "LYUFT",        { (void*)&menuBacklash, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "Z",            { (void*)&menuAxisZ,    TYPE_MENU_LINK, 0, 0, 0, false } },
  { "X",            { (void*)&menuAxisX,    TYPE_MENU_LINK, 0, 0, 0, false } },
  { "C (A1)",       { (void*)&menuAxisA1,   TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuAxis = { NULL, rowsAxis, sizeof(rowsAxis)/sizeof(MenuRow), &menuMain };

MenuRow rowsEncoder[] = {
  { "Spindle",       { (void*)&menuSpindle, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "Pulse 1",       { (void*)&menuPulse1,  TYPE_MENU_LINK, 0, 0, 0, false } },
  { "Pulse 2",       { (void*)&menuPulse2,  TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuEncoder = { NULL, rowsEncoder, sizeof(rowsEncoder)/sizeof(MenuRow), &menuMain };

MenuRow rowsScales[] = {
  { "Z Scale",      { (void*)&menuScaleZ, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "X Scale",      { (void*)&menuScaleX, TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuScales = { NULL, rowsScales, sizeof(rowsScales)/sizeof(MenuRow), &menuMain };

MenuTab menuSSID = { "SSID", NULL, 0, &menuWifi };
MenuTab menuPASS = { "Password", NULL, 0, &menuWifi };

MenuRow rowsWifi[] = {
  { "SSID",     { (void*)&menuSSID, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "Password", { (void*)&menuPASS, TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuWifi = { NULL, rowsWifi, sizeof(rowsWifi)/sizeof(MenuRow), &menuMain };

MenuRow rowsReset[] = {
  { "",       { NULL, TYPE_NONE, 0, 0, 0, true } }
};
MenuTab menuReset = { NULL, rowsReset, sizeof(rowsReset)/sizeof(MenuRow), &menuMain };

// --- LEVEL 0 (The Root Menu) ---
MenuRow rowsMain[] = {
  { "NASTROYKI",   { (void*)&menuFeatures, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "OSI",         { (void*)&menuAxis,     TYPE_MENU_LINK, 0, 0, 0, false } },
  { "ENKODERY",    { (void*)&menuEncoder,  TYPE_MENU_LINK, 0, 0, 0, false } },
  { "DJOYSTIK",    { (void*)&menuJoystick, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "DRO",         { (void*)&menuScales,   TYPE_MENU_LINK, 0, 0, 0, false } },
  { "WiFi",        { (void*)&menuWifi,     TYPE_MENU_LINK, 0, 0, 0, false } },
  { "SBROS",       { (void*)&menuReset,    TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuMain = { NULL, rowsMain, sizeof(rowsMain)/sizeof(MenuRow), NULL };
const int NUM_TABS_TOTAL = sizeof(rowsMain) / sizeof(MenuRow);

// --- DYNAMIC OVERRIDE (Must be defined last) ---
#define MAX_MENU_MODES 20
MenuRow rowsModeRAM[MAX_MENU_MODES];
MenuTab menuMode = { NULL, rowsModeRAM, 0, &menuFeatures };

//##### WIZARD MENUS #####
// --- BOLT WIZARD ---
MenuRow rowsBoltWizard[] = {
  { "TIP",       { &boltWiz.isInternal,  TYPE_WIZ_TOGGLE, 1, 0, 1, false } },
  { "NACH D",    { &boltWiz.rawDiam,     TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "CEL D",     { &boltWiz.targetDiam,  TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "DL REZ",    { &boltWiz.length,      TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "REZBA",     { &boltWiz.isLeftHand,  TYPE_WIZ_TOGGLE, 1, 0, 1, false } },
  { "SHAG",      { &boltWiz.pitch,       TYPE_WIZ_PITCH,  0, 0, 999999, false } },
  { "MAX REZ",   { &boltWiz.maxCut,      TYPE_WIZ_DIST,   1, 0, 50000, false } },
  { "START",     { NULL,                 TYPE_WIZ_CMD,    0, 0, 0, false } }
};
MenuTab menuBoltWizard = { NULL, rowsBoltWizard, sizeof(rowsBoltWizard)/sizeof(MenuRow), &menuWizard };

// --- SHAFT WIZARD ---
MenuRow rowsShaftWizard[] = {
  { "TIP",      { &shaftWiz.isInternal,   TYPE_WIZ_TOGGLE, 1, 0, 1, false } },
  { "NACH D",   { &shaftWiz.rawDiam,      TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "T1 D",     { &shaftWiz.target1Diam,  TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "T2 D",     { &shaftWiz.target2Diam,  TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "DL1",      { &shaftWiz.length1,      TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "DL2",      { &shaftWiz.length2,      TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "MAX REZ",  { &shaftWiz.maxCut,       TYPE_WIZ_DIST,   1, 0, 50000, false } },
  { "START",    { NULL,                   TYPE_WIZ_CMD,    0, 0, 0, false } }
};
MenuTab menuShaftWizard = { NULL, rowsShaftWizard, sizeof(rowsShaftWizard)/sizeof(MenuRow), &menuWizard };

// --- CONE WIZARD ---
MenuRow rowsConeWizard[] = {
  { "TIP",      { &coneWiz.isInternal,  TYPE_WIZ_TOGGLE,     1, 0, 1, false } },
  { "NACH D",   { &coneWiz.rawDiam,     TYPE_WIZ_DIST,       1, 0, 999999, false } },
  { "BOL D",    { &coneWiz.bigDiam,     TYPE_WIZ_DIST,       1, 0, 999999, false } },
  { "DL TOCH",  { &coneWiz.turnLength,  TYPE_WIZ_DIST,       1, 0, 999999, false } },
  { "DL KON",   { &coneWiz.coneLength,  TYPE_WIZ_DIST,       1, 0, 999999, false } },
  { "KON",      { &coneWiz.ratioIndex,  TYPE_WIZ_CONE_RATIO, 1, 0, 0, false } },
  { "MAX REZ",  { &coneWiz.maxCut,      TYPE_WIZ_DIST,       1, 0, 50000, false } },
  { "START",    { NULL,                 TYPE_WIZ_CMD,        0, 0, 0, false } }
};
MenuTab menuConeWizard = { NULL, rowsConeWizard, sizeof(rowsConeWizard)/sizeof(MenuRow), &menuWizard };

// --- BALL WIZARD ---
MenuRow rowsBallWizard[] = {
  { "NACH D",  { &ballWiz.rawDiam,   TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "SHAR D",  { &ballWiz.ballDiam,  TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "NOZH D",  { &ballWiz.stemDiam,  TYPE_WIZ_DIST,   1, 0, 999999, false } },
  { "WID",     { &ballWiz.toolWidth, TYPE_WIZ_TOGGLE, 1, 0, 0, false } },
  { "MAX REZ", { &ballWiz.maxCut,    TYPE_WIZ_DIST,   1, 0, 50000, false } },
  { "START",   { NULL,               TYPE_WIZ_CMD,    0, 0, 0, false } }
};
MenuTab menuBallWizard = { NULL, rowsBallWizard, sizeof(rowsBallWizard)/sizeof(MenuRow), &menuWizard };

// --- WIZARD MASTER TAB LIST ---
MenuRow rowsWizard[] = {
  { "BOLT",    { (void*)&menuBoltWizard,  TYPE_MENU_LINK, 0, 0, 0, false } },
  { "VAL",     { (void*)&menuShaftWizard, TYPE_MENU_LINK, 0, 0, 0, false } },
  { "KONUS",   { (void*)&menuConeWizard,  TYPE_MENU_LINK, 0, 0, 0, false } },
  { "SHAR",    { (void*)&menuBallWizard,  TYPE_MENU_LINK, 0, 0, 0, false } }
};
MenuTab menuWizard = { NULL, rowsWizard, sizeof(rowsWizard)/sizeof(MenuRow), NULL };

const int NUM_WIZ_TABS = sizeof(rowsWizard) / sizeof(MenuRow);

//##### SUMMARY SCREEN #####
// --- Seummary Screen Helper Function ---
void printAxisSummaryLine(int line, Axis* a, byte leftIcon, byte rightIcon) {
  if (a->disabled) return; // Skip if axis is disabled

  lcd.setCursor(0, line);
  lcd.print(a->name);
  lcd.write(leftIcon);
  a->leftStop == LONG_MAX ? lcd.print("-") : printDeciMicrons(stepsToDu(a, a->leftStop + a->originPos), prec.axis);
    
  lcd.setCursor(10, line);
  lcd.write(rightIcon);
  a->rightStop == LONG_MIN ? lcd.print("-") : printDeciMicrons(stepsToDu(a, a->rightStop + a->originPos), prec.axis);
}

void drawSummaryScreen() {
  lcd.clear();
  // Nuclear Option: If writing to Slot 7 corrupts Slot 1, handle it here.
  lcd.createChar(customCharLimUpCode, customCharLimUp);
  currentSlotBitmaps[1] = customCharLimUp;  
  printAxisSummaryLine(0, &z, customCharLimLeftCode, customCharLimRightCode);
  printAxisSummaryLine(1, &x, customCharLimUpCode, customCharLimDownCode);

  lcd.setCursor(0, 2);
  if (mode == MODE_A1 && a1.active && !a1.disabled) {
    lcd.print(NAME_A1);
    lcd.write(customCharLimUpCode);
    if (a1.rotational) {
      a1.rightStop == LONG_MIN ? lcd.print("-") : printDegrees(stepsToDu(&a1, a1.rightStop + a1.originPos));
      lcd.setCursor(10, 2);
      lcd.write(customCharLimDownCode);
      a1.leftStop == LONG_MAX ? lcd.print("-") : printDegrees(stepsToDu(&a1, a1.leftStop + a1.originPos));
    } else {
      a1.rightStop == LONG_MIN ? lcd.print("-") : printDeciMicrons(stepsToDu(&a1, a1.rightStop + a1.originPos), prec.axis);
      lcd.setCursor(10, 2);
      lcd.write(customCharLimDownCode);
      a1.leftStop == LONG_MAX ? lcd.print("-") : printDeciMicrons(stepsToDu(&a1, a1.leftStop + a1.originPos), prec.axis);
    }
  }
  
  lcd.setCursor(0, 3);
  lcd.print("b Z");
  printDeciMicrons(z.backlash, prec.axis);
 
  lcd.setCursor(10, 3);
  lcd.print("X");
  printDeciMicrons(x.backlash, prec.axis);
}

void populateModeMenu() {
  int visibleRowCounter = 0;
  for (int i = 0; i < modeCycleCount; i++) {
    int currentModeConst = modeCycleList[i];
    int masterIdx = getMasterModeIdx(currentModeConst);
    if (masterIdx == -1) continue; // Safety check

    if (allModes[masterIdx].isActive == isAlwaysActive) {
      modeEnabled[masterIdx] = true; // Force it ON internally
      continue; // Skip adding it to the menu
    }
    rowsModeRAM[visibleRowCounter].label = allModes[masterIdx].label;
    if (allModes[masterIdx].isActive()) {
      // Hardware is present: Make it a clickable Yes/No toggle
      rowsModeRAM[visibleRowCounter].col = { &modeEnabled[masterIdx], TYPE_BOOL, 1, 0, 1, false };
    } else {
      // Hardware is missing: Make it a read-only <Inact> label
      rowsModeRAM[visibleRowCounter].col = { &modeEnabled[masterIdx], TYPE_NA, 0, 0, 0, true };
      modeEnabled[masterIdx] = false; // Force it OFF internally
    }
    visibleRowCounter++;
  }
  // Update the Tab with the actual number of rows we just created
  menuMode.numRows = visibleRowCounter;
}

// Wizards
bool isWizardDiaValid(const MenuTab* pTab) {
  if (!pTab) return true;  
  if (pTab == &menuBoltWizard) {
    if (boltWiz.isInternal) {
      return (boltWiz.rawDiam <= boltWiz.targetDiam);
    } else {
      return (boltWiz.rawDiam >= boltWiz.targetDiam);
    }
  }
  if (pTab == &menuShaftWizard) {
    if (shaftWiz.isInternal) {
      return (shaftWiz.rawDiam <= shaftWiz.target1Diam && 
              shaftWiz.target1Diam <= shaftWiz.target2Diam);
    } else {
      return (shaftWiz.rawDiam >= shaftWiz.target1Diam && 
              shaftWiz.target1Diam >= shaftWiz.target2Diam);
    }
  }
  if (pTab == &menuConeWizard) {
    if (coneWiz.isInternal) {
      return (coneWiz.rawDiam <= coneWiz.bigDiam);
    } else {
      return (coneWiz.rawDiam >= coneWiz.bigDiam);
    }
  }
  if (pTab == &menuBallWizard) {
     return (ballWiz.rawDiam >= ballWiz.ballDiam && 
             ballWiz.ballDiam >= ballWiz.stemDiam);
  }
  return true;
}

bool isWizardLenValid(const MenuTab* pTab) {
  if (!pTab) return true;  
  if (pTab == &menuBoltWizard) {
    return (boltWiz.length > 0);
  }
  if (pTab == &menuShaftWizard) {
    return (shaftWiz.length1 > 0 && 
            shaftWiz.length1 >= shaftWiz.length2);
  }
  if (pTab == &menuConeWizard) {
    return (coneWiz.turnLength > 0 && 
            coneWiz.turnLength >= coneWiz.coneLength);
  }
  if (pTab == &menuBallWizard) {
    return (ballWiz.toolWidth > 0);
  }
  return true;
}

bool hasWizardRowError(const MenuTab* pTab, const MenuRow* pRow) {
  if (!isWizardMode) return false;
  const char* label = pRow->label;
  if (strstr(label, "Dia") != NULL) {
    return !isWizardDiaValid(pTab); // Ask the Diameter Engine
  }
  if (strstr(label, "Len") != NULL || strstr(label, "Wid") != NULL) {
    return !isWizardLenValid(pTab); // Ask the Length Engine
  }
  if (strcmp(label, "Pitch") == 0) {
    long pitchVal = *((long*)pRow->col.ptr);
    return (pitchVal == 0);
  }
  return false; // No error found for this row
}

bool hasWizardErrors() {
  if (!isWizardMode) return false;
  if (!x.active) return true;
  const MenuTab* pTab = currentMenu; // H5 &activeTabList[currentTab];
  
  // --- BALL WIZARD SPECIFIC CHECK ---
  if (pTab == &menuBallWizard) {
    // Check if Ellipse mode is available
    int idx = getMasterModeIdx(MODE_ELLIPSE);
    // BLOCK: Cannot run without Ellipse logic
    if (idx == -1 || !modeEnabled[idx]) return true; 
  }
  return !isWizardDiaValid(pTab) || !isWizardLenValid(pTab);
}

void refreshMenuMetadata() {
  bool scalesActive     = (scaleZ.active || scaleX.active);
  bool pulsesActive     = (pulse1.active || pulse2.active);
  bool isPulse1Locked   = (a1.active || joystickActive || scaleZ.active);
  bool isPulse2Locked   = (joystickActive || scaleX.active);
  bool isJoystickLocked = (a1.active || pulsesActive || scalesActive);  
  bool isA1Locked       = (pulse1.active || joystickActive || scaleZ.active);
  bool isScaleZLocked   = (a1.active || pulse1.active || joystickActive);
  bool isScaleXLocked   = (pulse2.active || joystickActive);

  // --- LOCKOUT ENCODER MENU LINKS (ОЧИЩЕНО ОТ БЛОКИРОВОК АВТОРА) ---
  for (int i = 0; i < menuEncoder.numRows; i++) {
    const char* label = rowsEncoder[i].label;
    if (strcmp(label, "Pulse 1") == 0) {
      if (!z.active) rowsEncoder[i].col.type = TYPE_NA;
      else rowsEncoder[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsEncoder[i].col.readOnly = (rowsEncoder[i].col.type != TYPE_MENU_LINK);
    } else if (strcmp(label, "Pulse 2") == 0) {
      if (!x.active) rowsEncoder[i].col.type = TYPE_NA;
      else rowsEncoder[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsEncoder[i].col.readOnly = (rowsEncoder[i].col.type != TYPE_MENU_LINK);
    }
  }
  
  // --- LOCKOUT SCALE MENU LINKS (ОЧИЩЕНО) ---
  for (int i = 0; i < menuScales.numRows; i++) {
    const char* label = rowsScales[i].label;
    if (strcmp(label, "Z Scale") == 0) {
      if (!z.active) rowsScales[i].col.type = TYPE_NA;
      else rowsScales[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsScales[i].col.readOnly = (rowsScales[i].col.type != TYPE_MENU_LINK);
    } else if (strcmp(label, "X Scale") == 0) {
      if (!x.active) rowsScales[i].col.type = TYPE_NA;
      else rowsScales[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsScales[i].col.readOnly = (rowsScales[i].col.type != TYPE_MENU_LINK);
    }
  }
  
  // --- LOCKOUT C (A1) AXIS (ОЧИЩЕНО) ---
  for (int i = 0; i < menuAxis.numRows; i++) {
    const char* label = rowsAxis[i].label;
    if (strstr(rowsAxis[i].label, "C") != NULL) {
      rowsAxis[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsAxis[i].col.readOnly = (rowsAxis[i].col.type != TYPE_MENU_LINK);
    }
  }
  
  // --- DYNAMIC BACKLASH FILTERING ---
  for (int i = 0; i < menuBacklash.numRows; i++) {
    const char* label = rowsBacklash[i].label;
    if (!z.active && strstr(rowsBacklash[i].label, "Z") != NULL) {
      rowsBacklash[i].col.type = TYPE_NA;      
    } else if (!x.active && strstr(rowsBacklash[i].label, "X") != NULL) {
      rowsBacklash[i].col.type = TYPE_NA;      
    } else if (!a1.active && strstr(rowsBacklash[i].label, "C") != NULL) {
      rowsBacklash[i].col.type = TYPE_NA;      
    } else {
      rowsBacklash[i].col.type = TYPE_LONG_DEC; 
      rowsBacklash[i].col.readOnly = (rowsBacklash[i].col.type != TYPE_LONG_DEC);
    }
  }

  // --- LOCKOUT MAIN MENU LINKS (Joystick) (ОЧИЩЕНО) ---
  for (int i = 0; i < menuMain.numRows; i++) {
    if (strstr(rowsMain[i].label, "Joy") != NULL) {
      if (!z.active || !x.active) rowsMain[i].col.type = TYPE_NA;
      else rowsMain[i].col.type = TYPE_MENU_LINK; // ВСЕГДА ДОСТУПНО!
      rowsMain[i].col.readOnly = (rowsMain[i].col.type != TYPE_MENU_LINK);
    }
  }
  // --- WIZARD HARDWARE LOCK ---
  bool wizardsPossible = x.active;
  for (int i = 0; i < NUM_WIZ_TABS; i++) {
    rowsWizard[i].col.type = wizardsPossible ? TYPE_MENU_LINK : TYPE_NA;
    rowsWizard[i].col.readOnly = !wizardsPossible;
  }  
  // --- BALL WIZARD DEPENDENCY ---
  int idxEllipse = getMasterModeIdx(MODE_ELLIPSE);
  bool ballIsPossible = (idxEllipse != -1 && modeEnabled[idxEllipse]);
  for (int i = 0; i < NUM_WIZ_TABS; i++) {
    if (strstr(rowsWizard[i].label, "Ball") != NULL) {
      if (!x.active) rowsWizard[i].col.type = TYPE_NA; // Hardware missing
      else if (!ballIsPossible) rowsWizard[i].col.type = TYPE_LOCKED; // Feature missing
      else rowsWizard[i].col.type = TYPE_MENU_LINK; // All good
      rowsWizard[i].col.readOnly = (rowsWizard[i].col.type != TYPE_MENU_LINK);
    }
  }
  // --- DYNAMIC JOYSTICK TYPE FILTERING
  for (int i = 0; i <  menuJoystick.numRows; i++) {
    if (strstr(rowsJoystick[i].label, "Type") != NULL) {
      rowsJoystick[i].col.type = isUsedESP32_Dev ? TYPE_JOY_TYPE : TYPE_NA;
      rowsJoystick[i].col.readOnly = !isUsedESP32_Dev;
    }
  }  
  // --- DYNAMIC PULSE AXIS SELECT FILTERING ---
  int maxAxisIndex = a1.active ? 2 : 1;
  rowsPulse1[1].col.maxVal = maxAxisIndex;
  rowsPulse2[1].col.maxVal = maxAxisIndex;
  if (!a1.active) {
    if (pulse1.axisIndex > 1) pulse1.axisIndex = 0;
    if (pulse2.axisIndex > 1) pulse2.axisIndex = 0;
  }
}

int printFormatedCellValue(const MenuCell* cell, const MenuRow* pRow, const MenuTab* pTab) {
  if (cell->type == TYPE_NONE) return 0; // Should be hidden anyway

  bool isSelected = (pRow == &pTab->rows[currentRow]);
  int count = 0;

  switch (cell->type) {
    case TYPE_NA: {
      const char* label = pRow->label;
      if (pTab == &menuEncoder) {
        if (strcmp(label, "Pulse 1") == 0) count += lcd.print("No Z");
        else if (strcmp(label, "Pulse 2") == 0) count += lcd.print("No X");
      } else if (pTab == &menuScales) {
        if (strcmp(label, "Z Scale") == 0) count += lcd.print("No Z");
        else if (strcmp(label, "X Scale") == 0) count += lcd.print("No X");
      } else if (pTab == &menuMain && strstr(label, "Joy") != NULL) {
        if (!z.active) count += lcd.print("No Z");
        else if (!x.active) count += lcd.print("No X");
      } else if (pTab == &menuJoystick && !isUsedESP32_Dev && 
                  strcmp(pRow->label, "Type") == 0) {
        count += lcd.print("Swtch"); // Force display name
      } else if (pTab == &menuWizard) {
        count += lcd.print("No X");
      } else {
        count += lcd.print("Inact");
      }
      break;
    }
    case TYPE_LOCKED: {
      const char* label = pRow->label;
      if (pTab == &menuEncoder) {
        if (scaleZ.active) count += lcd.print("Lckd DROZ"); 
        else if (scaleX.active) count += lcd.print("Lckd DROX");
        else if (joystickActive) count += lcd.print("Lckd Joy");
      } else if (pTab == &menuScales) {
        if (pulse1.active) count += lcd.print("Lckd MPG1");
        else if (pulse2.active) count += lcd.print("Lckd MPG2");
        else if (joystickActive) count += lcd.print("Lckd Joy");
      } else if (pTab == &menuAxis) {
        if (pulse1.active) count += lcd.print("Lckd MPG1");
        else if (scaleZ.active) count += lcd.print("Lckd DROZ");
        else if (joystickActive) count += lcd.print("Lckd Joy");
      } else if (pTab == &menuMain && strstr(label, "Joy") != NULL) {
        if (pulse1.active) count += lcd.print("Lckd MPG1"); 
        else if (pulse2.active) count += lcd.print("Lckd MPG2");
        else if (scaleZ.active) count += lcd.print("Lckd DROZ");
        else if (scaleX.active) count += lcd.print("Lckd DROX");
      } else if (pTab == &menuWizard && strstr(label, "Ball") != NULL) {
        count += lcd.print("No ELLIP");
      } else {
        count += lcd.print("Locked");
      }
      break;
    }
    case TYPE_BOOL: {
      bool val = *((bool*)cell->ptr);
      if (isSelected) count += lcd.print("<");
      count += lcd.print(val ? "Yes" : "No");
      if (isSelected) count += lcd.print(">");
      break;
    }
    case TYPE_JOY_TYPE: {
      int val = *((int*)cell->ptr);
      if (isSelected) count += lcd.print("<");
      count += lcd.print(val == 0 ? "Poti" : "Swtch");
      if (isSelected) count += lcd.print(">");       
      break;
    }
    case TYPE_SELECT_AXIS: {
      int val = *((int*)cell->ptr);
      if (isSelected) count += lcd.print("<");
      const char* label = (val == 0) ? "Z" : (val == 1 ? "X" : "C");
      count += lcd.print(label);
      if (isSelected) count += lcd.print(">"); 
      break;
    }
    case TYPE_WIZ_TOGGLE: {
      bool val = *((bool*)cell->ptr);
      if (isSelected) count += lcd.print("<");
      if (strcmp(pRow->label, "Type") == 0) {
        count += lcd.print(val ? "VNT" : "NAR");
      } else if (strcmp(pRow->label, "NITKI") == 0) {
        count += lcd.print(val ? "LH" : "RH");
      } else if (strcmp(pRow->label, "SHIR INSTR") == 0) {
        long tWidth = *((long*)cell->ptr);
        count += printDeciMicrons(tWidth, 0);
      }
      if (isSelected) count += lcd.print(">");
      break;
    }
    case TYPE_INT: {
      long val = *((long*)cell->ptr);
      count += lcd.print(val);
      break;
    }
    case TYPE_FLOAT: { 
      float val = *((float*)cell->ptr);
      // TPI Exception
      if (measure == MEASURE_TPI && val != 0 && 
          strstr(pRow->label, "Pitch") != NULL) {
        float tpi = 254000.0 / val;
        if (abs(tpi - round(tpi)) < TPI_ROUND_EPSILON) {
          count += lcd.print((int)round(tpi));
        } else {
          count += lcd.print(tpi, 1);
        }
        count += lcd.print("tpi");
      } else if (strstr(pRow->label, "PPR") != NULL) {
        // Convert float to long decimicrons (e.g. 1.5 -> 15000) 
        count += printDeciMicrons((long)val, prec.axis);
      } else {
        int decimals = (cell->multiplier == 100) ? 2 : 0;
        count += lcd.print(val, decimals);
      }
      break;
    }
    case TYPE_LONG_DEC: { 
      long val = *((long*)cell->ptr);
      count += printDeciMicrons(val, prec.axis);
      break;
    }
    case TYPE_MM_TRAVEL: {
      long mmVal = *((long*)cell->ptr);
      if (measure != MEASURE_METRIC) {
        count += lcd.print((float)mmVal / 25.4, 2);
        count += lcd.print("\"");
      } else {
        count += lcd.print(mmVal);
      }
      break;
    } 
    case TYPE_WIZ_DIST: {           
      long val = *((long*)cell->ptr);
      count += printDeciMicrons(val, prec.axis);
      if (hasWizardRowError(pTab, pRow)) count += lcd.print("E");
      break;
    }
    case TYPE_WIZ_PITCH: {          
      long pitchVal = *((long*)cell->ptr);
      if (measure == MEASURE_TPI && pitchVal != 0) {
        float tpi = 254000.0 / pitchVal;
        if (abs(tpi - round(tpi)) < TPI_ROUND_EPSILON) {
          count += lcd.print((int)round(tpi));
          count += lcd.print("tpi");
        } else {
          count += lcd.print(tpi, 1);
          count += lcd.print("tpi");
        }
      }
      break;
    }
    case TYPE_WIZ_CONE_RATIO: {           
      if (optionConePreset) {
        if (coneWiz.ratioIndex < 0 || coneWiz.ratioIndex >= NUM_CONE_OPTIONS) {
          coneWiz.ratioIndex = 0;
        }
        if (isSelected) count += lcd.print("<");
        count += lcd.print(coneOptions[coneWiz.ratioIndex].label);
        if (coneWiz.ratioIndex == 0) { // CUST
          count += lcd.print(" ");
          count += printNoTrailing0(coneWiz.customRatio);
        }
        if (isSelected) count += lcd.print(">");
      } else {
        count += printNoTrailing0(coneWiz.customRatio);
      }
      break;
    }
  }
  return count;
}

int drawNumpadOverlay() {
  if (currentMenu == NULL) return 0; 
  const MenuRow* pRow = &currentMenu->rows[currentRow];
  const MenuCell* cell = &pRow->col;

  // Take over the bottom line of the LCD
  lcd.setCursor(0, DISP_ROWS - 1);
  
  int count = 0;
  long rawInt = getNumpadResult();
  long decimalVal = numpadToDeciMicrons();

  count += lcd.print("Use: ");
  // Format and Print the Live Value from the Numpad Buffer
  switch (cell->type) {
    case TYPE_INT:
    case TYPE_MM_TRAVEL: {
      if (measure != MEASURE_METRIC) {
        count += lcd.print((float)rawInt / 25.4, 2);
        count += lcd.print("\"");
      } else {
        count += lcd.print(rawInt);
      }
      break;
  }
    case TYPE_FLOAT:
    case TYPE_LONG_DEC:
    case TYPE_WIZ_DIST:
      count += printDeciMicrons(decimalVal, prec.dupr);
      break;
    case TYPE_WIZ_PITCH: {
      if (measure == MEASURE_TPI) {
        float tpi = 254000.0 / (float)rawInt;
        if (abs(tpi - round(tpi)) < TPI_ROUND_EPSILON) {
          count += lcd.print((int)round(tpi));
          count += lcd.print("tpi");
        } else {
          count += lcd.print(tpi, 1);
          count += lcd.print("tpi");
        }
      } else {
        count += printDeciMicrons(decimalVal, prec.dupr);
      }
      break;
  }
    case TYPE_WIZ_CONE_RATIO: {
      float ratioVal = numpadToConeRatio();
      count += lcd.print(ratioVal, prec.coneRatio);
      break;
    }
  }
  return count; 
}

void enterMainSettings() {
  if (isOn) { beep(); return; }

  isWizardMode = false;
  activeTabList = &menuMain; // Point to the standard settings
  activeTabCount = NUM_TABS_TOTAL;
  
  currentTab = 0; 
  currentRow = 0;
  topVisibleRow = 0;
  currentState = UI_STATE_MENU_BROWSE;
  currentMenu = activeTabList;
}

void enterWizardMenu() {
  if (isOn) { beep(); return; }

  isWizardMode = true;
  activeTabList = &menuWizard;
  activeTabCount = NUM_WIZ_TABS;
  
  currentTab = 0; 
  currentRow = 0;
  topVisibleRow = 0;
  currentState = UI_STATE_MENU_BROWSE;
  currentMenu = activeTabList;
}

// Settings Menu
void drawSettingsMenu() {
  if (currentMenu == NULL) return;

  refreshMenuMetadata();

  const MenuTab* pTab = currentMenu; 
  int maxRows = DISP_ROWS - 1; // Reserve bottom line for Footer

  int startRow = 0;
  // Header Logic
  // ONLY draw if title is NOT null
  if (pTab->title != NULL && strlen(pTab->title) > 0) { 
    lcd.setCursor(0, 0);
    lcd.print(pTab->title);
    startRow = 1; 
  } else {
    startRow = 0; // Menu starts on the very first line if no title
  }

  // --- NEW KEYBOARD OVERRIDE ---
  if (pTab == &menuSSID || pTab == &menuPASS) {
    drawVirtualKeyboard();
    return;
  }

  int maxLabelLength = 0;
  for (int i = 0; i < pTab->numRows; i++) {
    int len = strlen(pTab->rows[i].label);
    if (len > maxLabelLength) maxLabelLength = len;
  }
  const int VALUE_ALIGN_COL = 1 + maxLabelLength + 2;

  for (int i = 0; i < DISP_ROWS - 1; i++) {
    int dataIdx = topVisibleRow + i;
    int row = (pTab->title != NULL) ? i + 1 : i;
    lcd.setCursor(0, row);
    
    if (dataIdx < pTab->numRows) {
      const MenuRow* pRow = &pTab->rows[dataIdx];
      const MenuCell* cell = &pRow->col;
      int charCount = 0;
      charCount += lcd.print(dataIdx == currentRow ? ">" : " ");
      charCount += lcd.print(pRow->label);

    if (cell->type == TYPE_NA || cell->type == TYPE_LOCKED) {
        bool isMenuLink = (pTab == &menuMain ||
                           pTab == &menuEncoder ||
                           pTab == &menuScales);
        if (isMenuLink) {
          while (charCount < 10) charCount += lcd.print(" ");  
        } else { // Standard setting row: Print colon and align
          charCount += lcd.print(" "); 
          while (charCount < VALUE_ALIGN_COL) charCount += lcd.print(" ");
        }
        charCount += printFormatedCellValue(cell, pRow, pTab);
      } else if (cell->type != TYPE_WIZ_CMD && 
                 cell->type != TYPE_MENU_LINK && 
                 cell->type != TYPE_NONE) {
        charCount += lcd.print(": ");     
        while (charCount < VALUE_ALIGN_COL) charCount += lcd.print(" ");
        charCount += printFormatedCellValue(cell, pRow, pTab);
      }
      printLcdSpaces(charCount);
    } else {
      printLcdSpaces(0); // Clear unused lines
    }
  }
  lcd.setCursor(0, DISP_ROWS - 1);
  int charCount = 0;

  if (currentState == UI_STATE_MENU_EDIT) {
    charCount += drawNumpadOverlay();
    if (isWizardMode && hasWizardErrors()) {
      bool validDia = isWizardDiaValid(currentMenu);
      bool validLen = isWizardLenValid(currentMenu);      
      if (!validDia) charCount += lcd.print(" ERR Dia");     
      if (!validLen) charCount += lcd.print(" ERR Len");
      if (pTab == &menuBallWizard) {
        int idx = getMasterModeIdx(MODE_ELLIPSE);
        if (idx == -1 || !modeEnabled[idx]) {
          charCount += lcd.print(" NO ELLIP");
        }
      }
    }
  } else {
    charCount += lcd.write(customCharLimLeftCode);
    charCount += lcd.write(customCharLimUpDownCode);
    charCount += lcd.write(customCharLimRightCode);    
    charCount += lcd.print(" ON=Edit OFF=Back");
  }
  printLcdSpaces(charCount);
}

void handleSettingsMenuKey(int event) {
  int keyCode = event & 0x7F;
  bool isPress = bitRead(event, 7) == 1;
  if (!isPress) return;

  const MenuTab* pTab = currentMenu;
  const MenuRow* pRow = &pTab->rows[currentRow];
  const MenuCell* pCell = &pRow->col;

  if (pTab == &menuSSID || pTab == &menuPASS) {
    handleKeyboardInput(keyCode);
    return;
  }

  if (currentState == UI_STATE_MENU_BROWSE) {
    switch (keyCode) {
      case B_UP: {
        if (currentRow > 0) currentRow--;
        else { // Wrap to bottom
          currentRow = currentMenu->numRows - 1;
          topVisibleRow = max(0, currentMenu->numRows - (DISP_ROWS -1));
        }
        if (currentRow < topVisibleRow) topVisibleRow = currentRow;
        break;
      }
      case B_DOWN: {
        if (currentRow < currentMenu->numRows - 1) currentRow++;
        else { // Wrap to top
          currentRow = 0; 
          topVisibleRow = 0;
        }
        if (currentRow >= topVisibleRow + (DISP_ROWS - 1)) {
          topVisibleRow = currentRow - (DISP_ROWS - 2);
        }
        break;
      }
      case B_LEFT:
      case B_RIGHT: {
        bool valueChanged = false;
        if (pCell->type == TYPE_WIZ_CONE_RATIO && optionConePreset) {
          if (keyCode == B_RIGHT) { // Right
            coneWiz.ratioIndex++;
            if (coneWiz.ratioIndex >= NUM_CONE_OPTIONS) coneWiz.ratioIndex = 0;
          } else { // Left
            coneWiz.ratioIndex--;
            if (coneWiz.ratioIndex < 0) coneWiz.ratioIndex = NUM_CONE_OPTIONS - 1;
          }
          // If we just landed on a Preset, update the actual ratio value automatically
          if (coneWiz.ratioIndex != 0) { // Preset
            coneRatio = coneOptions[coneWiz.ratioIndex].ratio;
            // --- SYNC PREVIEW ---
            coneRatioPreview = coneRatio;
          } else { // CUST
            coneRatio = coneWiz.customRatio;
            // --- SYNC PREVIEW ---
            coneRatioPreview = coneRatio;
          }
          valueChanged = true;  
        } else if (pCell->type == TYPE_BOOL || 
                   pCell->type == TYPE_WIZ_TOGGLE || 
                   pCell->type == TYPE_JOY_TYPE ||
                   pCell->type == TYPE_SELECT_AXIS) {
          if (pCell->type == TYPE_WIZ_TOGGLE) {
            if (strcmp(pRow->label, "Tool Wid") == 0) {
              long* val = (long*)pCell->ptr;
              if (keyCode == B_RIGHT) {
                *val += 10000; // Add 1mm
                if (*val > 50000) *val = 20000; // Wrap 5->2
              } else {
                *val -= 10000; // Sub 1mm
                if (*val < 20000) *val = 50000; // Wrap 2->5
              }
            } else {
              *((bool*)pCell->ptr) = !(*((bool*)pCell->ptr));
            }
            valueChanged = true;
          } else if (pCell->type == TYPE_BOOL) { 
            *((bool*)pCell->ptr) = !(*((bool*)pCell->ptr));
            bool newVal = *((bool*)pCell->ptr);

  
            valueChanged = true;
            // --- LIVE HARDWARE SYNC ---
            if (newVal == true) { 
              if (pCell->ptr == &pulse1.active || 
			            pCell->ptr == &pulse2.active) {
                initHandwheel(); 
              } //else if (pCell->ptr == &joystickActive) {
                //initJoystick();
              //} 
              //else if (pCell->ptr == &scaleZ.active || 
			                 //  pCell->ptr == &scaleX.active) {
                //initDRO(); 
             // }
            } else {
              if (pCell->ptr == &pulse1.active) detachInterrupt(digitalPinToInterrupt(A12));
              if (pCell->ptr == &pulse2.active) detachInterrupt(digitalPinToInterrupt(A22));
              // Joysticks must be powered down safely
              if (pCell->ptr == &joystickActive) initJoystick();
            }
          } else if (pCell->type == TYPE_JOY_TYPE){ // Toggle Int (0/1) for Poti/Switch
            int* val = (int*)pCell->ptr;
            if (!isUsedESP32_Dev) *val = 1;
            else *val = (*val == 0) ? 1 : 0;
            valueChanged = true;             
            initJoystick();
          } else if (pCell->type == TYPE_SELECT_AXIS) {
            int* val = (int*)pCell->ptr;
            if (keyCode == B_RIGHT) {
              *val += 1;
              // Use the DYNAMIC maxVal we set in refreshMenuMetadata!
              if (*val > pCell->maxVal) *val = 0; 
            } else { // B_LEFT
              *val -= 1;
              if (*val < 0) *val = pCell->maxVal;
            }
            valueChanged = true; 
          }
        }
        if (valueChanged) { // Post-Toggle Actions
          // Special logic: If we change optionFixedDecimals, update the struct          
          if (pCell->ptr == &optionFixedDecimals) updatePrecisionSettings();
          if (!isWizardMode) saveIfChanged(); 
          beep();
        }
        break; 
      }             
      case B_ON: {        
        const MenuTab* pTab = currentMenu;
        if (pCell->type == TYPE_MENU_LINK) {
          if (pCell->ptr == &menuReset) {
            currentState = UI_STATE_RESET;
            return; 
          }          
          if (pCell->ptr == &menuWifi) {
            vKbdSSID_Buf = wifiSSID;
            vKbdPass_Buf = wifiPassword;
            currentMenu = &menuWifi;
          }
          if (pCell->ptr == &menuMode) populateModeMenu();
          currentMenu = (const MenuTab*)pCell->ptr;
          currentRow = 0; 
          topVisibleRow = 0;
          return;
        } 
        if (isWizardMode && pCell->type == TYPE_WIZ_CMD) {
          if (hasWizardErrors()) { beep(); return; } 

          if (currentMenu == &menuBoltWizard) {
            setModeFromTask(MODE_BOLT_WIZ);
            boltWiz.phase = 0;
          } else if (currentMenu == &menuShaftWizard) {
            setModeFromTask(MODE_SHAFT_WIZ);
            shaftWiz.phase = 0;
          } else if (currentMenu == &menuConeWizard) {
            setModeFromTask(MODE_CONE_WIZ);
            coneWiz.phase = 0;
          } else if (currentMenu == &menuBallWizard) {
            setModeFromTask(MODE_BALL_WIZ);
            ballWiz.phase = 0;
          }
          // Exit Menu to Main Screen
          currentState = UI_STATE_NORMAL;
          isWizardMode = false;
          justExitedMenu = true;
          currentMenu = &menuMain; // Go back to root
          currentRow = 0;
          topVisibleRow = 0;
          inNumpad = false; 
          resetNumpad();
          lcd.clear();
          lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL;
          return;
        }
        if (pCell->type == TYPE_WIZ_CONE_RATIO) {
          // Only enter Numpad if (Preset mode is ON AND CUST is selected)
          // OR if Preset mode is OFF entirely.
          if ((optionConePreset && coneWiz.ratioIndex == 0) || !optionConePreset) {
            currentState = UI_STATE_MENU_EDIT;
            resetNumpad();
            // Pre-load the current custom value
            editValueInt = (long)coneWiz.customRatio / prec.coneDivisor;
          } else {
            // We are on a standard preset (MT2, etc.), ON does nothing.
            beep();
          }
          return;
        }
        if (!pCell->readOnly && 
            pCell->type != TYPE_NA &&  
            pCell->type != TYPE_NONE) {
          // Boolean types are already handled by L/R, but let's allow ON to toggle too
          if (pCell->type == TYPE_BOOL || 
              pCell->type == TYPE_JOY_TYPE || 
              pCell->type == TYPE_WIZ_TOGGLE) {
            beep(); // Use L/R for toggles
          } else {  // It's an Integer or Float: Open Numpad
            currentState = UI_STATE_MENU_EDIT;
            resetNumpad();
            if (pCell->type == TYPE_INT) {
              editValueInt = *((long*)pCell->ptr);
            } else if (pCell->type == TYPE_FLOAT || 
                      pCell->type == TYPE_LONG_DEC || 
                      pCell->type == TYPE_WIZ_PITCH) {
              editValueInt = (long)(*((float*)pCell->ptr));
              //editValueInt = 0;
            } else if (pCell->type == TYPE_MM_TRAVEL) {
              long storedMm = *((long*)pCell->ptr);
              // If Imperial, load Inches. If Metric, load MM.
              if (measure == MEASURE_METRIC) editValueInt = storedMm;
              else editValueInt = (long)((float)storedMm / 25.4);
            } else if (pCell->type == TYPE_WIZ_DIST) { // Wizards use Decimicrons
              // If the wizard logic stores data in decimicrons, we need to convert for display/edit
              long storedDu = *((long*)pCell->ptr);
              editValueInt = 0; 
            }
          }
        }
        break;
      }
      case B_OFF: {
        if (currentMenu->parent != NULL) {
          currentMenu = currentMenu->parent;
          currentRow = 0; 
          topVisibleRow = 0;
        } else {
          resetMillis = millis();
          currentState = UI_STATE_NORMAL;
          isWizardMode = false;
          justExitedMenu = true;
          currentMenu = &menuMain; // Go back to root
          currentRow = 0;
          topVisibleRow = 0;
          inNumpad = false; 
          resetNumpad();
          lcd.clear();
          lcdHashLine0 = lcdHashLine1 = lcdHashLine2 = lcdHashLine3 = LCD_HASH_INITIAL;
        }
        break;
      }
    }
  } else if (currentState == UI_STATE_MENU_EDIT) {
    // Route digits to numpad
    if (handleDigitEntry(keyCode, isPress)) return;

    switch (keyCode) {
      case B_ON: {// Save the value 
        long rawInt = getNumpadResult();         // For PPR, Gears, Speeds
        long decimalVal = numpadToDeciMicrons(); // For Pitch, Backlash, Travel, Ratio
        
        if (pCell->type == TYPE_INT) { // PPR or Gears
          if (rawInt < pCell->minVal) rawInt = pCell->minVal;
          if (rawInt > pCell->maxVal) rawInt = pCell->maxVal;
          *((long*)pCell->ptr) = rawInt;
        } else if (pCell->type == TYPE_FLOAT) {
          // For Backlash/Pitch, we use the decimal converter (0.45 -> 4500)
          if (decimalVal > 0) *((float*)pCell->ptr) = (float)decimalVal;
        } else if (pCell->type == TYPE_LONG_DEC) { // Backlash:
          if (decimalVal >= 0) *((long*)pCell->ptr) = decimalVal;
        } else if (pCell->type == TYPE_MM_TRAVEL) {
          // Handle Max Travel with Imperial conversion if needed
          if (measure == MEASURE_METRIC) *((long*)pCell->ptr) = rawInt;
          else *((long*)pCell->ptr) = (long)(rawInt * 25.4);
        } else if (pCell->type == TYPE_WIZ_DIST) {
          if (decimalVal >= 0) *((long*)pCell->ptr) = decimalVal;
        } else if (pCell->type == TYPE_WIZ_PITCH) {
          if (measure == MEASURE_TPI) { // H4 Logic: Convert TPI input directly to pitch
            if (rawInt > 0) *((long*)pCell->ptr) = (long)(254000.0 / rawInt);
          } else { // Standard metric/inch input
            if (decimalVal > 0) *((long*)pCell->ptr) = decimalVal;
          }
        } else if (pCell->type == TYPE_WIZ_CONE_RATIO) {
          float ratioVal = numpadToConeRatio();
          // Numpad always edits the CUSTOM value
          if (ratioVal > 0) coneWiz.customRatio = ratioVal;
          // If CUST is selected, it also updates the ACTIVE ratio
          if ((optionConePreset && coneWiz.ratioIndex == 0) || !optionConePreset) {
            if (ratioVal > 0) {
              coneRatio = coneWiz.customRatio;
              // --- SYNC PREVIEW ---
              coneRatioPreview = coneRatio;
            }
          }
        }
        // Post-processing
        if (!isWizardMode) {
          // Axis Updates
          Axis* changedAxis = nullptr;
          if (currentMenu == &menuAxisZ) changedAxis = &z;
          else if (currentMenu == &menuAxisX) changedAxis = &x;
          else if (currentMenu == &menuAxisA1) changedAxis = &a1;
          if (changedAxis != nullptr) {
            recalculateMotorSteps(changedAxis);
            recalculateEstopSteps(changedAxis);
            calculateBacklashSteps(changedAxis);
          }
          // Spindle      
          if (currentMenu == &menuSpindle) recalculateSpindlePPR();
          if (pCell->ptr == &optionFixedDecimals) updatePrecisionSettings();
          // CRITICAL: Save to Flash immediately
          saveIfChanged();
        }
        beep();
        currentState = UI_STATE_MENU_BROWSE;
        resetNumpad();
        return;
      }
      case B_OFF: { // Cancel the edit
        currentState = UI_STATE_MENU_BROWSE; // SWITCH STATE BACK
        resetNumpad();
        break; 
      }
    }
  }
}

//##### VIRTUAL KEYBOARD #####
void drawVirtualKeyboard() {
  const MenuTab* pTab = currentMenu;

  lcd.setCursor(0, 0);
  lcd.print(currentMenu == &menuSSID ? "S:" : "P:");

  if (currentMenu == &menuSSID) wifiBuffer = vKbdSSID_Buf;
  else if (currentMenu == &menuPASS) wifiBuffer = vKbdPass_Buf;
  
  // Show the last part of the string if it's long
  String out = wifiBuffer;
  if (out.length() > 17) out = out.substring(out.length() - 17);
  lcd.print(out);
  lcd.write(0xFF); //0xDB, 0xA5
  int remaining = 17 - out.length();
  for (int i = 0; i < remaining; i++) lcd.write(' ');

  // Line 1 & 2: The Grid with Brackets [ ]
  for (int r = 0; r < 2; r++) {
    lcd.setCursor(0, r + 1);
    // Print prefix (a, A, or #) only on the first line of the set
    if (r == 0) lcd.print(kbSet == 0 ? "a " : (kbSet == 1 ? "A " : "# "));
    else lcd.print("  "); 

    // Print characters with [brackets] around the selection
    for (int c = 0; c < 12; c++) {
      if (r == kbRow && c == kbCursor) {
        lcd.print("[");
        lcd.print(charSets[kbSet][r][c]);
        lcd.print("]");
      } else {
        if (r == kbRow && (c == kbCursor + 1)) {
          // Skip space because the ']' handled it
        } else if (r == kbRow && (c == kbCursor - 1)) {
          // Skip space because the '[' handled it
        } else {
          lcd.print(charSets[kbSet][r][c]);
        }
      }
    }
    lcd.print("   "); // Clear end of line
  }

  // Footer
  lcd.setCursor(0, 3);
  lcd.print("ON=Sel Set=Sv OFF=Bk"); 

  // Hardware Cursor
  lcd.setCursor(kbCursor + 2, kbRow + 1);
}

void handleKeyboardInput(int keyCode) {
  const MenuTab* pTab = currentMenu;
  String* activeBuf; 
  if (currentMenu == &menuSSID) activeBuf = &vKbdSSID_Buf;
  else if (currentMenu == &menuPASS) activeBuf = &vKbdPass_Buf;
  else return;
  
  switch (keyCode) {
    case B_0: *activeBuf += "0"; break;
    case B_1: *activeBuf += "1"; break;
    case B_2: *activeBuf += "2"; break;
    case B_3: *activeBuf += "3"; break;
    case B_4: *activeBuf += "4"; break;
    case B_5: *activeBuf += "5"; break;
    case B_6: *activeBuf += "6"; break;
    case B_7: *activeBuf += "7"; break;
    case B_8: *activeBuf += "8"; break;
    case B_9: *activeBuf += "9"; break;
    case B_UP:    kbRow = 0; break;
    case B_DOWN:  kbRow = 1; break;
    case B_LEFT:  if (kbCursor > 0) kbCursor--; break;
    case B_RIGHT: if (kbCursor < 13) kbCursor++; break;
    case B_ON:    // SELECT CHARACTER
      *activeBuf += charSets[kbSet][kbRow][kbCursor];
      break;
    case B_REVERSE: kbSet = (kbSet + 1) % 3; break;
    case B_BACKSPACE:  // BACKSPACE (<<)
      if (activeBuf->length() > 0) activeBuf->remove(activeBuf->length() - 1);
      break;
    case B_SETTINGS: // SAVE AND EXIT
      if (currentMenu == &menuSSID) wifiSSID  = vKbdSSID_Buf;
      else if (currentMenu == &menuPASS) wifiPassword  = vKbdPass_Buf;
      saveIfChanged();   // Save to NVS/LittleFS
      beep();
      currentMenu = currentMenu->parent; // Go back to menuWifi
      break;         
    case B_OFF: // EXIT
      vKbdSSID_Buf = wifiSSID;
      vKbdPass_Buf = wifiPassword;
      currentMenu = currentMenu->parent; // Go back to menuWifi
      break;
  }
  lcdHashLine0 = LCD_HASH_INITIAL; // Force Redraw
}

//##### FACTORY RESET #####
void drawResetConfirm() {
  lcd.setCursor(0, 0);
  lcd.print("!! FACTORY RESET !!");
  
  lcd.setCursor(0, 1);
  lcd.print("Erase all settings?");
  
  lcd.setCursor(0, 2);
  lcd.print("Confirm action:");
  
  lcd.setCursor(0, 3);
  lcd.print("ON=YES OFF=NO");
}

void handleResetConfirmKey(int event) {
  int keyCode = event;
  bitWrite(keyCode, 7, 0);
  bool isPress = bitRead(event, 7) == 1;
  if (!isPress) return;

  switch (keyCode) {
    case B_ON: // EXECUTE RESET
      lcd.setCursor(0, 1);
      lcd.print("Resetting...");
      forceFactoryReset(); // Wipes and rewrites defaults
      beep(); delay(100); beep();
      delay(500);
      ESP.restart();
      break;
    case B_OFF: // CANCEL - Go back to Settings Menu
      resetMillis = millis();
      currentState = UI_STATE_MENU_BROWSE;
      justExitedMenu = true;
      break;
    // Ignore other keys
  }
}


//##### MENUS_LCD.CPP #####