//##### WIZARDS.H #####
#ifndef WIZARDS_H
#define WIZARDS_H

#include "types.h"

// --- Global Wizard Data Structs ---
// These are defined in wizards.cpp, but main.ino needs to see them
// for the Display and Key Handler logic.
/*extern BoltWizardData boltWiz;
extern ConeWizardData coneWiz;
extern ShaftWizardData shaftWiz;
extern BallWizardData ballWiz;*/

// --- Main Execution Functions ---
// Called by loop()
void modeBoltWizard();
void modeConeWizard();
void modeShaftWizard();
void modeBallWizard();

#endif
//##### WIZARDS.H #####