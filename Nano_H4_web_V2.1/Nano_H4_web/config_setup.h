//##### CONFIG_SETUP.H #####
#ifndef CONFIG_SETUP_H
#define CONFIG_SETUP_H

//########################################################
//##### РАСКОММЕНТИРУЙТЕ ДЛЯ АКТИВАЦИИ, КОММЕНТИРУЙТЕ ДЛЯ ДЕАКТИВАЦИИ #####
//########################################################
#define ESP32_Dev // use ESP32_S3_Dev module
#define DISP_I2C  // use I2C LCD


//##### LCD GEOMETRY #####
#define DISP_ROWS 4
#define DISP_COLS 20

#ifdef DISP_I2C
  #define DISP_SDA  1
  #define DISP_SCL  2
/*#else
  #define DISP_RS 21
  #define DISP_EN 48
  #define DISP_D0 47
  #define DISP_D1 38
  #define DISP_D2 39
  #define DISP_D3 40
  #define DISP_D4 41
  #define DISP_D5 42
  #define DISP_D6 2
  #define DISP_D7 1*/
#endif //$$$ DISP_I2C

//##### TCA8418 KEY MATRIX (Rows/Columns) #####
#define KEYS_ROWS 7
#define KEYS_COLS 7

//#####ОБЩИЕ ОПРЕДЕЛЕНИЯ #####
//Доплата будет увеличиваться всякий раз, когда будет достигнуто измеримое улучшение.
#define SOFTWARE_VERSION 14
// Изменять всякий раз, когда появляется другой PCB / encoder / stepper / ... design is used.
#define HARDWARE_VERSION 4
// Изменения будут вноситься при каждом выпуске новой версии.
#define RELEASE_VERSION "08-08-2026"

//Версия предпочтительного формата хранения; её следует изменить, если формат несовместим с предыдущими версиями.
// В логику хранения данных вносятся изменения, в результате чего при первом запуске происходит удаление настроек.
#define PREFERENCES_VERSION 1
#define PREF_NAMESPACE "h4"
#define GCODE_NAMESPACE "gc"

//##### НАЧАЛО ОПРЕДЕЛЕНИЯ КОНТАКТОВ #####
// Контакты поворотного энкодера шпинделя. Поменяйте местами значения, если направление вращения неправильное.
#define ENC_A 7
#define ENC_B 15

#define Z_ENA 16
#define Z_DIR 17
#define Z_STEP 18

#ifdef ESP32_Dev
  #define X_ENA 6
  #define X_DIR 5
  #define X_STEP 8
/*#else
  #define X_ENA 8
  #define X_DIR 19
  #define X_STEP 20*/
#endif

#define BUZZ 4
#define KEYS_SCL 44
#define KEYS_SDA 21

#define A11 99  // Pulse PWR
#define A12 99 // Pulse 1A (CLK)
#define A13 99 // Pulse 1B (DT)

#define A21 99 // Pulse PWR
#define A22 99 // Pulse 2A (CLK)
#define A23 99 // Pulse 2B (DT)
#define JOY_SW_BTN_PIN 3
/*##### JoyStick Pins KY-023 Type #####
Voltage: The KY-023 puts the VCC voltage onto the Signal pin.
If you connect A11 to 5V, the signal will be 0-5V. This can damage the ESP32 (which is 3.3V).
CRITICAL: Ensure A11 provides 3.3V, or add voltage dividers on the signal lines.
A11 = Joy Z   (Left/Right) - Analog
A12 = Joy X   (Up/Down) - Analog
A13 = JOY_BTN (Step) - Digital
A21 = JOY_PWR (5V/3.3V)
A22 = JOY_GND (GND)
A23 = Unused

//##### Модуль джойстика, концевой переключатель. #####
A11 = JOY_GND     (GND)
A12 = JOY_Z_LEFT  (Left) - Digital
A13 = JOY_Z_RIGHT (Right) - Digital
A21 = JOY_X_RIGHT (Up) - Digital
A22 = JOY_X_DOWN  (Down) - Digital
A23 = JOY_BTN     (Step) - Digital*/

#define ALM_PIN 42   // Вход сигнала аварии драйвера

// ---- Физические концевики ----
#define LIMIT_Z_MINUS  38   // левый конец оси Z (минус)
#define LIMIT_Z_PLUS   39   // правый конец оси Z (плюс)
#define LIMIT_X_MINUS  40   // левый конец оси X (минус)
#define LIMIT_X_PLUS   41   // правый конец оси X (плюс)

