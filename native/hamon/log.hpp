// Tiny thread-safe file logger: %LOCALAPPDATA%\HamonNative\hamon.log (truncated per load).
#pragma once

namespace hamon {
void LogInit();
void Log(const char* fmt, ...);
}
