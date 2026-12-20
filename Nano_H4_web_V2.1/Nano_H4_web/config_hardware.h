//##### CONFIG_HARDWARE.H #####
#ifndef CONFIG_HARDWARE_H
#define CONFIG_HARDWARE_H

//##### ОПРЕДЕЛЕНИЕ ПАРАМЕТРОВ ОБОРУДОВАНИЯ #####
// Параметры главного ходового винта (Z).
const bool ACTIVE_Z = true; // Подключена ли ось и следует ли ее контролировать?
const bool ROTARY_Z = false; // Z обычно линейная
const long SCREW_Z_DU = 50000; // 5 mm ходовой винт в децимикронах (10^-7 of a meter)
const long NATIVE_STEPS_Z = 800; // Native Motor Steps eg 200 steps/rev / 1/4 Microsteps
const long MOTOR_GEAR_Z = 20; //Моторный редуктор для расчета передаточного отношения, необходимого для эффективного выполнения шагов двигателя.
const long AXIS_GEAR_Z = 60; // Осевой редуктор для расчета передаточного отношения, необходимого для эффективного выполнения шагов двигателя.
const long MOTOR_STEPS_Z = NATIVE_STEPS_Z * AXIS_GEAR_Z / MOTOR_GEAR_Z; // Использование передаточного отношения
const long SPEED_START_Z = 2 * MOTOR_STEPS_Z; // Начальная скорость двигателя, шагов в секунду.
const long ACCELERATION_Z = 10 * MOTOR_STEPS_Z; // Ускорение двигателя, шагов в секунду ^ 2.
const long SPEED_MANUAL_MOVE_Z = 2 * MOTOR_STEPS_Z; // Максимальная скорость двигателя при ручном перемещении, шагов в секунду.
const bool INVERT_Z_DIR = true; // Изменение значения (истина/ложь) происходит, если каретка перемещается, например, влево, при нажатии кнопки "вправо".
const bool INVERT_Z_ENA = true; // Изменить (истина/ложь), если контакт включения оси Z инвертирован.
const bool INVERT_Z_DISP = true; //Изменить (true/false), если отображение по оси Z должно быть инвертировано.
const bool NEEDS_REST_Z = true; // Для драйверов с замкнутым контуром установите значение false, для драйверов с разомкнутым контуром — значение true.
const long MAX_TRAVEL_MM_Z = 500; // Станина токарного станка не позволяет перемещаться за один проход более чем на 50 см / ~1 фут.
const long BACKLASH_DU_Z = 4000; // Зазор 0,65 мм в децимикронах (10⁻⁷ метра)
const char NAME_Z = 'Z'; // Текст, отображаемый на экране перед значением положения оси, G-кодом и названием оси.

// Параметры ходового винта поперечного скольжения (X).
const bool ACTIVE_X = true; // Подключена ли ось и следует ли ее контролировать?
const bool ROTARY_X = false; // X обычно линейная
const long SCREW_X_DU = 30000; // 3.0 mm lead screw with 3x reduction in deci-microns (10^-7) of a meter
const long NATIVE_STEPS_X = 800; // Native Motor Steps eg 200 steps/rev / 1/4 Microsteps
const long MOTOR_GEAR_X = 16; // Motor Gear to calculate Gear ratio for effective Motor Steps
const long AXIS_GEAR_X = 48; // Axis Gear to calculate Gear ratio for effective Motor Steps
const long MOTOR_STEPS_X = NATIVE_STEPS_X * AXIS_GEAR_X / MOTOR_GEAR_X; // Using Gear ratio
const long SPEED_START_X = MOTOR_STEPS_X; // Initial speed of a motor, steps / second.
const long ACCELERATION_X = 10 * MOTOR_STEPS_X; // Acceleration of a motor, steps / second ^ 2.
const long SPEED_MANUAL_MOVE_X = 3 * MOTOR_STEPS_X; // Maximum speed of a motor during manual move, steps / second.
const bool INVERT_X_DIR = true; // change (true/false) if the carriage moves e.g. "left" when you press "right".
const bool INVERT_X_ENA = false; // change (true/false) if the X axis enable pin is inverted
const bool INVERT_X_DISP = true; // change (true/false) if the X Display should be inverted
const bool NEEDS_REST_X = false; // Set to false for all kinds of drivers or X will be unlocked when not moving.
const long MAX_TRAVEL_MM_X = 250; // Cross slide doesn't allow to travel more than this in one go, 10cm
const long BACKLASH_DU_X = 0; // 0.1mm backlash in deci-microns (10^-7 of a meter)
const char NAME_X = 'X'; // Text shown on screen before axis position value, GCode axis name

