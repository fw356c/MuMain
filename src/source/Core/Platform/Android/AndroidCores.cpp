#include "stdafx.h"

#if defined(__ANDROID__)

#include "Core/Platform/Android/AndroidCores.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <iterator>

#include <sched.h>

#include "Core/Utilities/Log/ErrorReport.h"

namespace Core::Platform::Android
{
// A phone's processor has fast and slow cores, and Android ran the game's thread, which draws every frame alone, on a
// slow one or at a low clock: a frame took ~60 ms. The thread keeps to the fast cores: those whose "CPU part" in
// /proc/cpuinfo is not one of ARM's efficiency cores (apps may not read the cores' clocks in /sys on Android 11).
void KeepToFastestCores()
{
    std::FILE* file = std::fopen("/proc/cpuinfo", "r");
    if (file == nullptr)
        return;
    // Cortex-A35, A53, A55, A510 and A520: ARM's efficiency cores; Qualcomm's Kryo 2xx, 3xx and 4xx Silver, which
    // the Snapdragons report instead (a Snapdragon 730 has six 0x805 and two 0x804 Gold).
    constexpr unsigned EfficiencyParts[] = {0xd04, 0xd03, 0xd05, 0xd46, 0xd80, 0x801, 0x803, 0x805};
    cpu_set_t fast;
    CPU_ZERO(&fast);
    int core = -1;
    int cores = 0;
    char line[256];
    while (std::fgets(line, sizeof(line), file) != nullptr)
    {
        int processor = 0;
        unsigned part = 0;
        if (std::sscanf(line, "processor : %d", &processor) == 1)
        {
            core = processor;
            ++cores;
        }
        else if (std::sscanf(line, "CPU part : %x", &part) == 1 && core >= 0 && core < CPU_SETSIZE &&
                 std::find(std::begin(EfficiencyParts), std::end(EfficiencyParts), part) == std::end(EfficiencyParts))
        {
            CPU_SET(core, &fast);
        }
    }
    std::fclose(file);
    const int fastCount = CPU_COUNT(&fast);
    if (fastCount == 0 || fastCount == cores)
    {
        g_ErrorReport.Write(L"> Game thread on any core (%d fast of %d).\r\n", fastCount, cores);
        return;
    }
    if (sched_setaffinity(0, sizeof(fast), &fast) == 0)
        g_ErrorReport.Write(L"> Game thread on the %d fast cores of %d.\r\n", fastCount, cores);
    else
        g_ErrorReport.Write(L"> Game thread could not keep to the fast cores (errno %d).\r\n", errno);
}
} // namespace Core::Platform::Android

#endif
