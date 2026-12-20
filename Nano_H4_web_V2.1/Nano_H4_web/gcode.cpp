//##### GCODE.CPP #####
#include "gcode.h"
#include "config_setup.h"
#include "config_hardware.h"
#include "LiquidCrystal_I2C_pt.h"
#include "globals.h"
#include <Preferences.h>
#include "motion.h"
#include "interface_web.h"

// Local variables for GCode parsing
String gcodeCommand = "";
long gcodeFeedDuPerSec = GCODE_FEED_DEFAULT_DU_SEC;
bool gcodeInitialized = false;
bool gcodeAbsolutePositioning = true;
bool gcodeInBrace = false;
bool gcodeInSemicolon = false;
bool wsInKeycode = false;
int wsKeycode = 0;
String keycodeCommand = "";
bool gcodeInSave = false;
bool gcodeInSaveFirstLine = false;
String gcodeSaveName = "";
String gcodeSaveValue = "";
int gcodeProgramIndex = 0;
int gcodeProgramCount = 0;
int gcodeProgramCharIndex = 0;
File activeGcodeFile;
bool isRunningFromFile = false; 

// --- Helper Functions ---
String getValueString(const String& command, char letter) {
  int index = command.indexOf(letter);
  if (index == -1) return "";
  String valueString;
  for (int i = index + 1; i < command.length(); i++) {
    char c = command.charAt(i);
    if (isDigit(c) || c == '.' || c == '-') {
      valueString += c;
    } else {
      break;
    }
  }
  return valueString;
}

float getFloat(const String& command, char letter) {
  return getValueString(command, letter).toFloat();
}

int getInt(const String& command, char letter) {
  return getValueString(command, letter).toInt();
}

void setFeedRate(const String& command) {
  float feed = getFloat(command, 'F');
  if (feed <= 0) return;
  gcodeFeedDuPerSec = round(feed * (measure == MEASURE_METRIC ? 10000 : 254000) / 60.0);
}

long mmOrInchToAbsolutePos(Axis* a, float mmOrInch) {
  long scaleToDu = measure == MEASURE_METRIC ? 10000 : 254000;
  long part1 = a->gcodeRelativePos;
  long part2 = round(mmOrInch * scaleToDu / a->screwPitch * a->motorSteps);
  return part1 + part2;
}

void updateAxisSpeeds(long diffX, long diffZ, long diffA1) {
  if (diffX == 0 && diffZ == 0 && diffA1 == 0) return;
  long absX = abs(diffX);
  long absZ = abs(diffZ);
  long absA1 = abs(diffA1);
  float stepsPerSecX = gcodeFeedDuPerSec * x.motorSteps / x.screwPitch;
  float minStepsPerSecX = GCODE_FEED_MIN_DU_SEC * x.motorSteps / x.screwPitch;
  if (stepsPerSecX > x.speedManualMove) stepsPerSecX = x.speedManualMove;
  else if (stepsPerSecX < minStepsPerSecX) stepsPerSecX = minStepsPerSecX;
  float stepsPerSecZ = gcodeFeedDuPerSec * z.motorSteps / z.screwPitch;
  float minStepsPerSecZ = GCODE_FEED_MIN_DU_SEC * z.motorSteps / z.screwPitch;
  if (stepsPerSecZ > z.speedManualMove) stepsPerSecZ = z.speedManualMove;
  else if (stepsPerSecZ < minStepsPerSecZ) stepsPerSecZ = minStepsPerSecZ;
  float stepsPerSecA1 = gcodeFeedDuPerSec * a1.motorSteps / a1.screwPitch;
  float minStepsPerSecA1 = GCODE_FEED_MIN_DU_SEC * a1.motorSteps / a1.screwPitch;
  if (stepsPerSecA1 > a1.speedManualMove) stepsPerSecA1 = a1.speedManualMove;
  else if (stepsPerSecA1 < minStepsPerSecA1) stepsPerSecA1 = minStepsPerSecA1;
  float secX = absX / stepsPerSecX;
  float secZ = absZ / stepsPerSecZ;
  float secA1 = absA1 / stepsPerSecA1;
  float sec = a1.active ? max(max(secX, secZ), secA1) : max(secX, secZ);
  x.speedMax = sec > 0 ? absX / sec : x.speedManualMove;
  z.speedMax = sec > 0 ? absZ / sec : z.speedManualMove;
  a1.speedMax = sec > 0 ? absA1 / sec : a1.speedManualMove;
}

