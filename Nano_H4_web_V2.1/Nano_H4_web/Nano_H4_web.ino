


// https://github.com/kachurovskiy/nanoels

// Check included CHANGELOG.txt
#include <hd44780.h>
#include "config_setup.h"
#include "config_hardware.h"
#include "types.h"

// СИСТЕМНО-БЕЗОПАСНАЯ ЗАГЛУШКА SERIAL (РАЗГОН ЭКРАНА)
// ========================================================
#include <Arduino.h>

/*class DummySerial : public Stream {
public:
    void begin(...) {}
    void flush() override {}
    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    operator bool() { return true; }
};

#undef Serial // На всякий случай сбрасываем старые системные дефайны
#define Serial DummySerialInstance
static DummySerial DummySerialInstance;
// ========================================================*/

#include "globals.h"
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>
#include <math.h>
#include "gcode.h"
#include "wizards.h"
#include "motion.h"
#include "settings.h"
#include "interface_LCD.h"
#include "LiquidCrystal_I2C_pt.h"
#include "menus_LCD.h"
#include "joystick.h"
#include "DRO_scales.h"
#include <Adafruit_TCA8418.h> // Required for the type definition
#include <Ticker.h>           // Required for Ticker type
#include "driver/pulse_cnt.h"
#include <FS.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h> // install via Libraries as "WebSockets"
#include "interface_web.h"
#include "indexhtml.h"
 #include <Ticker.h>
Ticker asyncTicker;
#include <Arduino.h>
// ---- ОПРЕДЕЛЕНИЯ ДЛЯ РАСШИРИТЕЛЯ ----
#define PCF8574_ADDR 0x20
bool limitLedState[4] = {false, false, false, false};
volatile bool isAxisZ = false;
volatile bool isAxisX = false;
volatile int activeMpgChannel = 0; // 0=выкл, 1=pulse1 (Z), 2=pulse2 (X)
volatile int mpgPulseCount = 0;
// --- ЖЕСТКО ЗАДАННЫЕ ПОЛЬЗОВАТЕЛЕМ ПАРАМЕТРЫ ПО УМОЛЧАНИЮ ---
const char* DEFAULT_SSID = "";
const char* DEFAULT_PASS = "";
int remainderZ = 0;
int remainderX = 0;
String wifiSSID = "";
String savedWifiSSID = "";
String wifiPassword = "";
String savedWifiPassword = "";

bool optionWifiEnable = false;

//$$$ DISP_I2C
TwoWire I2C_keys = TwoWire(0);
#ifdef DISP_I2C
  TwoWire I2C_disp = TwoWire(1);  // Создать вторичный объект I2C
  #include <LiquidCrystal_I2C_pt.h>
  LiquidCrystal_I2C lcd(0x27, DISP_COLS, DISP_ROWS, &I2C_disp);
#else
  /*#include <LiquidCrystal.h>
  LiquidCrystal lcd(DISP_RS, DISP_EN, DISP_D0, DISP_D1, DISP_D2, DISP_D3, DISP_D4, DISP_D5, DISP_D6, DISP_D7);*/
#endif

// Жестко задаем I2C адрес микросхемы тумблеров
#define PCF_TUMBLERS_ADDR 0x20  
#define HARDWARE_MPG_A 9   // Физический пин маховика А
#define HARDWARE_MPG_B 10  // Физический пин маховика B

// --- Отображение переменных ---
long lcdHashLine0 = LCD_HASH_INITIAL;
long lcdHashLine1 = LCD_HASH_INITIAL;
long lcdHashLine2 = LCD_HASH_INITIAL;
long lcdHashLine3 = LCD_HASH_INITIAL;
bool splashScreen = true;

// --- Input / Keypad Variables ---
unsigned long keypadTimeUs = 0;

// Most buttons we only have "down" handling, holding them has no effect.
// Buttons with special "holding" logic have flags below.
// Raw input from Keypad
volatile bool keypadLeftPressed = false;
volatile bool keypadRightPressed = false;
volatile bool keypadUpPressed = false;
volatile bool keypadDownPressed = false;
volatile bool keypadGearsPressed = false;
volatile bool keypadTurnPressed = false;

// Final "Composite" State for Motor Tasks
volatile bool buttonLeftPressed = false;
volatile bool buttonRightPressed = false;
volatile bool buttonUpPressed = false;
volatile bool buttonDownPressed = false;
volatile bool buttonGearsPressed = false;
volatile bool buttonTurnPressed = false;
volatile bool rapidButtonPressed = false;
bool buttonOffPressed = false;
bool buttonOnPressed = false;

volatile bool driverAlarm = false;   // флаг аварии драйвера
bool lastDriverAlarmState = false;   // для отслеживания изменения

bool inNumpad = false;
int numpadDigits[20];
int numpadIndex = 0;
float rgiStepMm = 0.1;       // по умолчанию 0.1 мм
// --- Machine State ---
bool isOn = false;
bool nextIsOn; // isOn value that should be applied asap
bool nextIsOnFlag; // whether nextIsOn requires attention
unsigned long resetMillis = 0;
int emergencyStop = 0;
bool beepFlag = false; // allows time-critical code to ask for a beep on another core

unsigned long buttonOnPressTime = 0;

// --- Motion & Threading ---
long dupr = 0; // pitch, tenth of a micron per rotation
long savedDupr = 0; // dupr saved in Preferences
long nextDupr = dupr; // dupr value that should be applied asap
bool nextDuprFlag = false; // whether nextDupr requires attention

SemaphoreHandle_t motionMutex; // controls blocks of code where variables affecting the motion loop() are changed

int starts = 1; // number of starts in a multi-start thread
int savedStarts = 0; // starts saved in Preferences
int nextStarts = starts; // number of starts that should be used asap
bool nextStartsFlag = false; // whether nextStarts requires attention

