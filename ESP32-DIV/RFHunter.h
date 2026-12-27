#pragma once

class TFT_eSPI;

// Exclusive, receive-only RF measurement screen. Returns only by restarting.
// Caller must first suspend background radio tasks and enter foreground mode.
[[noreturn]] void runRFHunter(TFT_eSPI& screen);