//Ручное пошаговое управление с помощью кнопок влево/вправо/вверх/вниз. Используется только в том случае, если шаг не является непрерывным по умолчанию (1 мм или 0,1 дюйма).
const long STEP_TIME_MS = 500; //Время в миллисекундах, необходимое для выполнения одного ручного действия.
const long DELAY_BETWEEN_STEPS_MS = 80; // Время ожидания между шагами в миллисекундах.

// Конфигурация оси, подключенной к A1. Это нетипичная конфигурация. Параметры двигателя делительной головки (C).
// В приведенной ниже конфигурации мы предполагаем, что 1 мм = 1 градус поворота, поэтому 1 ду = 0,0001 градуса.
const bool ACTIVE_A1 = false; // Соединена ли ось?
const bool ROTARY_A1 = true; // Независимо от того, является ли ось вращательной или линейной
const long SCREW_A1_DU = 20000; // Градусы, умноженные на 10000, — это расстояние, на которое шпиндель перемещается за 1 оборот червячной передачи. 2 градуса.
const long NATIVE_STEPS_A1 = 800; // Native Motor Steps eg 200 steps/rev / 1/4 Microsteps
const long MOTOR_GEAR_A1 = 3; // Моторный редуктор для расчета передаточного отношения, необходимого для эффективного выполнения шагов двигателя.
const long AXIS_GEAR_A1 = 80; // Осевой редуктор для расчета передаточного отношения, необходимого для эффективного выполнения шагов двигателя.
const long MOTOR_STEPS_A1 = NATIVE_STEPS_A1 * AXIS_GEAR_A1 / MOTOR_GEAR_A1; // Использование передаточного отношения
const long SPEED_START_A1 = 1600; // Начальная скорость двигателя, шагов в секунду.
const long ACCELERATION_A1 = 16000; // Ускорение двигателя, шагов/секунду ^ 2.
const long SPEED_MANUAL_MOVE_A1 = 3200; // Максимальная скорость двигателя при ручном перемещении, шагов в секунду.
const bool INVERT_A1_DIR = false; // Изменение значения (истина/ложь) происходит, если каретка перемещается, например, влево, при нажатии кнопки "вправо".
const bool INVERT_A1_ENA = false; // Изменить (истина/ложь), если контакт включения оси Y инвертирован.
const bool INVERT_A1_DISP = false; // Изменить (истина/ложь), следует ли инвертировать дисплей A1.
const bool NEEDS_REST_A1 = false; // Для драйверов с замкнутым контуром установите значение false. Для драйверов с разомкнутым контуром: true, если требуется удерживающий момент, false в противном случае.
const long MAX_TRAVEL_MM_A1 = 360; // Probably doesn't make sense to ask the dividin head to travel multiple turns.
const long BACKLASH_DU_A1 = 0; //При условии отсутствия люфта в червячной передаче
const char NAME_A1 = 'C'; // Текст, отображаемый на экране перед значением положения оси, G-код оси, имя SPINDLE_STEPS_INT

// Параметры шпинделя
const int SPINDLE_NATIVE_PPR = 1000; // Rating on the label
const long SPINDLE_ENC_GEAR = 90; // Tзубья на шкиве энкодера
const long SPINDLE_SPIN_GEAR = 90; // Зубья на шкиве шпинделя
const int SPINDLE_BACKLASH = 3;  // Количество импульсов, которые может выдать энкодер без перемещения шпинделя.
const long SPINDLE_MULTIPLIER = 4; // Установите значение 4 для операции квадратуры, в противном случае — 2. Эта переменная используется функциями modeTurn, modeThread и т. д.
const int SPINDLE_FILTER_NS = 1000; // Импульсы энкодера короче этого значения будут игнорироваться. Тактовые циклы: 1–1023.
const bool SPINDLE_ENC_INVERT = false; // Инвертировать направление вращения энкодера для шпинделя

// Параметры счетчика импульсов
const int PCNT_LIM = 31000; // Ограничение используется в логике аппаратного счетчика импульсов.
const int PCNT_CLEAR = 30000; // Ограничение, при котором мы сбрасываем значение аппаратного счетчика импульсов во избежание переполнения. Меньше, чем PCNT_LIM.

const long RPM_UPDATE_INTERVAL_MICROS = 300000; //Не перерисовывайте частоту вращения RPM чаще одного раза в 0,3секунды.

