#include "stdafx.h"
#include "Core/Platform/win32/WindowsCrashHandler.h"

#ifdef _WIN32

#include <windows.h>
// After windows.h: the minidump types. dbghelp.dll itself is loaded at install, not linked.
#include <dbghelp.h>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <memory>
#include <string>
#include <thread>

#include "Core/Utilities/Log/MuLogger.h"

namespace mu::platform
{
namespace
{
// Frames of a call stack written to the log.
constexpr USHORT MaxStackFrames = 48;
// Stack kept for the crash report when the main thread overflows its stack.
constexpr ULONG StackOverflowReserve = 64 * 1024;
// A main thread without a finished frame for this long is reported as hanging; a map load runs a few steps a frame,
// so only a step, a modal dialog or a debugger stops it that long.
constexpr ULONGLONG HangAfterMs = 20'000;
constexpr DWORD WatchIntervalMs = 1'000;
constexpr size_t AddressTextSize = 320;

using MiniDumpWriteDumpFn = BOOL(WINAPI*)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                          PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);

MiniDumpWriteDumpFn s_writeDump = nullptr;
std::wstring s_crashDumpPath;
std::wstring s_hangDumpPath;
std::atomic<bool> s_crashed{false};
std::atomic<ULONGLONG> s_lastBeatMs{0};
HANDLE s_mainThread = nullptr;

// "Main.exe+0x1a2b3c": the module and the offset, which the module's PDB turns into a function and a line.
void DescribeAddress(const void* address, char (&text)[AddressTextSize])
{
    HMODULE module = nullptr;
    const DWORD flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
    if (GetModuleHandleExA(flags, static_cast<LPCSTR>(address), &module) == FALSE || module == nullptr)
    {
        std::snprintf(text, sizeof(text), "0x%p", address);
        return;
    }
    char path[MAX_PATH] = {};
    GetModuleFileNameA(module, path, MAX_PATH);
    const char* name = std::strrchr(path, '\\');
    name = name != nullptr ? name + 1 : path;
    const auto offset =
        static_cast<unsigned long long>(static_cast<const char*>(address) - reinterpret_cast<const char*>(module));
    std::snprintf(text, sizeof(text), "%s+0x%llx", name, offset);
}

// The calling thread's stack; called from the exception filter it reaches the faulting code through the exception
// dispatch.
void LogStack(const char* tag)
{
    void* frames[MaxStackFrames] = {};
    const USHORT count = RtlCaptureStackBackTrace(0, MaxStackFrames, frames, nullptr);
    const auto log = mu::log::Get("core");
    for (USHORT i = 0; i < count; ++i)
    {
        char where[AddressTextSize];
        DescribeAddress(frames[i], where);
        log->critical("{}: #{} {}", tag, i, where);
    }
}

void WriteDump(const std::wstring& path, EXCEPTION_POINTERS* exception, DWORD threadId)
{
    if (s_writeDump == nullptr || path.empty())
        return;
    const HANDLE file =
        CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    MINIDUMP_EXCEPTION_INFORMATION information = {};
    information.ThreadId = threadId;
    information.ExceptionPointers = exception;
    information.ClientPointers = FALSE;
    const BOOL written = s_writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal,
                                     exception != nullptr ? &information : nullptr, nullptr, nullptr);
    CloseHandle(file);
    mu::log::Get("core")->critical("CRASH: minidump {}", written != FALSE ? "written next to this log" : "failed");
}

const char* AccessKind(ULONG_PTR kind)
{
    constexpr ULONG_PTR Write = 1;
    constexpr ULONG_PTR Execute = 8;
    if (kind == Write)
        return "write";
    return kind == Execute ? "execute" : "read";
}

LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* exception)
{
    if (s_crashed.exchange(true))
        return EXCEPTION_CONTINUE_SEARCH;
    const EXCEPTION_RECORD* record = exception->ExceptionRecord;
    char where[AddressTextSize];
    DescribeAddress(record->ExceptionAddress, where);
    const auto log = mu::log::Get("core");
    log->critical("CRASH: exception 0x{:08X} at {}", static_cast<unsigned>(record->ExceptionCode), where);
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
    {
        log->critical("CRASH: {} of address 0x{:X}", AccessKind(record->ExceptionInformation[0]),
                      static_cast<unsigned long long>(record->ExceptionInformation[1]));
    }
    LogStack("CRASH");
    WriteDump(s_crashDumpPath, exception, GetCurrentThreadId());
    log->flush();
    return EXCEPTION_CONTINUE_SEARCH;
}