//##### KEY DEFINITIONS TCA8418 MATRIX #####
#define B_LEFT 57
#define B_RIGHT 37
#define B_UP 47
#define B_DOWN 67
#define B_MINUS 5
#define B_PLUS 64
#define B_ON 17
#define B_OFF 27
#define B_STOPL 7
#define B_STOPR 15
#define B_STOPU 6
#define B_STOPD 16
#define B_DISPL 14
#define B_STEP 24
#define B_SETTINGS 34
#define B_MEASURE 54
#define B_REVERSE 44
#define B_0 51
#define B_1 41
#define B_2 61
#define B_3 31
#define B_4 2
#define B_5 21
#define B_6 12
#define B_7 11
#define B_8 22
#define B_9 1
#define B_BACKSPACE 32
#define B_MODE_GEARS 42
#define B_MODE_TURN 52
#define B_MODE_FACE 62
#define B_MODE_CONE 3
#define B_MODE_CUT 13
#define B_MODE_THREAD 23
#define B_MODE_OTHER 33
#define B_X 43
#define B_Z 53
#define B_A 4
#define B_B 63

//##### ОПРЕДЕЛЕНИЯ ПРЕДПОЧТЕНИЙ #####
#define PREF_VERSION "v"
#define PREF_DUPR "d"
#define PREF_POS_Z "zp"
#define PREF_LEFT_STOP_Z "zls"
#define PREF_RIGHT_STOP_Z "zrs"
#define PREF_ORIGIN_POS_Z "zpo"
#define PREF_POS_GLOBAL_Z "zpg"
#define PREF_MOTOR_POS_Z "zpm"
#define PREF_DISABLED_Z "zd"
#define PREF_POS_X "xp"
#define PREF_LEFT_STOP_X "xls"
#define PREF_RIGHT_STOP_X "xrs"
#define PREF_ORIGIN_POS_X "xpo"
#define PREF_POS_GLOBAL_X "xpg"
#define PREF_MOTOR_POS_X "xpm"
#define PREF_DISABLED_X "xd"
#define PREF_POS_A1 "a1p"
#define PREF_LEFT_STOP_A1 "a1ls"
#define PREF_RIGHT_STOP_A1 "a1rs"
#define PREF_ORIGIN_POS_A1 "a1po"
#define PREF_POS_GLOBAL_A1 "a1pg"
#define PREF_MOTOR_POS_A1 "a1pm"
#define PREF_DISABLED_A1 "a1d"
#define PREF_SPINDLE_POS "sp"
#define PREF_SPINDLE_POS_AVG "spa"
#define PREF_OUT_OF_SYNC "oos"
#define PREF_SPINDLE_POS_GLOBAL "spg"
#define PREF_SHOW_ANGLE "ang"
#define PREF_SHOW_TACHO "rpm"
#define PREF_STARTS "sta"
#define PREF_MODE "mod"
#define PREF_MEASURE "mea"
#define PREF_CONE_RATIO "cr"
#define PREF_TURN_PASSES "tp"
#define PREF_MOVE_STEP "ms"
#define PREF_AUX_FORWARD "af"

// Z SetupMenu
#define PREF_Z_ACTIVE "zact"
#define PREF_Z_ROTARY "zrot"
#define PREF_Z_PITCH "zpitch"
#define PREF_Z_INVERT_DIR "zinvdir"
#define PREF_Z_INVERT_ENA "zinvena"
#define PREF_Z_ESTOP "zestop"
#define PREF_Z_NATIVE_STEPS "znatstep"
#define PREF_Z_M_GEAR "zmotgear"
#define PREF_Z_A_GEAR "zaxisgear"
#define PREF_Z_SPEED_START "zspdstrt"
#define PREF_Z_SPEED_MAX "zspdmax"
#define PREF_Z_ACCEL "zaccel"
#define PREF_Z_REST "zrest"
#define PREF_Z_INVERT_DISP "zinvdisp"
#define PREF_Z_TRAVEL "ztravel"