// --- Timers ---
long timerHoldLong = TIMER_HOLD_LONG;
long savedTimerHoldLong = TIMER_HOLD_LONG;
long timerShowSummary = TIMER_SHOW_SUMMARY;
long savedTimerShowSummary = TIMER_SHOW_SUMMARY;
long timerJogDelay = TIMER_JOG_DELAY;
long savedTimerJogDelay = TIMER_JOG_DELAY;

// --- Шпиндель и энкодер ---
unsigned long saveTime = 0; // micros() of the previous Prefs write
unsigned long spindleEncTime = 0; // micros() of the previous spindle update
unsigned long spindleEncTimeDiffBulk = 0; // micros() between RPM_BULK spindle updates
unsigned long spindleEncTimeAtIndex0 = 0; // micros() when spindleEncTimeIndex was 0
int spindleEncTimeIndex = 0; // counter going between 0 and RPM_BULK - 1

long spindlePos = 0; // Spindle position
long spindlePosAvg = 0; // Spindle position accounting for encoder backlash
long savedSpindlePosAvg = 0; // spindlePosAvg saved in Preferences
long savedSpindlePos = 0; // spindlePos value saved in Preferences

int spindlePosSync = 0; // Non-zero if gearbox is on and a soft limit was removed while axis was on it
int savedSpindlePosSync = 0; // spindlePosSync saved in Preferences

long spindlePosGlobal = 0; // global spindle position that is unaffected by e.g. zeroing
long savedSpindlePosGlobal = 0; // spindlePosGlobal saved in Preferences

// --- Display Configuration ---
bool showAngle = false; // Whether to show 0-359 spindle angle on screen
bool showTacho = false; // Whether to show spindle RPM on screen
bool savedShowAngle = false; // showAngle value saved in Preferences
bool savedShowTacho = false; // showTacho value saved in Preferences
int shownRpm = 0;
unsigned long shownRpmTime = 0; // micros() when shownRpm was set

// --- Movement Settings ---
long moveStep = 0; // thousandth of a mm
long savedMoveStep = 0; // moveStep saved in Preferences

// --- Modes ---
volatile int mode = -1; // mode of operation (ELS, multi-start ELS, asynchronous)
int nextMode = 0; // mode value that should be applied asap
bool nextModeFlag = false; // whether nextMode needs attention
int savedMode = -1; // mode saved in Preferences

int measure = MEASURE_METRIC; // Whether to show distances in inches
int savedMeasure = MEASURE_METRIC; // measure value saved in Preferences

// --- Cone ---
float coneRatio = 1; // In cone mode, how much X moves for 1 step of Z
float savedConeRatio = 0; // value of coneRatio saved in Preferences
float nextConeRatio = 0; // coneRatio that should be applied asap
bool nextConeRatioFlag = false; // whether nextConeRatio requires attention

// --- Operation State (Turn, etc) ---
int turnPasses = 3; // In turn mode, how many turn passes to make
int savedTurnPasses = 0; // value of turnPasses saved in Preferences

long setupIndex = 0; // Index of automation setup step
bool auxForward = true; // True for external, false for external thread
bool savedAuxForward = false; // value of auxForward saved in Preferences

long opIndex = 0; // Index of an automation operation
bool opIndexAdvanceFlag = false; // Whether user requested to move to the next pass
long opSubIndex = 0; // Sub-index of an automation operation
int opDuprSign = 1; // 1 if dupr was positive when operation started, -1 if negative
long opDupr = 0; // dupr that the multi-pass operation started with
bool grindDirectionForward = true; // true = R->L, false = L->R

void fastKeypadTask(void *pvParameters); 

// --- Options Flags ---
bool optionConePreset = false;
bool savedOptionConePreset = false;
bool optionConeAuto = false;
bool savedOptionConeAuto = false;
bool optionThreadTaper = false;
bool savedOptionThreadTaper = false;
bool optionThreadMulti = false;
bool savedOptionThreadMulti = false;
bool optionGrindTaper = false;
bool savedOptionGrindTaper = false;
bool optionShapeTaper = false;
bool savedOptionShapeTaper = false;
bool optionHoldZXEnable = false;
bool savedOptionHoldZXEnable = false;
bool optionHoldBAHome = false;
bool savedOptionHoldBAHome = false;
bool optionMessages = false;
bool savedOptionMessages = false;
bool optionDynamicIcons = false;
bool savedOptionDynamicIcons = false;
bool optionStepIcon = false;
bool savedOptionStepIcon = false;
bool optionFixedDecimals = false;
bool savedOptionFixedDecimals = false;
bool optionWizards = false;
bool savedOptionWizards = false;
bool optionAutoCut = false;
bool savedOptionAutoCut = false;

unsigned long summaryScreenEndTime = 0;
bool justExitedMenu = false;

// Machine Status
UiSystemState currentState = UI_STATE_NORMAL;
UiSystemState previousState = UI_STATE_NORMAL;
HomingState currentHomingState = HOME_IDLE;

// Spindle Initialization
SpindleData spindleSettings;
pcnt_unit_handle_t spindle_pcnt_unit = NULL;

// Handwheel Objects
Handwheel pulse1;
Handwheel pulse2;
volatile long pulse1Delta = 0;
volatile long pulse2Delta = 0;  


// --- DRO Scale Objects ---
DROScale scaleZ = { .unit = NULL }; 
DROScale scaleX = { .unit = NULL };

// --- Joystick Objects ---
#ifdef ESP32_Dev
  bool isUsedESP32_Dev = true;
#else
  bool isUsedESP32_Dev = false;
