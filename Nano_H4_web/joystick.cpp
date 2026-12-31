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
    joySpeedFactorZ = joySpeedFactorX  = 0.0;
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
    // 1. Защита: джойстик не работает в синхронных режимах
    if (mode != MODE_NORMAL && mode != MODE_ASYNC) {
        joystickLeftPressed = false;
        joystickRightPressed = false;
        joystickUpPressed = false;
        joystickDownPressed = false;
        joystickGearsPressed = false;
        joystickTurnPressed = false;
        joySpeedFactorZ = 0.0;
        joySpeedFactorX = 0.0;
        
        joyFastMoveActive = false;
        return;
    }

    // 2. Опрос цифрового джойстика (тип Switch)
    if (joystickType == 1) {
        joystickLeftPressed  = (digitalRead(JOY_SW_Z_LEFT_PIN) == LOW);
        joystickRightPressed = (digitalRead(JOY_SW_Z_RIGHT_PIN) == LOW);
        joystickUpPressed    = (digitalRead(JOY_SW_X_UP_PIN) == LOW);
        joystickDownPressed  = (digitalRead(JOY_SW_X_DOWN_PIN) == LOW);
        joystickTurnPressed  = (digitalRead(JOY_SW_BTN_PIN) == LOW);
        joystickGearsPressed = false;
        joySpeedFactorZ = 1.0;
        joySpeedFactorX = 1.0;
    }

    // 3. Ускорение
    joyFastMoveActive = joystickTurnPressed && joystickFastMove;
    joyFastMoveActive = true; // принудительно (как было у вас)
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