void gcodeWaitEpsilon(int epsilon) {
  while (abs(x.pendingPos) > epsilon || 
         abs(z.pendingPos) > epsilon || 
         abs(a1.pendingPos) > epsilon || 
         (SPINDLE_PAUSES_GCODE && getApproxRpm() < GCODE_MIN_RPM)) {
    taskYIELD();
  }
}

void gcodeWaitNear() {
  gcodeWaitEpsilon(GCODE_WAIT_EPSILON_STEPS);
}

void gcodeWaitStop() {
  gcodeWaitEpsilon(0);
}

// Rapid positioning / linear interpolation.
void G00_01(const String& command) {
  long xStart = x.pos;
  long zStart = z.pos;
  long a1Start = a1.pos;
  long xEnd = command.indexOf(x.name) >= 0 ? mmOrInchToAbsolutePos(&x, getFloat(command, x.name)) : xStart;
  long zEnd = command.indexOf(z.name) >= 0 ? mmOrInchToAbsolutePos(&z, getFloat(command, z.name)) : zStart;
  long a1End = command.indexOf(a1.name) >= 0 ? mmOrInchToAbsolutePos(&a1, getFloat(command, a1.name)) : a1Start;
  long xDiff = xEnd - xStart;
  long zDiff = zEnd - zStart;
  long a1Diff = a1End - a1Start;
  updateAxisSpeeds(xDiff, zDiff, a1Diff);
  long chunks = round(max(max(abs(xDiff), abs(zDiff)), abs(a1Diff)) * LINEAR_INTERPOLATION_PRECISION);
  for (long i = 0; i < chunks; i++) {
    if (!isOn) return;
    float scale = i / float(chunks);
    stepToContinuous(&x, xStart + xDiff * scale);
    stepToContinuous(&z, zStart + zDiff * scale);
    if (a1.active) stepToContinuous(&a1, a1Start + a1Diff * scale);
    gcodeWaitNear();
  }
  // To avoid any rounding error, move to precise position.
  stepToFinal(&x, xEnd);
  stepToFinal(&z, zEnd);
  if (a1.active) stepToFinal(&a1, a1End);
  gcodeWaitStop();
}

// --- G-Code File Management ---
int getGcodeProgramCount() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) {
    writeBuffer(&outBuffer, "FS Error: Could not open root");
    return 0;
  }
  int count = 0;
  File file = root.openNextFile();
  while (file) {
    if (!file.isDirectory()) {
      String filename = String(file.name());
      if (filename.endsWith(".gcode") || filename.endsWith(".nc")) {
        count++;
      }
    }
    file.close();
    file = root.openNextFile();
  }
  root.close();
  return count;
}

String readGcodeProgram(const String& name) {
  // Ensure we have the right path
  String path = name;
  if (!path.startsWith("/")) path = "/" + path;
  
  // Try common extensions if name doesn't have one
  if (!path.endsWith(".gcode") && !path.endsWith(".nc")) {
     path += ".gcode"; 
  }

  File file = LittleFS.open(path, "r");
  if (!file) return "";

  // SAFETY: Don't read more than 20KB into a String
  if (file.size() > 20480) {
    file.close();
    return "Error: File too large to preview";
  }

  String result = "";
  result.reserve(file.size());
  while (file.available()) {
    result += (char)file.read(); // Simple char-by-char read is safer for strings
  }
  
  file.close();
  return result;
}

String getCurrentGcodeProgramName() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) {
    writeBuffer(&outBuffer, "FS Error: Failed to open root");
    return "Disk Error";
  }
  int count = 0;
  File file = root.openNextFile();
  while (file) {
    String filename = String(file.name());
    //file.close();
    if (filename.endsWith(".gcode") || filename.endsWith(".nc")) {
      if (count == gcodeProgramIndex) {
        file.close(); // Close the file handle immediately
        // Remove leading "/" if LittleFS adds it
        if (filename.startsWith("/")) filename = filename.substring(1);

        // Strip the extension for a cleaner LCD look
        if (filename.endsWith(".gcode")) return filename.substring(0, filename.length() - 6);
        if (filename.endsWith(".nc")) return filename.substring(0, filename.length() - 3);
        
        return filename;
      }
      count++;
    }
    file.close();
    file = root.openNextFile();
  }
  return "Not Found";
}