#endif
bool joystickActive = true; // false=отключено, true=включено 
bool savedJoystickActive = false;
int joystickType = 1; // 0=Poti, 1=Switch 
int savedJoystickType = 1;
bool joystickFastMove = true; // false=disabled, true=enabled 
bool savedJoystickFastMove = false;
//Отслеживание состояния кнопки
unsigned long joyBtnPressTime = 0;   // Когда была впервые нажата кнопка?
bool joyBtnIsPressed = false;        // Кнопка в данный момент удерживается нажатой?
bool joyFastMoveActive = false;      // Активна ли функция "Быстрое перемещение" (удвоитель скорости)?
// Факторы скорости
volatile float joySpeedFactorZ = 0.0;
volatile float joySpeedFactorX = 0.0;
volatile float joySpeedFactorA1 = 0.0;
volatile float joySpeedFactorFast = 2.0;
int fastMaxSpeed = 2500;          // ограничение для FAST
int savedFastMaxSpeed = 2500;

// FAST параметры для оси Z
float joySpeedFactorFastZ = 2.0;
float savedJoySpeedFactorFastZ = 2.0;
int fastMaxSpeedZ = 5000;
int savedFastMaxSpeedZ = 5000;

// FAST параметры для оси X
float joySpeedFactorFastX = 2.0;
float savedJoySpeedFactorFastX = 2.0;
int fastMaxSpeedX = 5000;
int savedFastMaxSpeedX = 5000;

volatile bool limitZMinus = false;
volatile bool limitZPlus = false;
volatile bool limitXMinus = false;
volatile bool limitXPlus = false;

// Флажки направления, специфичные для джойстика
volatile bool joystickLeftPressed = false;
volatile bool joystickRightPressed = false;
volatile bool joystickUpPressed = false;
volatile bool joystickDownPressed = false;
volatile bool joystickTurnPressed = false;
volatile bool joystickGearsPressed = false;

// Hardware Timers
hw_timer_t *async_timer = timerBegin(80);
bool timerAttached = false;

// Axis Objects
Axis z;
Axis x;
Axis a1;

// --- Настройки мастера по умолчанию ---
bool forceWizardAutoCycle = false;
long duprWizard = 1000; // Настройка подачи: 0,1 мм (1000 ед.) для тестовой установки на 1,0 мм (10000 ед.)
BoltWizardData boltWiz;
ConeWizardData coneWiz;
ShaftWizardData shaftWiz;
BallWizardData ballWiz;

//##### Вспомогательная функция шпинделя PPR #####
long SPINDLE_STEPS_INT = SPINDLE_NATIVE_PPR * SPINDLE_MULTIPLIER;
float SPINDLE_STEPS_FLOAT = SPINDLE_STEPS_INT;
long RPM_BULK = SPINDLE_STEPS_INT;

PrecisionSettings prec;

// --- DRO State Variables ---
bool dro_dia_mode = true; // X-Axis Display Mode: false = Rad, true = Diam
bool dro_inc_mode = false; // Coordinate Mode: false = Abs, true = Inc
// Offsets to store the zero point for Incremental mode
// We store these in STEPS to ensure precision
volatile long inc_offset_X = 0; 
volatile long inc_offset_Z = 0;
volatile long inc_offset_X_scale = 0; 
volatile long inc_offset_Z_scale = 0;
void IRAM_ATTR onRapidButtonChange() {
    // Читаем пин 3 (0 – нажата, 1 – отпущена)
    rapidButtonPressed = (digitalRead(3) == LOW);
}
int ellipseShape = 0; // 0=Sphere, 1=Radius
int ellipseCut = 0; // 0=Onion, 1=Full

bool simulateSpindle = false;

const char* homingMsg = "";