//Ручные маховики на A1 и A2. Если они у вас не установлены, проигнорируйте это.
const bool PULSE_1_ACTIVE = false; //Есть ли на A11-A13 подключенный генератор импульсов для использования в целях перемещения?
const char PULSE_1_AXIS = NAME_Z; // Установите значение NAME_X, чтобы генератор импульсов A11-A13 управлял X.
const bool PULSE_1_INVERT = true; // Установите значение true, чтобы изменить направление движения оси энкодером.

const bool PULSE_2_ACTIVE = false; //Есть ли на A21-A23 подключенный генератор импульсов для использования в целях перемещения?
const char PULSE_2_AXIS = NAME_X; // Установите значение NAME_Z, чтобы генератор импульсов A21-A23 управлял сигналом Z.
const bool PULSE_2_INVERT = true; // Установите значение false, чтобы изменить направление движения оси энкодером.

const float PULSE_PER_REVOLUTION = 100; // PPR маховиков, используемых на A1 и/или A2.
const long PULSE_MIN_WIDTH_US = 1000; // Длительность импульса в микросекундах, необходимая для его регистрации. Предотвращает появление шума.

// DRO Scale Parameters
const float SCALE_PPR = 200.0; // PPR of scales.
const int SCALE_FILTER_NS = 1000; // Импульсы меньшей длины будут игнорироваться в наносекундах.
const float SCALE_MULTIPLIER = 4.0; //Для квадратурного режима установите значение 4.0.

const bool SCALE_Z_ACTIVE = false; // Активирована ли шкала Z
const bool SCALE_Z_INVERT = false; // Инвертировать направление для масштабирования по оси Z
const float SCALE_Z_PPR = SCALE_PPR; // PPR of Z scale.
const int SCALE_Z_FILTER = SCALE_FILTER_NS; // Импульсы меньшей длины будут игнорироваться в наносекундах.

const bool SCALE_X_ACTIVE = false; // Whether X scale is activated
const bool SCALE_X_INVERT = false; // Invert direction for X scale
const float SCALE_X_PPR = SCALE_PPR; // PPR of X scale.
const int SCALE_X_FILTER = SCALE_FILTER_NS; // Scale pulses shorter than this will be ignored in nanoseconds.

// Other Parameters
const long DUPR_MAX = 254000; // Шаг резьбы не более 1 дюйма.
const int32_t STARTS_MAX = 124; // Не более 124 веток обсуждения
const long PASSES_MAX = 999; // Больше никаких поворотов или пасов лицом, чем здесь.
const long SAFE_DISTANCE_DU = 5000; // При переходе между резками в автоматическом режиме отступайте на 0,5 мм от материала.
const long SAVE_DELAY_US = 5000000; // Wait 5 секунд после последнего сохранения и последнего изменения сохраняемых данных перед повторным сохранением.
const long DIRECTION_SETUP_DELAY_US = 5; // Драйверу шагового двигателя требуется некоторое время, чтобы адаптироваться к изменению направления вращения.
const long STEPPED_ENABLE_DELAY_MS = 100; // Задержка после включения шагового двигателя и перед выполнением шагов.

// Timer Settings (Editable in Settings Menu)
const long TIMER_HOLD_LONG = 1000; // порог длительного нажатия
const long TIMER_SHOW_SUMMARY = 1500; // отображение сводки продолжительности
const long TIMER_JOG_DELAY = 600; // отрегулируйте движение на один шаг для максимального значения шага

// Для параметра MEASURE_TPI округлите значение TPI до ближайшего целого числа, если оно находится в указанном диапазоне.
// Например, значение 80,02tpi будет отображаться как 80tpi, а 80,04tpi — как есть.
const float TPI_ROUND_EPSILON = 0.03;

// GCode-related constants.
const float LINEAR_INTERPOLATION_PRECISION = 0.1; // 0 < x <= 1, меньшие значения обеспечивают более быстрые ходы G0 и G1.
const long GCODE_WAIT_EPSILON_STEPS = 10;
const bool SPINDLE_PAUSES_GCODE = true; // Приостановка выполнения G-кода при остановке шпинделя
const int GCODE_MIN_RPM = 30; // Приостановить выполнение G-кода, если частота обновления ниже этого значения.
const long GCODE_FEED_DEFAULT_DU_SEC = 20000; // Подача данных по умолчанию в du/sec в режиме GCode.
const float GCODE_FEED_MIN_DU_SEC = 167; // Минимальная скорость подачи в ду/сек в режиме GCode - F1

#endif
//##### CONFIG_HARDWARE.H #####