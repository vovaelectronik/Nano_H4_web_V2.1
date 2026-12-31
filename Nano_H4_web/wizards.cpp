//##### WIZARDS.CPP #####
#include "wizards.h"
#include "config_setup.h"
#include "globals.h"
#include <Arduino.h>

// --- Global Data Instances ---
/*BoltWizardData boltWiz;
ConeWizardData coneWiz;
ShaftWizardData shaftWiz;
BallWizardData ballWiz;*/

//##### WIZARD BOLT #####
void modeBoltWizard() {
  if (z.movingManually || x.movingManually) return;

  // Absolute Coordinates (Relative to Start Zero)
  long zZero = 0; // Tip of Raw Stock
  long xZero = 0; // OD of Raw Stock
  // PHASE 0: SETUP CALCULATION
  if (boltWiz.phase == 0) { 
    // Just waiting for the user to press ON to start Phase 1
    if (isOn) {
      // --- VALIDATION CHECK ---
      bool valid = false;
      if (boltWiz.isInternal) { // INTERNAL: Raw must be <= Target
        if (boltWiz.rawDiam <= boltWiz.targetDiam) valid = true;
      } else { // EXTERNAL: Raw must be >= Target
        if (boltWiz.rawDiam >= boltWiz.targetDiam) valid = true;
      }

      if (!valid) {
        setIsOnFromLoop(false); 
        beep(); beep();
        return;
      }

      auxForward = !boltWiz.isInternal; // Bolt (Ext) = Forward, Nut (Int) = Backward
      opDuprSign = 1;  // Standard Turning Direction R->L
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      // Set Z Stops (Virtual)
      // Start at 0, Move to Length
      long zLenSteps = boltWiz.length * z.motorSteps / z.screwPitch; // End
      z.rightStop = zZero; // Start Z, R->L
      z.leftStop = zLenSteps;

      // Set X Stops
      long turnDepth = abs(boltWiz.rawDiam - boltWiz.targetDiam) / 2;
      long xDepthSteps = turnDepth * x.motorSteps / x.screwPitch;

      if (boltWiz.isInternal) { // INTERNAL (Nut): Cut Outwards
        x.leftStop = xZero;         // Start (Inner)          
        x.rightStop = -xDepthSteps; // End (Outer)
      } else { // EXTERNAL (Bolt): Cut Inwards
        x.rightStop = xZero;        // Start (Outer)         
        x.leftStop = xDepthSteps;   // End (Inner)
      }

      // Calculate Passes
      if (boltWiz.maxCut < 100) boltWiz.maxCut = 100; // Safety: ensure maxCut is at least 0.01mm
      turnPasses = (turnDepth + boltWiz.maxCut -1) / boltWiz.maxCut;  
      if (turnPasses < 1) turnPasses = 1;

      boltWiz.phase = 1;
      opIndex = 0;
      opSubIndex = 0;
    }
    return;
  // --- PHASE 1: TURNING / BORING ---  
  } else if (boltWiz.phase == 1) { 
    forceWizardAutoCycle = true; // <--- Override Manual Wait
    // Reuse the robust turning logic
    modeTurn(&z, &x);
    forceWizardAutoCycle = false; // Reset
    // Check if modeTurn finished (it sets isOn to false when done)
    if (!isOn) {
      boltWiz.phase = 2; // Move to Tool Change
      beep();
    }
  // --- PHASE 2: TOOL CHANGE / RE-ZERO AXIS!! ---
  } else if (boltWiz.phase == 2) { // Machine is OFF.
    if (isOn) {
      // Configure Globals
      auxForward = !boltWiz.isInternal; // Bolt (Ext) = Forward, Nut (Int) = Backward
      if (boltWiz.isLeftHand) {
          dupr = -boltWiz.pitch;
          opDuprSign = -1;
      } else {
          dupr = boltWiz.pitch;
          opDuprSign = 1;
      }
      
      // Calculate Thread Length with Offset
      // e.g. 2.0mm offset (20000 du)
      long threadOffset = 20000; // 2 mm
      long safeThreadLength = boltWiz.length - threadOffset;
      
      // Safety: Don't allow negative length
      if (safeThreadLength < 0) safeThreadLength = 0;

      // Set Z Stops (Same as Phase 0)
      long zLenSteps = safeThreadLength  * z.motorSteps / z.screwPitch;

      if (boltWiz.isLeftHand) { // Nut
        z.leftStop = 0; // not zZero due to Tool Change!!!
        z.rightStop = -zLenSteps;
      } else { // Bolt
        z.rightStop = 0; // not zZero due to Tool Change!!!
        z.leftStop = zLenSteps;
      }
      // Set X Stops
      long threadDepth = getThreadDepthDu(); // Always returns positive distance
      long xDepthSteps = threadDepth * x.motorSteps / x.screwPitch;

      if (boltWiz.isInternal) { // INTERNAL (Nut): Cut Outwards
        x.leftStop = 0; // not xZero due to Tool Change!!!
        x.rightStop = -xDepthSteps; // Note the negative sign for Outward
      } else { // EXTERNAL (Bolt): Cut Inwards
        x.rightStop = 0; // not xZero due to Tool Change!!!
        x.leftStop = xDepthSteps;
      }

      // Threading usually needs lighter cuts than turning.
      // Let's use maxCut / 3, or a fixed minimum.
      long threadCut = boltWiz.maxCut / 2; 
      if (threadCut < 500) threadCut = 500; // Min 0.05mm
      turnPasses = (threadDepth + threadCut - 1) / threadCut;
      if (turnPasses < 1) turnPasses = 1;

      // Initialize Cycle
      boltWiz.phase = 3;
      opIndex = 0;
      opSubIndex = 0;
    }
  // --- PHASE 3: THREADING ---  
  } else if (boltWiz.phase == 3) { // Logic: Run a Threading Cycle
    // modeTurn will now behave like modeThread because we updated the checks
    modeTurn(&z, &x);
    if (!isOn) {
      boltWiz.phase = 4; // Done
      beep();
    }
  // --- PHASE 4: COMPLETE / CLEANUP ---
  } else if (boltWiz.phase == 4) {
    // RESTORE FROM PROTECTED MEMORY (Instead of LONG_MAX)
    z.leftStop = z.stdLeftStop;
    z.rightStop = z.stdRightStop;
    x.leftStop = x.stdLeftStop;
    x.rightStop = x.stdRightStop;
    // We stay in Phase 4 forever until the user changes Mode manually.
    // This prevents the wizard from restarting or looping.
    return;
  }
}