//$$$ XSetupMenu
#define PREF_X_ACTIVE "xcta"
#define PREF_X_ROTARY "xrot"
#define PREF_X_PITCH "xpitch"
#define PREF_X_INVERT_DIR "xinvdir"
#define PREF_X_INVERT_ENA "xinvena"
#define PREF_X_ESTOP "xestop"
#define PREF_X_NATIVE_STEPS "xnatstep"
#define PREF_X_M_GEAR "xmotgear"
#define PREF_X_A_GEAR "xaxisgear"
#define PREF_X_SPEED_START "xspdstrt"
#define PREF_X_SPEED_MAX "xspdmax"
#define PREF_X_ACCEL "xaccel"
#define PREF_X_REST "xrest"
#define PREF_X_INVERT_DISP "xinvdisp"
#define PREF_X_TRAVEL "xtravel"

//$$$ A1SetupMenu
#define PREF_A1_ACTIVE "a1act"
#define PREF_A1_ROTARY "a1rot"
#define PREF_A1_PITCH "a1pitch"
#define PREF_A1_INVERT_DIR "a1invdir"
#define PREF_A1_INVERT_ENA "a1invena"
#define PREF_A1_ESTOP "a1estop"
#define PREF_A1_NATIVE_STEPS "a1natstep"
#define PREF_A1_M_GEAR "a1motgear"
#define PREF_A1_A_GEAR "a1axisgear"
#define PREF_A1_SPEED_START "a1spdstrt"
#define PREF_A1_SPEED_MAX "a1spdmax"
#define PREF_A1_ACCEL "a1accel"
#define PREF_A1_REST "a1rest"
#define PREF_A1_INVERT_DISP "a1invdisp"
#define PREF_A1_TRAVEL "a1travel"

// Spindle Encoder
#define PREF_SPINDLE_NATIVE "spnat"
#define PREF_SPINDLE_E_GEAR "spencgear"
#define PREF_SPINDLE_S_GEAR "spspdgear"
#define PREF_SPINDLE_BACKLASH "spbckl"
#define PREF_SPINDLE_E_INVERT "sei"
#define PREF_SPINDLE_MULTIPLIER "spmult"
#define PREF_SPINDLE_FILTER "spfilt"

// Маховик 1
#define PREF_PULSE_1_ACTIVE "p1act"
#define PREF_PULSE_1_AXIS "p1axis"
#define PREF_PULSE_1_INVERT "p1inv"
#define PREF_PULSE_1_PPR "p1ppr"
#define PREF_PULSE_1_FILTER "p1filt"

// Маховик 2
#define PREF_PULSE_2_ACTIVE "p2act"
#define PREF_PULSE_2_AXIS "p2axis"
#define PREF_PULSE_2_INVERT "p2inv"
#define PREF_PULSE_2_PPR "p2ppr"
#define PREF_PULSE_2_FILTER "p2filt"

// Scale Z
#define PREF_SCALE_Z_ACTIVE "sczact"
#define PREF_SCALE_Z_INVERT "sczinv"
#define PREF_SCALE_Z_PPR    "sczppr"
#define PREF_SCALE_Z_FILTER "sczfilt"

// Scale X
#define PREF_SCALE_X_ACTIVE "scxact"
#define PREF_SCALE_X_INVERT "scxinv"
#define PREF_SCALE_X_PPR    "scxppr"
#define PREF_SCALE_X_FILTER "scxfilt"

// SaveBacklash
#define PREF_BACKLASH_Z "bcklz"
#define PREF_BACKLASH_X "bcklx"
#define PREF_BACKLASH_A1 "bckla1"

// Timer Settings
#define PREF_TIMER_LONG "tmlong"
#define PREF_TIMER_SUM  "tmsum"
#define PREF_TIMER_JOG  "tmjog"

// Bolt Wizard Settings
#define PREF_BOLT_WIZ_RAW "bwraw"
#define PREF_BOLT_WIZ_TRG "bwtrg"
#define PREF_BOLT_WIZ_LEN "bwlen"
#define PREF_BOLT_WIZ_PIT "bwpit"
#define PREF_BOLT_WIZ_CUT "bwcut"
#define PREF_BOLT_WIZ_INT "bwint"
#define PREF_BOLT_WIZ_LH  "bwlh"

// Shaft Wizard Settings
#define PREF_SHAFT_WIZ_RAW "swraw"
#define PREF_SHAFT_WIZ_TRG1 "swtrg1"
#define PREF_SHAFT_WIZ_LEN1 "swlen1"
#define PREF_SHAFT_WIZ_TRG2 "swtrg2"
#define PREF_SHAFT_WIZ_LEN2 "swlen2"
#define PREF_SHAFT_WIZ_CUT  "swcut"
#define PREF_SHAFT_WIZ_INT "swint"