bool handleGcode(const String& command) {
  int op = getInt(command, 'G');
  if (op == 0 || op == 1) { 
    G00_01(command);
  } else if (op == 20 || op == 21) {
    setMeasure(op == 20 ? MEASURE_INCH : MEASURE_METRIC);
  } else if (op == 90 || op == 91) {
    gcodeAbsolutePositioning = op == 90;
  } else if (op == 94) {
    // no-op feed per minute
  } else if (op == 18) {
    // no-op ZX plane selection 
  } else {
    logGcodeError("error: unsupported command ", command);
    return false;
  }
  return true;
}

bool handleMcode(const String& command) {
  int op = getInt(command, 'M');
  if (op == 0 || op == 1 || op == 2 || op == 30) {
    setIsOnFromTask(false); // End of program
    /*stopSpindle();          // Safety: stop spindle at end of program
  } else if (op == 3) {     // M3: Spindle CW
    startSpindleCW();
  } else if (op == 4) {     // M4: Spindle CCW
    startSpindleCCW();
  } else if (op == 5) {     // M5: Spindle Stop
    stopSpindle();*/
  } else {
    setIsOnFromTask(false);
    writeBuffer(&outBuffer, "error: unsupported command ");
    writeBuffer(&outBuffer, command);
    writeBuffer(&outBuffer, "\n");
    return false;
  }
  return true;
}

bool handleGcodeCommand(String command) {
  command.trim();
  if (command.length() == 0) return false;

  // Trim N.. prefix.
  char code = command.charAt(0);
  int spaceIndex = command.indexOf(' ');
  if (code == 'N' && spaceIndex > 0) {
    command = command.substring(spaceIndex + 1);
    code = command.charAt(0);
  }

  // Update position for relative calculations right before performing them.
  z.gcodeRelativePos = gcodeAbsolutePositioning ? -z.originPos : z.pos;
  x.gcodeRelativePos = gcodeAbsolutePositioning ? -x.originPos : x.pos;
  a1.gcodeRelativePos = gcodeAbsolutePositioning ? -a1.originPos : a1.pos;

  setFeedRate(command);
  switch (code) {
    case 'G':
    case NAME_Z:
    case NAME_X:
    case NAME_A1: return handleGcode(command);
    case 'F': return true; // feed already handled above 
    case 'M': return handleMcode(command);
    case 'T': return true; // ignoring tool changes 
    default: 
      writeBuffer(&outBuffer, "error: unsupported command "); 
      writeBuffer(&outBuffer, code); 
      writeBuffer(&outBuffer, "\n"); 
      return false;
  }
  return false;
}

void handleGcodeAdd() {
  if (server.hasArg("name") && server.hasArg("gcode")) {
    gcodeSaveName = server.arg("name");
    gcodeSaveValue = server.arg("gcode");
    if (saveGcode()) {
      server.send(200, "text/plain", "G-code saved successfully");
    } else {
      server.send(500, "text/plain", "Failed to save G-code");
    }
  } else {
    server.send(400, "text/plain", "Missing parameters");
  }
}

void handleGcodeList() {
  String response = "";
  File root = LittleFS.open("/");
  if (root && root.isDirectory()) {
    File file = root.openNextFile();
    while (file) {
      String filename = String(file.name());
      if (filename.startsWith("/")) filename = filename.substring(1);

      // Handle both extensions
      if (filename.endsWith(".gcode") || filename.endsWith(".nc")) {
        response += filename + "\n"; // Send the FULL name to the web
      }
      file.close();
      file = root.openNextFile();
    }
  }
  server.send(200, "text/plain", response);
}

void handleGcodeGet() {
  if (server.hasArg("name")) {
    String gcode = readGcodeProgram(server.arg("name"));
    if (gcode != "") {
      server.send(200, "text/plain", gcode);
    } else {
      server.send(404, "text/plain", "G-code file not found");
    }
  } else {
    server.send(400, "text/plain", "Missing parameter: name");
  }
}

void handleGcodeRemove() {
  if (server.hasArg("name")) {
    if (removeGcodeByName(server.arg("name"))) {
      server.send(200, "text/plain", "G-code removed successfully");
    } else {
      server.send(500, "text/plain", "Failed to remove G-code");
    }
  } else {
    server.send(400, "text/plain", "Missing parameter: name");
  }
}