//##### WIZARD SHAFT (TURN) #####
void modeShaftWizard() {
  if (z.movingManually || x.movingManually) return;

  // Absolute Coordinates (Relative to Start Zero)
  long zZero = 0; // Tip of Raw Stock
  long xZero = 0; // OD of Raw Stock
  // --- PHASE 0: SETUP STEP 1 ---
  if (shaftWiz.phase == 0) {
    if (isOn) {
      // --- VALIDATION CHECK ---      
      bool validTarget1 = false;
      bool validTarget2 = false;
      bool validLength = false;

      if (shaftWiz.isInternal) { // BORE
         // Raw <= Tgt1 <= Tgt2 (Getting bigger)
        if (shaftWiz.rawDiam <= shaftWiz.target1Diam) validTarget1 = true;
        if (shaftWiz.target1Diam <= shaftWiz.target2Diam) validTarget2 = true;
      } else { // SHAFT
        // Raw >= Tgt1 >= Tgt2 (Getting smaller)
        if (shaftWiz.rawDiam >= shaftWiz.target1Diam) validTarget1 = true;
        if (shaftWiz.target1Diam >= shaftWiz.target2Diam) validTarget2 = true;
      }

      if (shaftWiz.length1 >= shaftWiz.length2) validLength = true;

      if (!validTarget1 || !validTarget2 || !validLength) {
        setIsOnFromLoop(false); 
        beep(); beep();
        return;
      }
      auxForward = !shaftWiz.isInternal; 
      opDuprSign = 1;  // Standard Turning Direction R->L
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      // Set Z Stops (Virtual)
      // Start at 0, Move to Length
      long zLen1Steps = shaftWiz.length1 * z.motorSteps / z.screwPitch; // End
      z.rightStop = zZero; // Start Z, R->L
      z.leftStop = zLen1Steps;

      // Set X Stops
      long turnDepth = abs(shaftWiz.rawDiam - shaftWiz.target1Diam) / 2;
      long xDepthSteps = turnDepth * x.motorSteps / x.screwPitch;

      if (shaftWiz.isInternal) { // INTERNAL (Nut): Cut Outwards
        x.leftStop = xZero;             // Start (Inner)          
        x.rightStop = -xDepthSteps; // End (Outer)
      } else { // EXTERNAL (Bolt): Cut Inwards
        x.rightStop = xZero;            // Start (Outer)         
        x.leftStop = xDepthSteps;   // End (Inner)
      }

      // Calculate Passes
      if (shaftWiz.maxCut < 100) shaftWiz.maxCut = 100; // Safety: ensure maxCut is at least 0.01mm
      turnPasses = (turnDepth + shaftWiz.maxCut - 1) / shaftWiz.maxCut;
      if (turnPasses < 1) turnPasses = 1;

      shaftWiz.phase = 1;
      opIndex = 0; 
      opSubIndex = 0;
    }
    return;
  // --- PHASE 1: TURN STEP 1 ---
  } else if (shaftWiz.phase == 1) {
    forceWizardAutoCycle = true;
    modeTurn(&z, &x);
    forceWizardAutoCycle = false;
    if (!isOn) {
      shaftWiz.phase = 2;
      beep(); 
      // Note: Machine stops here. User must press ON to start Step 2.
    }
  // --- PHASE 2: SETUP STEP 2 ---
  } else if (shaftWiz.phase == 2) {
    if (isOn) {
      auxForward = !shaftWiz.isInternal; 
      opDuprSign = 1;  // Standard Turning Direction R->L
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      long zLen2Steps = shaftWiz.length2 * z.motorSteps / z.screwPitch; // End
      // Z: 0 -> Length2 (Tip)
      z.rightStop = zZero;
      z.leftStop = zLen2Steps;
          
      // Set X Stops (Start at Tgt1, End at Tgt2)
      // Note: X=0 refers to Raw Stock Surface.
      
      long depth1Steps = (abs(shaftWiz.rawDiam - shaftWiz.target1Diam) / 2) * x.motorSteps / x.screwPitch;
      long depth2Steps = (abs(shaftWiz.rawDiam - shaftWiz.target2Diam) / 2) * x.motorSteps / x.screwPitch;
          
      if (shaftWiz.isInternal) { // BORE
        x.leftStop  = depth1Steps; // Start (Inner)
        x.rightStop = -depth2Steps; // End (Outer)
      } else { // SHAFT
        x.rightStop = depth1Steps; // Start (Outer)
        x.leftStop  = depth2Steps; // End (Inner)
      }

      // Calculate Passes
      long diff = abs(shaftWiz.target1Diam - shaftWiz.target2Diam) / 2;
      turnPasses = (diff + shaftWiz.maxCut - 1) / shaftWiz.maxCut;
      if (turnPasses < 1) turnPasses = 1;

      shaftWiz.phase = 3;
      opIndex = 0; 
      opSubIndex = 0;
    }
  // --- PHASE 3: TURN STEP 2 ---
  } else if (shaftWiz.phase == 3) {
    forceWizardAutoCycle = true;
    modeTurn(&z, &x);
    forceWizardAutoCycle = false;
    if (!isOn) {
      shaftWiz.phase = 4; // Done
      beep(); beep();
    }
  // --- PHASE 4: CLEANUP ---
  } else if (shaftWiz.phase == 4) {
    // RESTORE FROM PROTECTED MEMORY (Instead of LONG_MAX)
    z.leftStop = z.stdLeftStop;
    z.rightStop = z.stdRightStop;
    x.leftStop = x.stdLeftStop;
    x.rightStop = x.stdRightStop;
    // We stay in Phase 4 forever until the user changes Mode manually.
    // This prevents the wizard from restarting or looping.
    return;
  }
}

