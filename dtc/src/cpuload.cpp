/*
  DMX Total Control
  cpuload.cpp

  Copyright (c) DMX Total Control contributors

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#include "cpuload.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#elif defined(Q_OS_UNIX)
#include <sys/resource.h>
#include <unistd.h>
#include <cstdio>
#endif

qint64 processCpuTime()
{
#if defined(Q_OS_WIN)
    FILETIME creation, exit, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user) == FALSE)
        return -1;
    // (in units of 100 ns)
    const quint64 kernelTime = (quint64(kernel.dwHighDateTime) << 32) | kernel.dwLowDateTime;
    const quint64 userTime = (quint64(user.dwHighDateTime) << 32) | user.dwLowDateTime;
    return qint64((kernelTime + userTime) / 10000);
#elif defined(Q_OS_UNIX)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0)
        return -1;
    return qint64(usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000 +
           qint64(usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1000;
#else
    return -1;
#endif
}

bool systemCpuTimes(qint64 *busyMs, qint64 *totalMs)
{
#if defined(Q_OS_WIN)
    FILETIME idle, kernel, user;
    if (GetSystemTimes(&idle, &kernel, &user) == FALSE)
        return false;
    // (in units of 100 ns; the kernel time has the idle time in it)
    const quint64 idleTime = (quint64(idle.dwHighDateTime) << 32) | idle.dwLowDateTime;
    const quint64 kernelTime = (quint64(kernel.dwHighDateTime) << 32) | kernel.dwLowDateTime;
    const quint64 userTime = (quint64(user.dwHighDateTime) << 32) | user.dwLowDateTime;
    const quint64 total = kernelTime + userTime;
    if (busyMs != nullptr)
        *busyMs = qint64((total - qMin(idleTime, total)) / 10000);
    if (totalMs != nullptr)
        *totalMs = qint64(total / 10000);
    return true;
#elif defined(Q_OS_UNIX)
    // "cpu user nice system idle iowait irq softirq steal", in ticks
    FILE *file = std::fopen("/proc/stat", "r");
    if (file == nullptr)
        return false;
    unsigned long long v[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    const int fields = std::fscanf(file, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                                   &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
    std::fclose(file);
    if (fields < 4)
        return false;
    unsigned long long total = 0;
    for (int i = 0; i < 8; i++)
        total += v[i];
    const unsigned long long idle = v[3] + v[4];
    const long ticks = sysconf(_SC_CLK_TCK);
    const double ms = ticks > 0 ? 1000.0 / double(ticks) : 10.0;
    if (busyMs != nullptr)
        *busyMs = qint64(double(total - qMin(idle, total)) * ms);
    if (totalMs != nullptr)
        *totalMs = qint64(double(total) * ms);
    return true;
#else
    Q_UNUSED(busyMs)
    Q_UNUSED(totalMs)
    return false;
#endif
}
