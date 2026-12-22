#pragma once

#if defined(__ANDROID__)

namespace Core::Platform::Android
{
// Keeps the calling thread (the game's, which draws every frame) to the phone's fast cores; logs where it runs.
void KeepToFastestCores();
} // namespace Core::Platform::Android

#endif
