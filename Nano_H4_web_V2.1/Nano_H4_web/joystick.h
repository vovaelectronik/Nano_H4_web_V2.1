//##### JOYSTICK_H #####
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <Arduino.h>
#include "config_setup.h"

// PINS FOR POTENTIOMETER JOYSTICK
#define JOY_POT_Z_PIN   13
#define JOY_POT_X_PIN   11
#define JOY_POT_BTN_PIN 3
#define JOY_POT_PWR     12
#define JOY_POT_GND     21
#define JOY_POT_A1_PIN  14

// Штифты для джойстика концевого выключателя
#define JOY_SW_Z_LEFT_PIN  13
#define JOY_SW_Z_RIGHT_PIN 14
#define JOY_SW_GND         21
#define JOY_SW_X_UP_PIN    11 // A1 PLus
#define JOY_SW_X_DOWN_PIN  12 // A1 Minus
#define JOY_SW_BTN_PIN     3

void initJoystick();
void processJoystick();

#endif
//##### JOYSTICK_H #####