#include "BoardConfig.h"
#include "gps.h"

// The ESP 2.1 board has no GPS. Keep the public symbols available without
// starting UART, reserving buffers, or performing any GPS-related work.
// The original driver remains intact and is excluded only in this profile.
#if defined(MK_SIGNAL_GPS_PRESENT) && !MK_SIGNAL_GPS_PRESENT
namespace GpsSatelliteScanner {
void prepareDisplayBuffer() {}
void session() {}
}
namespace GpsWardriver {
void session() {}
void stopBackgroundIfRunning() {}
bool statusBarGpsIconActive() { return false; }
void clearSessionRetry() {}
bool consumeSessionRetry() { return false; }
}
#endif
