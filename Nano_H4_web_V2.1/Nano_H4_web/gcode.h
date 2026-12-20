//##### GCODE.H #####
#ifndef GCODE_H
#define GCODE_H

#include <Arduino.h>
#include "types.h" 
#include <FS.h>
#include <LittleFS.h>

// G-Code Specific Standard
extern String gcodeCommand;
extern long gcodeFeedDuPerSec;
extern bool gcodeInitialized;
extern bool gcodeAbsolutePositioning;
extern bool gcodeInBrace;
extern bool gcodeInSemicolon;
extern bool wsInKeycode;
extern int wsKeycode;
extern String keycodeCommand;
extern bool gcodeInSave;
extern bool gcodeInSaveFirstLine;
extern String gcodeSaveName;
extern String gcodeSaveValue;
extern int gcodeProgramIndex;
extern int gcodeProgramCount;
extern int gcodeProgramCharIndex;
//extern fs::File activeGcodeFile;
extern File activeGcodeFile;
extern bool isRunningFromFile; 

// --- G-Code String Parsing Utilities ---
String getValueString(const String& command, char letter);
float getFloat(const String& command, char letter);
int getInt(const String& command, char letter);
void setFeedRate(const String& command);
long mmOrInchToAbsolutePos(Axis* a, float mmOrInch);

// Rapid positioning / linear interpolation.
void updateAxisSpeeds(long diffX, long diffZ, long diffA1);
void gcodeWaitEpsilon(int epsilon);
void gcodeWaitNear();
void gcodeWaitStop();

// --- G-Code Command Processing (used by WebSocket handler) ---
void G00_01(const String& command);
bool handleGcode(const String& command);
bool handleMcode(const String& command);
bool handleGcodeCommand(String command);

// --- G-Code Web ---
int getGcodeProgramCount();
bool saveGcode();
bool removeGcodeByName(const String& name);
bool removeAllGcode(); // Also used by WebSocket command
String getCurrentGcodeProgramName();
String readGcodeProgram(const String& name);
void handleGcodeAdd();
void handleGcodeList();
void handleGcodeGet();
void handleGcodeRemove();
void logGcodeError(const char* msg, const String& detail);

// Functions called by the main loop or setup
void taskGcode(void *param);



#endif
//##### GCODE.H #####