// Cone Wizard Settings
#define PREF_CONE_WIZ_RAW   "cwraw"
#define PREF_CONE_WIZ_BIG   "cwbig"
#define PREF_CONE_WIZ_LENT  "cwlent"
#define PREF_CONE_WIZ_LENC  "cwlenc"
#define PREF_CONE_WIZ_RIDX  "cwridx" // Ratio Index
#define PREF_CONE_WIZ_CUT   "cwcut"
#define PREF_CONE_WIZ_INT   "cwint"
#define PREF_CONE_WIZ_CUST  "cwcust"

// Ball Wizard Settings
#define PREF_BALL_WIZ_RAW   "bwraw"
#define PREF_BALL_WIZ_BALL  "bwball"
#define PREF_BALL_WIZ_STEM  "bwstem"
#define PREF_BALL_WIZ_TOOL  "bwtool"
#define PREF_BALL_WIZ_CUT   "bwcut"

//##### ОПРЕДЕЛЕНИЯ ШАГОВ И ДВИЖЕНИЙ #####
#define MOVE_STEP_1 10000 // 1mm
#define MOVE_STEP_2 1000 // 0.1mm
#define MOVE_STEP_3 100 // 0.01mm

#define MOVE_STEP_IMP_1 25400 // 1/10"
#define MOVE_STEP_IMP_2 2540 // 1/100"
#define MOVE_STEP_IMP_3 254 // 1/1000" also known as 1 thou

//##### ОПРЕДЕЛЕНИЯ ПОКАЗАТЕЛЕЙ #####
#define MEASURE_METRIC 0
#define MEASURE_INCH 1
#define MEASURE_TPI 2

//##### ОПРЕДЕЛЕНИЯ РЕЖИМОВ #####
#define MODE_NORMAL 0
#define MODE_ASYNC 2
#define MODE_CONE 3
#define MODE_TURN 4
#define MODE_FACE 5
#define MODE_CUT 6
#define MODE_THREAD 7
#define MODE_ELLIPSE 8
#define MODE_GCODE 9
#define MODE_A1 10
#define MODE_DRILL 11
#define MODE_GRIND 12
#define MODE_SHAPE 13
#define MODE_BOLT_WIZ 14
#define MODE_SHAFT_WIZ 15
#define MODE_CONE_WIZ 16
#define MODE_BALL_WIZ 17

//##### ОПРЕДЕЛЕНИЯ ESTOP #####
#define ESTOP_NONE 0
#define ESTOP_KEY 1
#define ESTOP_POS 2
#define ESTOP_MARK_ORIGIN 3
#define ESTOP_ON_OFF 4
#define ESTOP_OFF_MANUAL_MOVE 5

// Разрешение таймера
#define TIMER_RESOLUTION_HZ 1000000UL /* 1MHz resolution */

// Pin Macros
#define DREAD(x) digitalRead(x)
#define DHIGH(x) digitalWrite(x, HIGH)
#define DLOW(x) digitalWrite(x, LOW)
#define DWRITE(x, y) digitalWrite(x, y)
#define DELAY(x) vTaskDelay(x / portTICK_PERIOD_MS);

// Little File System
#define FORMAT_LITTLEFS_IF_FAILED true

// Constants
// Случайное число, которое вряд ли возникнет естественным образом в виде реального хеша.
#define LCD_HASH_INITIAL -3845709 

//#####ОПРЕДЕЛЕНИЯ ПОЛЬЗОВАТЕЛЬСКИХ ПЕРСОНАЖЕЙ #####
// Permanent Icons (0-5)
const int customCharMmCode = 0;
const int customCharLimUpCode = 1;
const int customCharLimDownCode = 2;
const int customCharLimLeftCode = 3;
const int customCharLimRightCode = 4;
const int customCharLimUpDownCode = 5;

// Dynamic Slots (6-7)
const int customCharLimLeftRightCode = 6; // Standard use for Slot 6
const int SLOT_DYN_AUX  = 6;              // "Stealable" Slot 6 (Step Icons)
const int customCharDynamicCode = 7;      // Standard use for Slot 7
const int SLOT_DYN_MAIN = 7;              // Primary Dynamic Slot (Shapes)

#endif
//##### CONFIG_SETUP.H #####