//##### WIZARD CONE #####
void modeConeWizard() {
  if (z.movingManually || x.movingManually) return;

  // Absolute Coordinates (Relative to Start Zero)
  long zZero = 0; // Tip of Raw Stock
  long xZero = 0; // OD of Raw Stock
  // --- DEFINE GEOMETRY ---
  long turnDepth = abs(coneWiz.rawDiam - coneWiz.bigDiam) / 2;
  
  // Calculate Cone Depth based on Ratio
  float currentRatio = 0.0;
  if (optionConePreset && coneWiz.ratioIndex != 0) { // Use Preset
    currentRatio = coneOptions[coneWiz.ratioIndex].ratio;
  } else { // Use Manual Value (if Manual Mode OR if Preset is CUST)
    currentRatio = (float)coneWiz.customRatio / prec.coneDivisor;
  }
  //float currentRatio = optionConePreset ? coneOptions[coneWiz.ratioIndex].ratio : ((float)coneWiz.customRatio / prec.coneDivisor);
  long coneDepthMM = round((float)coneWiz.coneLength * currentRatio / 2.0); 
  
  // Convert to Steps
  long xDepthSteps = turnDepth * x.motorSteps / x.screwPitch;
  long coneDepthSteps = coneDepthMM * x.motorSteps / x.screwPitch;
  long zTurnLenSteps = coneWiz.turnLength * z.motorSteps / z.screwPitch;
  long zConeLenSteps = coneWiz.coneLength * z.motorSteps / z.screwPitch;

  // --- PHASE 0: CALCULATION & SETUP ---
  if (coneWiz.phase == 0) { 
    if (isOn) {
      // --- VALIDATION CHECK ---
      bool valid = false;
      if (coneWiz.isInternal) { // INTERNAL (Socket): Raw must be <= Large
        if (coneWiz.rawDiam <= coneWiz.bigDiam) valid = true;
      } else { // EXTERNAL (Plug): Raw must be >= Large
        if (coneWiz.rawDiam >= coneWiz.bigDiam) valid = true;
      }
      if (coneWiz.turnLength < coneWiz.coneLength) valid = false;
      if (!valid) {
        setIsOnFromLoop(false); 
        beep(); beep();
        return;
      }
      // Configure Direction
      // Note: Wizard always assumes External R->L for simplicity unless customized
      auxForward = !coneWiz.isInternal; // Plug (Ext) = Forward, Socket (Int) = Backward
      opDuprSign = 1; // Standard Turning Direction R->L
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      // Set Ratio
      if (optionConePreset) { // Load ratio from the preset list
        coneRatio = coneOptions[coneWiz.ratioIndex].ratio;
      } else { // Manual entry
        coneRatio = (float)coneWiz.customRatio / prec.coneDivisor;
      }
      // Decide Path
      if (turnDepth > 100) { // If there is material to remove (>0.01mm)
        // Set Z Stops
        z.rightStop = zZero;
        z.leftStop = zTurnLenSteps; 
        // Set X Stops (Cylinder)
        if (coneWiz.isInternal) { // Socket (Int)
          x.leftStop = xZero;             // Start (Inner)
          x.rightStop = -xDepthSteps;  // End (Outer)
        } else { // Plug (Ext)
          x.rightStop = xZero;            // Start (Outer)
          x.leftStop = xDepthSteps;   // End (Inner)         
        }

        // Calculate Passes
        if (coneWiz.maxCut < 100) coneWiz.maxCut = 100;
        turnPasses = (turnDepth + coneWiz.maxCut - 1) / coneWiz.maxCut;
        if (turnPasses < 1) turnPasses = 1;

        coneWiz.phase = 1;
        opIndex = 0;
        opSubIndex = 0;
        return;
      } else {
        coneWiz.phase = 2; // Skip straight to Cone Setup
        // Force a pause so user knows what happened
        setIsOnFromLoop(false);
        return; 
      }
    }
   // --- PHASE 1: TURN CYLINDER ---  
  } else if (coneWiz.phase == 1) { 
    forceWizardAutoCycle = true; // <--- Override Manual Wait
    modeTurn(&z, &x);
    forceWizardAutoCycle = false; // Rese
    if (!isOn) {
      coneWiz.phase = 2; // Move to Cone Setup
      beep();
    }
  // --- PHASE 2: CONE SETUP / TOOL CHANGE ---  
  } else if (coneWiz.phase == 2) { 
    if (isOn) {
      auxForward = !coneWiz.isInternal; // Plug (Ext) = Forward, Socket (Int) = Backward 
      opDuprSign = 1;    // R->L (Continue Towards Chuck
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      // Z Stops: Same as Phase 0 (0 to Length)
      z.rightStop = zZero; // Start Z, R->L
      z.leftStop = zConeLenSteps;

      // Set X Stops (Cone)
      // Start = Where cylinder cut ended (xDepthSteps)
      // End = Start + Cone Depth
      // Start = Where cylinder cut ended. Ext is positive, Int is negative.
      long startSteps = coneWiz.isInternal ? -xDepthSteps : xDepthSteps;
      long endSteps = coneWiz.isInternal ? (-xDepthSteps - coneDepthSteps) : (xDepthSteps + coneDepthSteps);

      if (coneWiz.isInternal) { // Internal
        x.leftStop = startSteps;  // Start (Inner)
        x.rightStop = endSteps;   // End (Outer)
      } else { // External
        x.rightStop = startSteps; // Start (Outer)
        x.leftStop = endSteps;    // End (Inner)
      }
      // Update Ratio Global
      coneRatio = currentRatio;
      // Calculate Turning Passes
      if (coneWiz.maxCut < 100) coneWiz.maxCut = 100;
      turnPasses = (coneDepthMM + coneWiz.maxCut - 1) / coneWiz.maxCut;
      if (turnPasses < 1) turnPasses = 1;

      coneWiz.phase = 3;
      opIndex = 0;
      opSubIndex = 0;
    }
  // --- PHASE 3: TURN CONE ---  
  } else if (coneWiz.phase == 3) { 
    forceWizardAutoCycle = true; // <--- Override Manual Wait 
    modeCone(); 
    forceWizardAutoCycle = false; // Reset
    if (!isOn) {
      coneWiz.phase = 4; // Done
      beep(); beep();
    }
  // --- PHASE 4: COMPLETE / CLEANUP ---
  } else if (coneWiz.phase == 4) {
    // RESTORE FROM PROTECTED MEMORY (Instead of LONG_MAX)
    z.leftStop = z.stdLeftStop;
    z.rightStop = z.stdRightStop;
    x.leftStop = x.stdLeftStop;
    x.rightStop = x.stdRightStop;
    // We stay in Phase 4 forever until the user changes Mode manually.
    // This prevents the wizard from restarting or looping.
    return;
  }
}