bool saveGcode() {
  gcodeSaveName.trim();
  if (gcodeSaveName.length() < 2) return false;

  String filename = gcodeSaveName;
  if (!filename.endsWith(".gcode") && !filename.endsWith(".nc")) {
    filename += ".gcode"; 
  }
  if (!filename.startsWith("/")) filename = "/" + filename;

  File file = LittleFS.open(filename, "w");
  if (!file) {
    logGcodeError("error: failed to open ", filename);
    return false;
  }
  file.print(gcodeSaveValue);
  file.close();
  writeBuffer(&outBuffer, "success: G-code saved\n");
  gcodeProgramCount = getGcodeProgramCount();
  return true;
}

bool removeGcodeByName(const String& name) {
  if (name.length() == 0) return false;

  String path = name;
  if (!path.startsWith("/")) path = "/" + path;

  if (!path.endsWith(".gcode") && !path.endsWith(".nc")) {
    if (LittleFS.exists(path + ".gcode")) {
      path += ".gcode";
    } else if (LittleFS.exists(path + ".nc")) {
      path += ".nc";
    } else {
      writeBuffer(&outBuffer, "error: file not found (tried .gcode and .nc)\n");
      return false;
    }
  }

  if (!LittleFS.exists(path)) {
    writeBuffer(&outBuffer, "error: file not found: " + path + "\n");
    return false;
  }

  if (!LittleFS.remove(path)) {
    writeBuffer(&outBuffer, "error: failed to delete " + path + "\n");
    return false;
  }

  writeBuffer(&outBuffer, "success: deleted " + path + "\n");

  gcodeProgramCount = getGcodeProgramCount(); 
  
  return true;
}

bool removeAllGcode() {
  File root = LittleFS.open("/");
  File file = root.openNextFile();
  while (file) {
    String filename = String(file.name());
    if (!filename.startsWith("/")) filename = "/" + filename;
    
    file.close(); // MUST close before removing
    
    if (filename.endsWith(".gcode") || filename.endsWith(".nc")) {
      LittleFS.remove(filename);
    }
    file = root.openNextFile();
  }
  gcodeProgramCount = getGcodeProgramCount();
  return true;
}

void logGcodeError(const char* msg, const String& detail = "") {
    // Send to Web if active
    writeBuffer(&outBuffer, msg);
    writeBuffer(&outBuffer, detail);
    writeBuffer(&outBuffer, "\n");
    
   
}

