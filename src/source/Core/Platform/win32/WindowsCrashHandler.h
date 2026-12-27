#pragma once

// Crash and hang reports on Windows, the counterpart of posix/PosixSignalHandlers.h: an access violation, a C++
// exception nobody caught or an abort used to close the game without a line in MuError.log.

#ifdef _WIN32

#include <filesystem>

namespace mu::platform
{
// Writes what ended the game into MuError.log (the exception, its address and the call stack as module+offset,
// which the build's PDB turns into function names) and a minidump, MuCrash.dmp, into `folder`. A main thread that
// finishes no frame for a while is logged once with where it stands, and MuHang.dmp is written.
// Call once, after mu::log::Init(), on the main thread.
void InstallCrashHandler(const std::filesystem::path& folder);

// The main thread is alive: IterateClient calls it every iteration.
void NoteMainThreadAlive();
} // namespace mu::platform

#endif // _WIN32