//##### ОПРЕДЕЛЕНИЯ ПОЛЬЗОВАТЕЛЬСКИХ ПЕРСОНАЖЕЙ #####
//--- Ссылки на растровые изображения ---
byte customCharMm[] = { 0b11010, 0b10101, 0b10101, 0b00000, 0b11010, 0b10101, 0b10101, 0b00000 };
byte customCharLimUp[] = { 0b11111, 0b00100, 0b01110, 0b10101, 0b00100, 0b00100, 0b00000, 0b00000 };
byte customCharLimDown[] = { 0b00000, 0b00100, 0b00100, 0b10101, 0b01110, 0b00100, 0b11111, 0b00000 };
byte customCharLimLeft[] = { 0b10000, 0b10010, 0b10100, 0b11111, 0b10100, 0b10010, 0b10000, 0b00000 };
byte customCharLimRight[] = { 0b00001, 0b01001, 0b00101, 0b11111, 0b00101, 0b01001, 0b00001, 0b00000 };
byte customCharLimUpDown[] = { 0b11111, 0b00100, 0b01110, 0b00000, 0b01110, 0b00100, 0b11111, 0b00000 };
byte customCharLimLeftRight[] = { 0b00000, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b00000, 0b00000 };
// --- Ellipse Icons ---
byte customCharSphereExtRight[] = { 0b11100, 0b11110, 0b11111, 0b11111, 0b11111, 0b11111, 0b11110, 0b11100 };
byte customCharSphereExtLeft[] = { 0b00111, 0b01111, 0b11111, 0b11111, 0b11111, 0b11111, 0b01111, 0b00111 };
byte customCharSphereInt[] = { 0b11111, 0b11100, 0b11000, 0b00000, 0b00000, 0b11000, 0b11100, 0b11111 };
byte customCharRadiusInt[] = { 0b11111, 0b11110, 0b11000, 0b00000, 0b00000, 0b11000, 0b11110, 0b11111 };
byte customCharRadiusExtLeft[] = { 0b00011, 0b00011, 0b00111, 0b11111, 0b11111, 0b00111, 0b00011, 0b00011 };
byte customCharRadiusExtRight[] = { 0b11000, 0b11000, 0b11100, 0b11111, 0b11111, 0b11100, 0b11000, 0b11000 };
// --- Cone Icons ---
byte customCharConeExtRight[] = { 0b11000, 0b11100, 0b11110, 0b11111, 0b11111, 0b11110, 0b11100, 0b11000 };
byte customCharConeExtLeft[] = { 0b00011, 0b00111, 0b01111, 0b11111, 0b11111, 0b01111, 0b00111, 0b00011 };
byte customCharConeIntRight[] = { 0b11111, 0b11100, 0b11000, 0b10000, 0b10000, 0b11000, 0b11100, 0b11111 };
byte customCharConeIntLeft[] = { 0b11111, 0b10011, 0b10001, 0b10000, 0b10000, 0b10001, 0b10011, 0b11111 };
// --- Mode/Wizard Icons ---
byte customCharTurnExtRight[] = { 0b10000, 0b10000, 0b11111, 0b11111, 0b11111, 0b11111, 0b10000, 0b10000 };
byte customCharTurnExtLeft[] = { 0b00001, 0b00001, 0b11111, 0b11111, 0b11111, 0b11111, 0b00001, 0b00001 };
byte customCharTurnInt[] = { 0b11111, 0b11111, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111, 0b11111 };
byte customCharShaftExt[] = { 0b10000, 0b11100, 0b11111, 0b11111, 0b11111, 0b11111, 0b11100, 0b10000 };
byte customCharBoreInt[] = { 0b11111, 0b11100, 0b10000, 0b10000, 0b10000, 0b10000, 0b11100, 0b11111 };
byte customCharThreadExt[] = { 0b10000, 0b10101, 0b11111, 0b11111, 0b11111, 0b11111, 0b11010, 0b10000 };
byte customCharThreadInt[] = { 0b11111, 0b11010, 0b10000, 0b10000, 0b10000, 0b10000, 0b10101, 0b11111 };
byte customCharCutExt[] = { 0b11101, 0b11101, 0b11111, 0b11111, 0b11111, 0b11111, 0b11101, 0b11101 };
byte customCharCutInt[] = { 0b11111, 0b11101, 0b10000, 0b10000, 0b10000, 0b10000, 0b11101, 0b11111 };
byte customCharFaceRight[] = { 0b11110, 0b11110, 0b11110, 0b11111, 0b11111, 0b11110, 0b11110, 0b11110 };
byte customCharFaceLeft[] = { 0b01111, 0b01111, 0b01111, 0b11111, 0b11111, 0b01111, 0b01111, 0b01111 };
byte customCharDrill[] = { 0b11111, 0b11111, 0b11111, 0b10000, 0b10000, 0b11111, 0b11111, 0b11111 };
// --- Step Icons ---
byte customCharStep100[] = { 0b10000, 0b10000, 0b10100, 0b10100, 0b10101, 0b10101, 0b10101, 0b00000 };
byte customCharStep010[] = { 0b00000, 0b00000, 0b00100, 0b00100, 0b00101, 0b00101, 0b00101, 0b00000 };
byte customCharStep001[] = { 0b00000, 0b00000, 0b00000, 0b00000, 0b00001, 0b00001, 0b00001, 0b00000 };

// Tracks the bitmap address currently loaded in each slot (0-7)
// Initialized to NULL so the first load always happens.
byte* currentSlotBitmaps[8] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};