void ReportFatal(const char* what)
{
    if (s_crashed.exchange(true))
        return;
    mu::log::Get("core")->critical("CRASH: {}", what);
    LogStack("CRASH");
    WriteDump(s_crashDumpPath, nullptr, GetCurrentThreadId());
    mu::log::Get("core")->flush();
}

void OnTerminate()
{
    std::string what = "std::terminate: a C++ exception nobody caught";
    if (const std::exception_ptr current = std::current_exception())
    {
        try
        {
            std::rethrow_exception(current);
        }
        catch (const std::exception& exception)
        {
            what += std::string(": ") + exception.what();
        }
        catch (...)
        {
        }
    }
    ReportFatal(what.c_str());
    std::abort();
}

void OnAbort(int)
{
    ReportFatal("abort()");
}

const void* InstructionOf(const CONTEXT& context)
{
#if defined(_M_X64) || defined(__x86_64__)
    return reinterpret_cast<const void*>(context.Rip);
#elif defined(_M_ARM64) || defined(__aarch64__)
    return reinterpret_cast<const void*>(context.Pc);
#else
    return reinterpret_cast<const void*>(context.Eip);
#endif
}

void ReportHang(ULONGLONG stalledMs)
{
    char where[AddressTextSize] = "an unknown place";
    if (SuspendThread(s_mainThread) != static_cast<DWORD>(-1))
    {
        CONTEXT context = {};
        context.ContextFlags = CONTEXT_CONTROL;
        if (GetThreadContext(s_mainThread, &context) != FALSE)
            DescribeAddress(InstructionOf(context), where);
        ResumeThread(s_mainThread);
    }
    mu::log::Get("core")->critical("HANG: the main thread has finished no frame for {} s; it is at {} (a modal "
                                   "dialog also stops it); MuHang.dmp holds every thread's stack",
                                   stalledMs / 1000, where);
    WriteDump(s_hangDumpPath, nullptr, 0);
    mu::log::Get("core")->flush();
}

// Reports a stalled main thread once per stall.
void WatchMainThread()
{
    bool reported = false;
    for (;;)
    {
        Sleep(WatchIntervalMs);
        const ULONGLONG beat = s_lastBeatMs.load();
        if (beat == 0 || s_crashed.load())
            continue;
        const ULONGLONG stalled = GetTickCount64() - beat;
        if (stalled < HangAfterMs)
        {
            reported = false;
            continue;
        }
        if (reported || IsDebuggerPresent() != FALSE)
            continue;
        reported = true;
        ReportHang(stalled);
    }
}

void LoadDumpWriter()
{
    const HMODULE dbghelp = LoadLibraryW(L"dbghelp.dll");
    if (dbghelp == nullptr)
        return;
    s_writeDump =
        reinterpret_cast<MiniDumpWriteDumpFn>(reinterpret_cast<void*>(GetProcAddress(dbghelp, "MiniDumpWriteDump")));
}
} // namespace

void InstallCrashHandler(const std::filesystem::path& folder)
{
    static bool s_installed = false;
    if (s_installed)
        return;
    s_installed = true;

    s_crashDumpPath = (folder / L"MuCrash.dmp").wstring();
    s_hangDumpPath = (folder / L"MuHang.dmp").wstring();
    LoadDumpWriter();
    ULONG reserve = StackOverflowReserve;
    SetThreadStackGuarantee(&reserve);
    SetUnhandledExceptionFilter(OnUnhandledException);
    std::set_terminate(OnTerminate);
    std::signal(SIGABRT, OnAbort);

    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &s_mainThread,
                    THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
    if (s_mainThread != nullptr)
        std::thread(WatchMainThread).detach();
    mu::log::Get("platform")->info("PLAT: crash handler installed (MuCrash.dmp and MuHang.dmp in the user folder)");
}

void NoteMainThreadAlive()
{
    s_lastBeatMs.store(GetTickCount64(), std::memory_order_relaxed);
}
} // namespace mu::platform

#endif // _WIN32