//##### WIZARD BALL #####
void modeBallWizard() {
  if (z.movingManually || x.movingManually) return;

  // --- DEFINE GEOMETRY ---
  long rawRad = ballWiz.rawDiam / 2;
  long ballRad = ballWiz.ballDiam / 2;
  long stemRad = ballWiz.stemDiam / 2;
  // Depths (In steps from X=0)
  long ballDepth = rawRad - ballRad;
  long stemDepth = rawRad - stemRad;
  long fullDepth = rawRad;
  long ballDepthSteps = ballDepth * x.motorSteps / x.screwPitch;
  long stemDepthSteps = stemDepth * x.motorSteps / x.screwPitch;
  long fullDepthSteps = fullDepth * x.motorSteps / x.screwPitch; // Centerline
  // Z positions (In steps from Z=0)
  long zRadiusSteps = ballRad * z.motorSteps / z.screwPitch;
  long zClearanceSteps = (ballRad + ballWiz.toolWidth + 5000) * z.motorSteps / z.screwPitch; // +0.5mm safety
  // Need to shift Tool to use right edge for cutting left Ball
  long zToolOffsetSteps = ballWiz.toolWidth * z.motorSteps / z.screwPitch; 
  long zZero = 0;
  long xZero = 0; 

  // --- PHASE 0: SETUP ---
  if (ballWiz.phase == 0) { 
    if (isOn) {
      // --- VALIDATION CHECK ---
      bool validBall = false;
      bool validStem = false;
      if (ballWiz.ballDiam <= ballWiz.rawDiam) validBall = true;
      if (ballWiz.stemDiam <= ballWiz.ballDiam) validStem = true;

      if (!validBall || !validStem) {
        setIsOnFromLoop(false); 
        beep(); beep();
        return;
      }
      
      if (ballDepth > 100) { 
        // Setup Phase 1: Turn Cylinder
        auxForward = true; // External
        opDuprSign = 1;    // R->L (Towards Chuck)
        dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
        opDupr = dupr;      // Sync the safety variable
        
        z.rightStop = zZero;
        z.leftStop = zRadiusSteps + zClearanceSteps;
        
        x.rightStop = xZero;
        x.leftStop = ballDepthSteps;

        // Calculate Turning Passes
        if (ballWiz.maxCut < 100) ballWiz.maxCut = 100;
        turnPasses = (ballDepth + ballWiz.maxCut - 1) / ballWiz.maxCut;
        if (turnPasses < 1) turnPasses = 1;        

        ballWiz.phase = 1;
        opIndex = 0; 
        opSubIndex = 0;
        return;
      } else {
        ballWiz.phase = 2; // Skip to Right Ball
      }
    }
  // --- PHASE 1: TURN CYLINDER ---  
  } else if (ballWiz.phase == 1) {
    forceWizardAutoCycle = true; // <--- Override Manual Wait 
    modeTurn(&z, &x);
    forceWizardAutoCycle = false; // Reset
    if (!isOn) { 
      ballWiz.phase = 2; 
      beep(); 
    }
  // --- PHASE 2: RIGHT BALL SETUP (Front Hemi) --- 
  } else if (ballWiz.phase == 2) { 
    if (isOn) {
      auxForward = true;  // Convex Logic
      ellipseShape = 0; // Force SPHERE Math
      opDuprSign = -1;    // L->R (Towards Tailstock)
      dupr = -duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      // Z: Raw Radius -> Center
      z.rightStop = zZero;      // End (Right)
      z.leftStop  = zRadiusSteps; // Start (Left)

      // X: BallDepth -> FullDepth (OD -> Tip)
      // Moving Inward L->R
      x.rightStop = ballDepthSteps;
      x.leftStop = fullDepthSteps;

      // Calculate Turning Passes
      if (ballWiz.maxCut < 100) ballWiz.maxCut = 100;
      turnPasses = (ballRad + ballWiz.maxCut - 1) / ballWiz.maxCut;
      if (turnPasses < 1) turnPasses = 1;

      ballWiz.phase = 3;
      opIndex = 0; 
      opSubIndex = 0;
    }
  // --- PHASE 3: RIGHT BALL CUT ---
  } else if (ballWiz.phase == 3) {
    forceWizardAutoCycle = true; // <--- Override Manual Wait 
    modeEllipse(&z, &x);
    forceWizardAutoCycle = false; // Reset
    if (!isOn) {
      ballWiz.phase = 4; // Done
      beep();
    }
  // --- PHASE 4: NECK SETUP (Clearance for Back) ---
  } else if (ballWiz.phase == 4) { 
    if (isOn) {
      auxForward = true; // External
      opDuprSign = 1;    // R->L (Towards Chuck)
      dupr = duprWizard; // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      long xStart = -ballDepthSteps; // negative value for relative move
      long zStart = zClearanceSteps; // from Tip (zZeroAbs)
      // Stay at Clearance Z
      z.rightStop = zStart;
      z.leftStop = zStart;
      // Move X to Zero Position
      x.speedMax = x.speedManualMove;
      stepToFinal(&x, xStart);      
      // Move Z to Cutting Position
      z.speedMax = z.speedManualMove;
      stepToFinal(&z, zStart);
      // Wait for Arrival
      if (z.pos == zClearanceSteps) {
        // Cut X from Ball Depth to Stem Depth
        x.rightStop = xStart; // Start
        x.leftStop = xStart + stemDepthSteps;  // End 

        // Calculate Turning Passes
        if (ballWiz.maxCut < 100) ballWiz.maxCut = 100;
        turnPasses = (stemDepth + ballWiz.maxCut - 1) / ballWiz.maxCut;
        if (turnPasses < 1) turnPasses = 1;

        ballWiz.phase = 5;
        opIndex = 0; 
        opSubIndex = 0;
      } else {
        // DO NOT advance phase yet!
        return; 
      }
    }
  // --- PHASE 5: EXECUTE NECK (GROOVE) ---  
  } else if (ballWiz.phase == 5) {
    forceWizardAutoCycle = true; // <--- Override Manual Wait 
    modeCut();
    forceWizardAutoCycle = false; // Reset
    if (!isOn) { 
      ballWiz.phase = 6; 
      beep();
    }
  // --- PHASE 6: LEFT BALL SETUP (Back Hemi) ---
  } else if (ballWiz.phase == 6) {
    if (isOn) {
      auxForward = true;  // Convex Logic 
      ellipseShape = 0; // Force SPHERE Math
      opDuprSign = 1;     // R->L (Continue Towards Chuck)
      dupr = duprWizard;  // Turning Feed: 0.1mm (1000 du)
      opDupr = dupr;      // Sync the safety variable

      long xStart = ballDepthSteps;
      long zStart = -zClearanceSteps; // negative value for relative move

      // Move Z to Start Position
      z.speedMax = z.speedManualMove;
      stepToFinal(&z, zStart);
      // Move X to Start Position
      x.speedMax = x.speedManualMove;
      stepToFinal(&x, xStart);
      
      // Z: Radius -> Stem Intersection
      z.rightStop = zStart + zToolOffsetSteps;  // Start (Right) 
      z.leftStop  = zStart + zRadiusSteps + zToolOffsetSteps; // End (Left

      // X: BallDepth -> FullDepth
      x.rightStop = xStart;
      x.leftStop  = fullDepthSteps;

      // Calculate Turning Passes
      if (ballWiz.maxCut < 100) ballWiz.maxCut = 100;
      turnPasses = (ballRad + ballWiz.maxCut - 1) / ballWiz.maxCut;
      if (turnPasses < 1) turnPasses = 1;

      ballWiz.phase = 7;
      opIndex = 0; 
      opSubIndex = 0;
    }
  // --- PHASE 7: LEFT BALL CUT ---  
  } else if (ballWiz.phase == 7) {
    forceWizardAutoCycle = true; // <--- Override Manual Wait 
    modeEllipse(&z, &x);
    forceWizardAutoCycle = false; // Reset
    if (!isOn) {
      ballWiz.phase = 8; // Done
      beep();
    }
  // --- PHASE 8: COMPLETE / CLEANUP ---
  } else if (ballWiz.phase == 8) {
    // RESTORE FROM PROTECTED MEMORY (Instead of LONG_MAX)
    z.leftStop = z.stdLeftStop;
    z.rightStop = z.stdRightStop;
    x.leftStop = x.stdLeftStop;
    x.rightStop = x.stdRightStop;
    // We stay in Phase 8 forever until the user changes Mode manually.
    // This prevents the wizard from restarting or looping.
    return;
  }
}
//##### WIZARDS.CPP #####