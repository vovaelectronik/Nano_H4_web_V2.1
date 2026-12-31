//##### SETTINGS.H #####
#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

void loadSettings();
bool saveIfChanged();
void reset(); // Soft Reset
void forceFactoryReset(); // Hard Reset

#endif
//##### SETTINGS.H #####