// --- The Main Task ---
void taskGcode(void *param) {
  while (emergencyStop == ESTOP_NONE) {
    if (mode != MODE_GCODE) {
      gcodeInitialized = false;
      if (activeGcodeFile) activeGcodeFile.close();
      isRunningFromFile = false;
    } else if (!gcodeInitialized) {
      gcodeInitialized = true;
      gcodeCommand = "";
      gcodeAbsolutePositioning = true;
      gcodeFeedDuPerSec = GCODE_FEED_DEFAULT_DU_SEC;
    }
    // Implementing a relevant subset of RS274 (Gcode) and GRBL (state management) covering basic use cases.
    char receivedChar = '\0';
    bool isWebSocket = false;
    if (isOn && isRunningFromFile && activeGcodeFile.available()) {
      receivedChar = (char)activeGcodeFile.read();
      gcodeProgramCharIndex++;
    } else if (bufferAvailable(&inBuffer)) {
      isWebSocket = true;
      receivedChar = shiftBuffer(&inBuffer);
    }

    int charCode = int(receivedChar);
    if (charCode > 0) {
      if (gcodeInBrace) {
        if (receivedChar == ')') gcodeInBrace = false;
      } else if (wsInKeycode) {
        if (charCode < 32) {
          if (wsKeycode == 0) {
            wsKeycode = keycodeCommand.toInt();
            writeBuffer(&outBuffer, String(wsKeycode));
            writeBuffer(&outBuffer, "\n");
          } else {
            writeBuffer(&outBuffer, "slower\n");
          }
          wsInKeycode = false;
          keycodeCommand = "";
        } else {
          keycodeCommand += receivedChar;
        }
      } else if (receivedChar == '(') {
        gcodeInBrace = true;
      } else if (receivedChar == ';') { // start of comment till end of line 
        gcodeInSemicolon = true;
      } else if (gcodeInSemicolon && charCode >= 32) {
        // Ignoring comment.
      } else if (receivedChar == '!') { // stop 
        setIsOnFromTask(false);
      } else if (receivedChar == '~') { // resume 
        setIsOnFromTask(true);
      } else if (receivedChar == '%') { // start/end marker 
        // Not using % markers in this implementation.
      } else if (receivedChar == '?') {
        String status = "<";
        status += (isOn ? "Run" : "Idle");
        status += "|WPos:";
        float div = (measure == MEASURE_METRIC) ? 10000.0 : 254000.0;
        // This now reflects your actual DRO Scales!
        status += String(getAxisPosDu(&x) / div, 3);
        status += ",0.000,";
        status += String(getAxisPosDu(&z) / div, 3);
        status += "|FS:";
        status += String(round(gcodeFeedDuPerSec * 60 / 10000.0));
        status += "," + String(getApproxRpm());
        status += "|Id:";
        status += "H" + String(HARDWARE_VERSION) + "V" + String(SOFTWARE_VERSION);
        status += ">";
        writeBuffer(&outBuffer, status); // Send to Web/Nextion
      } else if (gcodeInSave && receivedChar == '"') { // end of saved program ) 
        gcodeInSave = false;
        if (gcodeSaveName.length() == 0) {
          if (removeAllGcode()) writeBuffer(&outBuffer, "ok\n");
        } else if (gcodeSaveValue.length() > 1) {
          if (saveGcode()) writeBuffer(&outBuffer, "ok\n");
        } else if (gcodeSaveName.length() == 1) {
          writeBuffer(&outBuffer, "error: name must be at least 2 chars\n");
        } else {
          removeGcodeByName(gcodeSaveName);
        }
        gcodeSaveName = "";
        gcodeSaveValue = "";
      } else if (!gcodeInSave && receivedChar == '"') { // start of save program 
        gcodeInSave = true;
        gcodeInSaveFirstLine = true;
      } else if (gcodeInSaveFirstLine && receivedChar >= 32) {
        gcodeSaveName += receivedChar;
      } else if (gcodeInSaveFirstLine && receivedChar < 32) {
        gcodeInSaveFirstLine = false;
        writeBuffer(&outBuffer, "ok\n");
      } else if (gcodeInSave) {
        gcodeSaveValue += receivedChar;
        if (receivedChar < 32) {
          gcodeInBrace = false;
          gcodeInSemicolon = false;
          writeBuffer(&outBuffer, "ok\n");
        }
      } else if (isOn) {
        if (gcodeInBrace && charCode < 32) {
          writeBuffer(&outBuffer, "error: comment not closed\n");
          setIsOnFromTask(false);
        } else if (charCode < 32 && gcodeCommand.length() > 1) {
          if (handleGcodeCommand(gcodeCommand)) {
            if (isWebSocket) writeBuffer(&outBuffer, "ok\n");
          }
          gcodeCommand = "";
          gcodeInSemicolon = false;
        } else if (charCode < 32) {
          if (isWebSocket) writeBuffer(&outBuffer, "ok\n");
          gcodeCommand = "";
          gcodeInSemicolon = false;
        } else if (charCode >= 32 && (charCode == 'G' || charCode == 'M')) {
          // Split consequent G and M commands on one line.
          // No "ok" for commands in the middle of the line.
          handleGcodeCommand(gcodeCommand);
          gcodeCommand = receivedChar;
        } else if (charCode >= 32) {
          gcodeCommand += receivedChar;
        }
      } else if (receivedChar == '=') { // start of keycode command
        wsInKeycode = true;
        keycodeCommand = "";
      } else {
        // No character received, wait a bit
        vTaskDelay(pdMS_TO_TICKS(5));
      }
    }
    // --- AUTOMATIC FILE CLOSE AT END ---
    if (isRunningFromFile && !activeGcodeFile.available()) {
      activeGcodeFile.close();
      isRunningFromFile = false;
      setIsOnFromTask(false);
      writeBuffer(&outBuffer, "Program End\n");
    }
    vTaskDelay(1);
  }
  if (activeGcodeFile) activeGcodeFile.close();
  vTaskDelete(NULL);
}

//##### GCODE.CPP #####