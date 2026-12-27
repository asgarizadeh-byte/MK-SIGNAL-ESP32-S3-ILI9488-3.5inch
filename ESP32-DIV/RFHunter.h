#pragma once

class TFT_eSPI;

// The Tools dispatcher supplies the calibrated touch and existing buzzer.
// Do not create a second SPI/touch driver or change the global touch profile.
struct RFHunterIO {
  bool (*readXY)(int&, int&);
  bool (*touchDown)();
  void (*beep)();
  void (*stopSound)();
  void (*pollSound)();
};

// Caller pauses background work first. Leaving this mode requires a restart.
[[noreturn]] void runRFHunter(TFT_eSPI& screen, const RFHunterIO& io);