void setup() {
  
  Serial.begin(115200);	

  // Это заменит настройки по умолчанию вашими сохраненными предпочтениями.
  loadSettings(); 
    z.active = true;
    x.active = true;
// Принудительно включить оси при старте (игнорируя сохранённые настройки)
z.disabled = false;
x.disabled = false;

  updatePrecisionSettings();
  refreshMenuMetadata();
// После загрузки настроек и инициализации осей
z.motorSteps = z.nativeSteps * z.axisGear / z.motorGear;
x.motorSteps = x.nativeSteps * x.axisGear / x.motorGear;
pulse1.ppr = 100;   // Установите ваше значение PPR для РГИ
pulse2.ppr = 100;

  // Инициализация основного оборудования
  initAxisMotors(); // Setup Z, X, and A1 motor pins
  initSpindle();    // Setup Spindle PCNT  
  //initHandwheel();  // Setup MPG pins (if not used by A1)
  initJoystick();   // Setup Joystick pins (if not used by MPG/A1)
  initDRO();        // Setup Scale pins (if not used by MPG/A1)
  
  // initHandwheel();  // Наш маховик закомментирован, его заменяет checkAndInitMpg() [см. выше]
  analogReadResolution(12);  // 0-4095

  // HARDWARE PIN SETUP
  pinMode(BUZZ, OUTPUT);
pinMode(3, INPUT_PULLUP);
attachInterrupt(digitalPinToInterrupt(3), onRapidButtonChange, CHANGE);

pinMode(LIMIT_Z_MINUS, INPUT_PULLUP);
pinMode(LIMIT_Z_PLUS,  INPUT_PULLUP);
pinMode(LIMIT_X_MINUS, INPUT_PULLUP);
pinMode(LIMIT_X_PLUS,  INPUT_PULLUP);

  // Установить режим запуска по умолчанию
  setModeFromLoop(mode = nextMode = MODE_NORMAL); 

  // INITIALIZE OBJECTS & LIBRARIES
  motionMutex = xSemaphoreCreateMutex();

  // Note: Your loadSettings() already populated z.screwPitch, etc.
  // Здесь мы используем эти загруженные переменные для построения осей.
  initAxis(&z, NAME_Z, z.active, z.rotational, 
            z.nativeSteps, z.motorGear, z.axisGear, z.screwPitch, 
            z.speedStart, z.speedManualMove, z.acceleration, 
            z.invertStepper, z.invertEnable, z.invertDisplay, z.needsRest, 
            z.maxTravelMm, z.backlash, Z_ENA, Z_DIR, Z_STEP);
  initAxis(&x, NAME_X, x.active, x.rotational, 
            x.nativeSteps, x.motorGear, x.axisGear, x.screwPitch, 
            x.speedStart, x.speedManualMove, x.acceleration, x.invertStepper, 
            x.invertEnable, x.invertDisplay, x.needsRest, 
            x.maxTravelMm, x.backlash, X_ENA, X_DIR, X_STEP);
  initAxis(&a1, NAME_A1, a1.active, a1.rotational, 
            a1.nativeSteps, a1.motorGear, a1.axisGear, a1.screwPitch, 
            a1.speedStart, a1.speedManualMove, a1.acceleration, 
            a1.invertStepper, a1.invertEnable, a1.invertDisplay, a1.needsRest, 
            a1.maxTravelMm, a1.backlash, A11, A12, A13);

  // Apply Initial Hardware States
  if (z.active) updateEnable(&z);
  if (x.active) updateEnable(&x);
  if (a1.active) updateEnable(&a1);



  if (LittleFS.begin(true)) gcodeProgramCount = getGcodeProgramCount();

  // ========================================================
  // ИНИЦИАЛИЗАЦИЯ ШИНЫ I2C (ПИНЫ 1 И 2)
  // ========================================================
  delay(500); // Даем дисплею время спокойно включиться по питанию

  #ifdef DISP_I2C
    // 1. Запускаем объект дисплея автора на стабильной скорости 200 кГц [см. выше]
    I2C_disp.begin(DISP_SDA, DISP_SCL, 200000); 
    //I2C_disp.setTimeOut(5); // Оптимальный таймаут против зависаний [см. выше]

    // 2. Включаем сам экран
    lcd.init();
    lcd.clear();
    lcd.backlight();
  #else
    lcd.begin(DISP_COLS, DISP_ROWS);
  #endif

  // Генерируем спецсимволы дисплея
  loadStandardCustomChars();

    if (!Wire.begin(KEYS_SDA, KEYS_SCL)) {
    
  } else if (!keypad.begin(TCA8418_DEFAULT_ADDR, &Wire)) {
    
  } else {
    Wire.setClock(100000); // Set to 100kHz for stability
    Wire.setTimeOut(10);   // Set timeout to 10ms instead of 1000ms
    keypad.matrix(KEYS_ROWS, KEYS_COLS);
    keypad.flush();
  }
   // ПРИНУДИТЕЛЬНОЕ СНЯТИЕ БЛОКИРОВКИ МОТОРОВ НА СТОЛЕ
  // ========================================================
  pinMode(Z_ENA, OUTPUT);
  pinMode(X_ENA, OUTPUT);
  
  // Подаем LOW (или HIGH, если ваши драйверы работают наоборот), 
  // чтобы прошивка открыла регистры z.step и x.step для записи
  //digitalWrite(Z_ENA, LOW); 
  //digitalWrite(X_ENA, LOW);

  // Вставляем принудительный запуск нашего РГИ на пинах 9 и 10
  extern void checkAndInitMpg(); // Объявляем, что функция лежит в другом файле
  checkAndInitMpg();            // Запускаем её!
    attachInterrupt(digitalPinToInterrupt(HARDWARE_MPG_A), pulse1Enc, CHANGE);
    //attachInterrupt(digitalPinToInterrupt(HARDWARE_MPG_B), pulse1Enc, CHANGE);
  // ========================================================
  // ЗАПУСК ПОТОКОВ FREERTOS
  // ========================================================
  delay(100);

   // КЛАВИАТУРА: Получает приоритет 3. Будет мгновенно считывать кнопки
  xTaskCreatePinnedToCore(fastKeypadTask, "fastKeypadTask", 10000, NULL, 3, NULL, 1);
  // ЭКРАН: Получает приоритет 2. Будет обновлять меню только в паузах кнопок
  xTaskCreatePinnedToCore(taskDisplay, "taskDisplay", 10000, NULL, 2, NULL, 0);

  // Потоки шаговых двигателей и периферии
  if (z.active) xTaskCreatePinnedToCore(taskMoveZ, "taskMoveZ", 10000, NULL, 0, NULL, 0);
  if (x.active) xTaskCreatePinnedToCore(taskMoveX, "taskMoveX", 10000, NULL, 0, NULL, 0);
  if (a1.active) xTaskCreatePinnedToCore(taskMoveA1, "taskMoveA1", 10000, NULL, 0, NULL, 0);

 /* xTaskCreatePinnedToCore(taskGcode, "taskGcode", 10000, NULL, 0, NULL, 0);
  if (optionWifiEnable) xTaskCreatePinnedToCore(taskWiFi, "taskWiFI", 10000, NULL, 0, NULL, 0);*/

  // ИЗОЛИРУЕМ СЕТЬ НА ВТОРОМ ЯДРЕ (CORE 1)
  // Тяжелый веб-сервер уходит на Ядро 1. Теперь он физически 
  // не сможет затормозить опрос кнопок или работу экрана на Ядре 0!
  xTaskCreatePinnedToCore(taskGcode, "taskGcode", 10000, NULL, 0, NULL, 1);
  if (optionWifiEnable) xTaskCreatePinnedToCore(taskWiFi, "taskWiFI", 20000, NULL, 0, NULL, 1);

 // ЖЕСТКАЯ НАСТРОЙКА ДЛИННОГО НАЖАТИЯ ДЛЯ ВСЕХ КНОПОК ПУЛЬТА
  // ========================================================
  // Задаем переменным автора порог в 1 секунду (1000 мс). 
  // Теперь вторые функции на всех кнопках будут включаться солидно и без спешки!
  timerHoldLong = 1000; 
  savedTimerHoldLong = 1000;
  // ========================================================

} // <--- КОНЕЦ ФУНКЦИИ SETUP


