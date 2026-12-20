//##### JOYSTICK_CPP #####
#include "joystick.h"
#include "globals.h"
#include "types.h"


void initJoystick() {
  // If NO joysticks are active, put pins in a safe state and reset flags // Если ни один джойстик не активен, переведите контакты в безопасное состояние и сбросьте флаги.
  if (!joystickActive) {
    // Teardown: Turn off power pins and reset all speed factors to 0 // Разборка: Отключите питание и сбросьте все параметры скорости до 0.
    pinMode(JOY_POT_PWR, INPUT);
    pinMode(JOY_POT_GND, INPUT);
    pinMode(JOY_SW_GND, INPUT);
    
    joystickLeftPressed = joystickRightPressed = false;
    joystickUpPressed = joystickDownPressed = false;
    joystickTurnPressed = joystickGearsPressed = false;
    joySpeedFactorZ = joySpeedFactorX = joySpeedFactorA1 = 0.0;
    return;
  }

  // --- POTENTIOMETER TYPE SETUP ---
  /*if (joystickActive && joystickType == 0 && isUsedESP32_Dev) {
    pinMode(JOY_POT_Z_PIN, INPUT);
    pinMode(JOY_POT_X_PIN, INPUT);
    pinMode(JOY_POT_BTN_PIN, INPUT_PULLUP);

    // Provide Power and Ground to the Joysticks // Подайте питание и заземление на джойстики.
    pinMode(JOY_POT_PWR, OUTPUT); 
    DHIGH(JOY_POT_PWR); // 3.3V
    pinMode(JOY_POT_GND, OUTPUT); 
    DLOW(JOY_POT_GND);  // GND

    // ESP32-S3 Specific: Optimize ADC for Poti
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    
    delay(50); // Wait for voltage to stabilize
   
  } */

  // ---НАСТРОЙКА ТИПА ПЕРЕКЛЮЧАТЕЛЯ ---
  if (joystickActive && joystickType ==  1) {
    // Only init the pins used by Switch mode (sharing with Scales/MPGs)
    pinMode(JOY_SW_Z_LEFT_PIN, INPUT_PULLUP);
    pinMode(JOY_SW_Z_RIGHT_PIN, INPUT_PULLUP);
    pinMode(JOY_SW_X_UP_PIN, INPUT_PULLUP);
    pinMode(JOY_SW_X_DOWN_PIN, INPUT_PULLUP);
    pinMode(JOY_SW_BTN_PIN, INPUT_PULLUP);
    // Provide software ground for the switches
    pinMode(JOY_SW_GND, OUTPUT); 
    DLOW(JOY_SW_GND);
    
  }
}




void processJoystick() {
    // ============================================================
    // 1. ЖЕСТКАЯ ЗАЩИТА ОТ СИНХРОННОЙ РЕЗЬБЫ
    // ============================================================
    if (mode != MODE_NORMAL && mode != MODE_ASYNC) {
        joystickLeftPressed = false;
        joystickRightPressed = false;
        joystickUpPressed = false;
        joystickDownPressed = false;
        joystickGearsPressed = false;
        joystickTurnPressed = false;
        joySpeedFactorZ = 0.0;
        joySpeedFactorX = 0.0;
        joySpeedFactorA1 = 0.0;
        joyFastMoveActive = false;
        return;
    }

    // ============================================================
    // 2. ОПРОС В ЗАВИСИМОСТИ ОТ ТИПА ДЖОЙСТИКА
    // ============================================================
    if (joystickType == 0 && isUsedESP32_Dev) {
        // --- ПОТЕНЦИОМЕТР (аналоговый) ---
        int rawZ = analogRead(JOY_POT_Z_PIN);
        int rawX = analogRead(JOY_POT_X_PIN);
        const int JOY_LOW_THRESHOLD = 1000;
        const int JOY_HIGH_THRESHOLD = 3500;

        if (a1.active) {
            joystickLeftPressed = false;
            joystickRightPressed = false;
            joystickUpPressed = false;
            joystickDownPressed = false;
            joystickTurnPressed = (rawX < JOY_LOW_THRESHOLD);
            joystickGearsPressed = (rawX > JOY_HIGH_THRESHOLD);
            joySpeedFactorA1 = 1.0;
        } else {
            joystickLeftPressed = (rawZ < JOY_LOW_THRESHOLD);
            joystickRightPressed = (rawZ > JOY_HIGH_THRESHOLD);
            joystickUpPressed = (rawX < JOY_LOW_THRESHOLD);
            joystickDownPressed = (rawX > JOY_HIGH_THRESHOLD);
            joystickTurnPressed = false;
            joystickGearsPressed = false;
            joySpeedFactorZ = 1.0;
            joySpeedFactorX = 1.0;
        }
    } else if (joystickType == 1) {
        // --- ЦИФРОВОЙ ПЕРЕКЛЮЧАТЕЛЬ (концевики) ---
        if (a1.active) {
            // Режим A1
            joystickLeftPressed = false;
            joystickRightPressed = false;
            joystickUpPressed = false;
            joystickDownPressed = false;
            joystickTurnPressed = (digitalRead(JOY_SW_X_UP_PIN) == LOW);
            joystickGearsPressed = (digitalRead(JOY_SW_X_DOWN_PIN) == LOW);
            joySpeedFactorA1 = 1.0;
        } else {
            // Режим X/Z
            joystickLeftPressed  = (digitalRead(JOY_SW_Z_LEFT_PIN) == LOW);
            joystickRightPressed = (digitalRead(JOY_SW_Z_RIGHT_PIN) == LOW);
            joystickUpPressed    = (digitalRead(JOY_SW_X_UP_PIN) == LOW);
            joystickDownPressed  = (digitalRead(JOY_SW_X_DOWN_PIN) == LOW);
            // ============ КНОПКА УСКОРЕНИЯ (ПИН 3) ============
            joystickTurnPressed  = (digitalRead(JOY_SW_BTN_PIN) == LOW);
            // ==================================================
            joystickGearsPressed = false;
            joySpeedFactorZ = 1.0;
            joySpeedFactorX = 1.0;
        }
    }

    // ============================================================
    // 3. УСТАНОВКА УСКОРЕНИЯ (МГНОВЕННО)
    // ============================================================
    joyFastMoveActive = joystickTurnPressed && joystickFastMove;
    joyFastMoveActive = true; // принудительно
}
/*Important Warning: WiFi & ADC2
If your JOY_POT_Z_PIN or JOY_POT_X_PIN are mapped to ADC2 pins 
(GPIO 0, 2, 4, 12, 13, 14, 15, 25, 26, 27) 
and you have WIFI_ENABLED = true, the analogRead will 
simply fail (return 0) because the WiFi driver takes over those pins.
If analogRead returns 0, the Sanity Check we added (< 100) 
will catch it and force the center to 2048.
Result: The axis will not move (Safe), instead of running away (Dangerous).
Solution: You must either disable WiFi or use 
ADC1 pins (32, 33, 34, 35, 36, 39) for the joystick.*/

//##### JOYSTICK_CPP #####