void fastKeypadTask(void *pvParameters) {
    unsigned long lastI2cCheck = 0;

    pinMode(11, INPUT_PULLUP);
    pinMode(12, INPUT_PULLUP);
    pinMode(13, INPUT_PULLUP);
    pinMode(14, INPUT_PULLUP);
    
    // ========== СТАТИЧЕСКИЕ ПЕРЕМЕННЫЕ (объявляем в начале) ==========
    static bool isStep001 = false;
    static bool isStep10 = false;
    static int myRgiStep = 1;
    static uint8_t lastLedState = 0xFF;
    static bool lastRapidState = false;   // для кнопки ускорения
    // =================================================================

    while (1) {
        bool joyZ_Left  = !digitalRead(13);
        bool joyZ_Right = !digitalRead(14);
        bool joyX_Up    = !digitalRead(11);
        bool joyX_Down  = !digitalRead(12);
        bool anyJoyActive = joyZ_Left || joyZ_Right || joyX_Up || joyX_Down;

        // ========== ЧТЕНИЕ КНОПКИ УСКОРЕНИЯ (АНАЛОГОВЫЙ ПИН 3) ==========
        int analogVal = analogRead(3);
        bool isRapid = (analogVal < 1000);   // если напряжение меньше ~0.8 В – нажата
        if (isRapid != lastRapidState) {
            lastRapidState = isRapid;
            joyFastMoveActive = isRapid && joystickFastMove;
            lcdHashLine3 = LCD_HASH_INITIAL;
           
        }
        // ================================================================

        if (millis() - lastI2cCheck > 30) {
            lastI2cCheck = millis();

            if (xSemaphoreTake(motionMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                int savedMode = mode;
                if (anyJoyActive && mode == MODE_ASYNC) {
                    mode = MODE_NORMAL;
                }

                while (keypad.available() > 0) {
                    processKeypadEvent();
                }

                // ---- КОПИРОВАНИЕ КНОПОК С КЛАВИАТУРЫ ----
                buttonLeftPressed   = keypadLeftPressed;
                buttonRightPressed  = keypadRightPressed;
                buttonUpPressed     = keypadUpPressed;
                buttonDownPressed   = keypadDownPressed;
                buttonGearsPressed  = keypadGearsPressed;
                buttonTurnPressed   = keypadTurnPressed;


         if (joystickActive) {
    buttonLeftPressed   = buttonLeftPressed   || joyZ_Left;
    buttonRightPressed  = buttonRightPressed  || joyZ_Right;
    buttonUpPressed     = buttonUpPressed     || joyX_Up;
    buttonDownPressed   = buttonDownPressed   || joyX_Down;
     }
                if (anyJoyActive && savedMode == MODE_ASYNC) {
                    mode = savedMode;
                }

                // ---- ЧТЕНИЕ PCF8574 ----
                uint8_t pcfData = 0xFF;
                I2C_disp.requestFrom(PCF8574_ADDR, (uint8_t)1);
                if (I2C_disp.available()) {
                    pcfData = I2C_disp.read();
                    isStep001 = !(pcfData & (1 << 0));
                    isStep10  = !(pcfData & (1 << 1));
                    isAxisZ   = !(pcfData & (1 << 2));
                    isAxisX   = !(pcfData & (1 << 3));
                }

// ---- УСТАНОВКА ШАГА РГИ ПО ТУМБЛЕРУ ----
if (isStep001 && !isStep10) {
    rgiStepMm = 0.01;   // левое положение – 0.01 мм
} else if (!isStep001 && isStep10) {
    rgiStepMm = 1.0;    // правое положение – 1.0 мм
} else {
    rgiStepMm = 0.1;    // среднее положение – 0.1 мм
}
// ==========================================

               // ---- УПРАВЛЕНИЕ ДЖОЙСТИКОМ И РГИ ПО ТУМБЛЕРУ (с фильтром) ----
static bool lastAxisState = false;
static unsigned long lastAxisChangeTime = 0;
bool currentAxisState = isAxisZ || isAxisX;

if (currentAxisState != lastAxisState) {
    lastAxisChangeTime = millis();
    lastAxisState = currentAxisState;
}

if (millis() - lastAxisChangeTime > 50) {
    if (!isAxisZ && !isAxisX) {
        joystickActive = true;
        activeMpgChannel = 0;
        pulse1.active = false;
        pulse2.active = false;
        if (lastAxisState != currentAxisState) {
            pulse1Delta = 0;
            pulse2Delta = 0;
            // === СБРОС ОСТАТКОВ ПРИ ОТКЛЮЧЕНИИ РГИ ===
            remainderZ = 0;
            remainderX = 0;
        }
    } else if (isAxisZ && !isAxisX) {
        joystickActive = false;
        activeMpgChannel = 1;
        pulse1.active = true;
        pulse1.axisIndex = 0;
        pulse2.active = false;
        if (lastAxisState != currentAxisState) {
            pulse1Delta = 0;
            pulse2Delta = 0;
            // === СБРОС ОСТАТКОВ ПРИ ВКЛЮЧЕНИИ ОСИ Z ===
            remainderZ = 0;
            remainderX = 0;
        }
    } else if (!isAxisZ && isAxisX) {
        joystickActive = false;
        activeMpgChannel = 2;
        pulse2.active = true;
        pulse2.axisIndex = 1;
        pulse1.active = false;
        if (lastAxisState != currentAxisState) {
            pulse1Delta = 0;
            pulse2Delta = 0;
            // === СБРОС ОСТАТКОВ ПРИ ВКЛЮЧЕНИИ ОСИ X ===
            remainderZ = 0;
            remainderX = 0;
        }
    }
}

                xSemaphoreGive(motionMutex);
            }

            if (isStep001)     myRgiStep = 0;
            else if (isStep10) myRgiStep = 2;
            else               myRgiStep = 1;
        }

        // ---- УПРАВЛЕНИЕ СВЕТОДИОДАМИ ----
        uint8_t currentLedState = 0;
        for (int i = 0; i < 4; i++) {
            if (limitLedState[i]) currentLedState |= (1 << (i + 4));
        }
        if (currentLedState != lastLedState) {
            lastLedState = currentLedState;
            I2C_disp.beginTransmission(PCF8574_ADDR);
            I2C_disp.write(currentLedState);
            I2C_disp.endTransmission();
        }

        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

void loop() {
  

// ===== ДОЛГОЕ НАЖАТИЕ ON (5 сек) – ПЕРЕЗАГРУЗКА ВСЕГДА =====
if (buttonOnPressed && (millis() - buttonOnPressTime > 5000)) {
    Serial.println("Long press ON (5s) -> restarting...");
    delay(100);
    ESP.restart();
}
// =============================================================
  if (emergencyStop != ESTOP_NONE) return;

  // ===== ЧТЕНИЕ АВАРИИ ДРАЙВЕРА =====
bool currentAlarm = (digitalRead(ALM_PIN) == LOW);  // активный низкий
if (currentAlarm != lastDriverAlarmState) {
    lastDriverAlarmState = currentAlarm;
    driverAlarm = currentAlarm;

    if (currentAlarm) {
        // АВАРИЯ: немедленно останавливаем все оси
        z.pendingPos = 0;
        x.pendingPos = 0;
        z.fractionalPos = 0;
        x.fractionalPos = 0;
        z.speed = z.speedStart;
        x.speed = x.speedStart;
        z.speedMax = z.speedStart;
        x.speedMax = x.speedStart;
        moveAxis(&z);
        moveAxis(&x);
        beep();
    } else {
        // Авария снята автоматически
        beep();
    }
    lcdHashLine3 = LCD_HASH_INITIAL;   // перерисовать экран
}
// ==================================

// ---- ЧТЕНИЕ КОНЦЕВИКОВ И ОСТАНОВКА ----
bool zMinus = digitalRead(LIMIT_Z_MINUS);
bool zPlus  = digitalRead(LIMIT_Z_PLUS);
bool xMinus = digitalRead(LIMIT_X_MINUS);
bool xPlus  = digitalRead(LIMIT_X_PLUS);

#define LIMIT_ACTIVE LOW  // для NO

limitZMinus = (zMinus == LIMIT_ACTIVE);
limitZPlus  = (zPlus  == LIMIT_ACTIVE);
limitXMinus = (xMinus == LIMIT_ACTIVE);
limitXPlus  = (xPlus  == LIMIT_ACTIVE);

// При срабатывании концевика – экстренная остановка
if (limitZMinus || limitZPlus) {
    z.pendingPos = 0;
    z.fractionalPos = 0;
    z.speed = z.speedStart;
    z.speedMax = z.speedStart;
    moveAxis(&z);
}
if (limitXMinus || limitXPlus) {
    x.pendingPos = 0;
    x.fractionalPos = 0;
    x.speed = x.speedStart;
    x.speedMax = x.speedStart;
    moveAxis(&x);
}

// ===== ASYNC с прямым управлением шагами (скорость = dupr) =====

if (driverAlarm) {
    z.pendingPos = 0;
    x.pendingPos = 0;
    // пропускаем ASYNC
} else if (mode == MODE_ASYNC && isOn && dupr != 0) {
    


  if (mode == MODE_ASYNC && isOn && dupr != 0) {
    z.pendingPos = 0;
    x.pendingPos = 0;
    z.continuous = false;
    x.continuous = false;
    spindlePosSync = 0;
    bool joyZ_Left  = !digitalRead(13);
    bool joyZ_Right = !digitalRead(14);
    bool joyX_Up    = !digitalRead(11);
    bool joyX_Down  = !digitalRead(12);

    // ----- Ось Z (без ограничений) -----
    if (joyZ_Left || joyZ_Right) {
        int dirZ = joyZ_Left ? 1 : -1;
        setDir(&z, dirZ > 0);
        static unsigned long lastStepZ = 0;
        unsigned long periodZ = 1000000 / (z.motorSteps * abs(dupr) / z.screwPitch);
        if (periodZ < 1) periodZ = 1;
        if (micros() - lastStepZ > periodZ) {
            lastStepZ = micros();
            if (dirZ > 0 && z.pos < z.leftStop) {
                z.pos++;
                z.motorPos++;
                DLOW(Z_STEP);
                delayMicroseconds(10);
                DHIGH(Z_STEP);
            } else if (dirZ < 0 && z.pos > z.rightStop) {
                z.pos--;
                z.motorPos--;
                DLOW(Z_STEP);
                delayMicroseconds(10);
                DHIGH(Z_STEP);
            }
        }
    }

    // ----- Ось X (с ограничением максимальной частоты, чтобы убрать жужжание) -----
    if (joyX_Up || joyX_Down) {
        int dirX = joyX_Up ? 1 : -1;
        setDir(&x, dirX > 0);
        static unsigned long lastStepX = 0;
        unsigned long periodX = 1000000 / (x.motorSteps * abs(dupr) / x.screwPitch);
        if (periodX < 1) periodX = 1;
        // === ОГРАНИЧЕНИЕ ДЛЯ X: минимальный период (максимальная частота) ===
        // Установите значение, при котором жужжание исчезает (экспериментируйте)
        // 200 мкс = 5000 Гц, 300 мкс = 3333 Гц, 500 мкс = 2000 Гц
        const unsigned long MIN_PERIOD_X = 200; // микросекунд
        if (periodX < MIN_PERIOD_X) periodX = MIN_PERIOD_X;
        // ====================================================================
        if (micros() - lastStepX > periodX) {
            lastStepX = micros();
            if (dirX > 0 && x.pos < x.leftStop) {
                x.pos++;
                x.motorPos++;
                DLOW(X_STEP);
                delayMicroseconds(10);
                DHIGH(X_STEP);
            } else if (dirX < 0 && x.pos > x.rightStop) {
                x.pos--;
                x.motorPos--;
                DLOW(X_STEP);
                delayMicroseconds(10);
                DHIGH(X_STEP);
            }
        }
    }
}
}
// ================================================================

if (mode == MODE_NORMAL && isOn && dupr != 0 && spindlePosSync == 0) {
    bool joyZ_Left  = !digitalRead(13);
    bool joyZ_Right = !digitalRead(14);
    bool joyX_Up    = !digitalRead(11);
    bool joyX_Down  = !digitalRead(12);

    int dirZ = 0;
    if (joyZ_Left) dirZ = 1;
    else if (joyZ_Right) dirZ = -1;

    int dirX = 0;
    if (joyX_Up) dirX = 1;
    else if (joyX_Down) dirX = -1;

    modeGearbox(dirZ);
    modeGearboxX(dirX);
}

  if (xSemaphoreTake(motionMutex, 1) == pdTRUE) {
    if (scaleZ.active || scaleX.active) updateScales();

    applySettings();

// ---- ВОССТАНОВЛЕНИЕ СКОРОСТИ ИЗ СОХРАНЁННЫХ НАСТРОЕК ----
z.speedStart = z.savedSpeedStart;
x.speedStart = x.savedSpeedStart;
// Если текущая скорость меньше начальной – поднимаем до начальной
if (z.speed < z.speedStart) z.speed = z.speedStart;
if (x.speed < x.speedStart) x.speed = x.speedStart;

    processSpindleCounter();
    discountFullSpindleTurns();
    if (scaleZ.active || scaleX.active) checkStallCondition();
    processHomingSequence();

    if (simulateSpindle && isOn) {
      
 static unsigned long lastFakePulse = 0;
      // Speed Control: Ratio 1:3 
      // 200us @ 600 PPR = ~500 RPM
      // 100us @ 600 PPR = ~1000 RPM
      // 500us @ 600 PPR = ~200 RPM
      //  50us @ 600 PPR = ~150 RPM 1:3
      unsigned long simSpeedUs = 50;
      unsigned long microsNow = micros();

      if (microsNow - lastFakePulse > simSpeedUs) {
        lastFakePulse = microsNow;
        int fakePulseCount = 1; 

        spindlePos += fakePulseCount;
        spindlePosAvg += fakePulseCount;
        
        if (spindlePosSync != 0) spindlePosSync = 0;
        // Update Angle Display
        spindlePosGlobal += fakePulseCount;
        long currentPPR = (long)spindleSettings.ppr;
        if (spindlePosGlobal > currentPPR) spindlePosGlobal -= currentPPR;
        // Update RPM Display (Tachometer)
        if (showTacho) {
          if (spindleEncTimeIndex >= RPM_BULK) {
            spindleEncTimeDiffBulk = microsNow - spindleEncTimeAtIndex0;
            spindleEncTimeAtIndex0 = microsNow;
            spindleEncTimeIndex = 0;
          }
          spindleEncTimeIndex += fakePulseCount;
        }
        // Trick the "Wait for Spindle" safety checks
        spindleEncTime = microsNow; 
      }
      
    }

    if (isOn && dupr != 0 && spindlePosSync == 0) {
    
    //if (mode == MODE_NORMAL) modeGearbox();
       if (mode == MODE_TURN) modeTurn(&z, &x);
      else if (mode == MODE_FACE) modeTurn(&x, &z);
      else if (mode == MODE_CUT) modeCut();
      else if (mode == MODE_CONE) modeCone();
      else if (mode == MODE_ELLIPSE) modeEllipse(&z, &x);  
      else if (mode == MODE_THREAD) modeTurn(&z, &x);
      else if (mode == MODE_DRILL) modeTurn(&z, &x);
      else if (mode == MODE_GRIND) modeGrind();
      else if (mode == MODE_SHAPE) modeShape(&z, &x);
      else if (mode == MODE_BOLT_WIZ) modeBoltWizard();
      else if (mode == MODE_SHAFT_WIZ) modeShaftWizard();
      else if (mode == MODE_CONE_WIZ) modeConeWizard();
      else if (mode == MODE_BALL_WIZ) modeBallWizard();

    }


    // ---- ДВИГАТЕЛИ ----
    if (z.active) moveAxis(&z);
    if (x.active) moveAxis(&x);
    if (a1.active) moveAxis(&a1);

    xSemaphoreGive(motionMutex);
  } else {
    return;
  }
}
// ===== ПЕРЕОПРЕДЕЛЕНИЕ ОБРАБОТЧИКА РГИ (пины 9 и 10) =====
void IRAM_ATTR pulse1Enc() {
  mpgPulseCount++;
    int a = digitalRead(HARDWARE_MPG_A); // 9
    int b = digitalRead(HARDWARE_MPG_B); // 10
    int delta = (a == b) ? 1 : -1;

    if (activeMpgChannel == 1) {
        pulse1Delta += delta;
    } else if (activeMpgChannel == 2) {
        pulse2Delta += delta;
    }
    // если activeMpgChannel == 0, игнорируем
}

// ===== ИНИЦИАЛИЗАЦИЯ РГИ (вызывается из setup) =====
void checkAndInitMpg() {
    pinMode(HARDWARE_MPG_A, INPUT);
    pinMode(HARDWARE_MPG_B, INPUT);
    attachInterrupt(digitalPinToInterrupt(HARDWARE_MPG_A), pulse1Enc, CHANGE);
    //attachInterrupt(digitalPinToInterrupt(HARDWARE_MPG_B), pulse1Enc, CHANGE);
  
}

// ===== ОБРАБОТЧИК ВТОРОГО КАНАЛА (не используется, но требуется для линковки) =====
void IRAM_ATTR pulse2Enc() {
    // Этот обработчик не используется, так как у вас один энкодер.
    // Он определён для удовлетворения линковщика.
}

// ===== ПУСТАЯ РЕАЛИЗАЦИЯ initHandwheel() (чтобы удовлетворить линковщик) =====
void initHandwheel() {
    // Функция не используется, так как РГИ управляется через тумблер.
    // Оставлена пустой для совместимости с меню.
}
