/*
  DMX Total Control
  crashfilter.cpp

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

#include <QCoreApplication>
#include <QWaitCondition>
#include <QElapsedTimer>
#include <QThread>
#include <QMutex>
#include <QTimer>

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <stdexcept>

#include "crashfilter.h"
#include "sessionlog.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#ifndef PSAPI_VERSION
#define PSAPI_VERSION 2
#endif
#include <psapi.h>
#endif

namespace
{

/*********************************************************************
 * A line into a buffer (no heap)
 *********************************************************************/

struct Writer
{
    char *p;
    char *end;

    void put(char c)
    {
        if (p < end)
            *p++ = c;
    }
    void text(const char *s)
    {
        while (s != nullptr && *s != 0 && p < end)
            *p++ = *s++;
    }
    void dec(quint64 value, int width = 0)
    {
        char digits[24];
        int n = 0;
        do
        {
            digits[n++] = char('0' + value % 10);
            value /= 10;
        } while (value != 0 && n < 24);
        while (n < width && n < 24)
            digits[n++] = '0';
        while (n > 0)
            put(digits[--n]);
    }
    void hex(quint64 value, int width = 0)
    {
        static const char kDigits[] = "0123456789ABCDEF";
        char digits[20];
        int n = 0;
        do
        {
            digits[n++] = kDigits[value & 0xF];
            value >>= 4;
        } while (value != 0 && n < 20);
        while (n < width && n < 20)
            digits[n++] = '0';
        while (n > 0)
            put(digits[--n]);
    }
};

/* "G" for the window's thread, else its number */
void putThread(Writer &w, const CrashFilter::Fault &fault)
{
    if (fault.gui)
        w.put('G');
    else
        w.dec(fault.thread);
}

/* "qlcplusengine.dll+0x1A2B30", or the address alone outside every module */
void putWhere(Writer &w, quint64 address, const CrashFilter::Module *modules, int count)
{
    for (int i = 0; modules != nullptr && i < count; i++)
    {
        const CrashFilter::Module &m = modules[i];
        if (address >= m.base && address - m.base < m.size)
        {
            w.text(m.name[0] != 0 ? m.name : "?");
            w.text("+0x");
            w.hex(address - m.base);
            return;
        }
    }
    w.text("0x");
    w.hex(address);
}

/*********************************************************************
 * The state of the filter (static: no heap at the fault)
 *********************************************************************/

constexpr int kMaxModules = 512;
/* two tables: one is filled while the other one is read */
CrashFilter::Module s_modules[2][kMaxModules];
std::atomic<int> s_moduleCount[2];
std::atomic<int> s_current { 0 };
QMutex s_refreshMutex;
std::atomic<bool> s_installed { false };

/* the thread at fault (0: none yet) */
std::atomic<quint64> s_owner { 0 };
char s_line[4096];
int s_headLength = 0;
quint64 s_frames[CrashFilter::kMaxFrames];
quint64 s_guiThread = 0;

#if defined(Q_OS_WIN)
CONTEXT s_context;

enum Entry { First, Again, Other };

/* the first thread at fault goes on; the same one at fault again (the
 * filter itself) ends at once; another one waits for the end */
Entry enter()
{
    const quint64 me = quint64(GetCurrentThreadId());
    quint64 expected = 0;
    if (s_owner.compare_exchange_strong(expected, me))
        return First;
    return expected == me ? Again : Other;
}

void localTime(CrashFilter::Fault &fault)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    fault.hour = now.wHour;
    fault.minute = now.wMinute;
    fault.second = now.wSecond;
    fault.msec = now.wMilliseconds;
}

/* A line «hh:mm:ss.zzz F G [fault] <what>», written with the lines not
 * written yet, then the end */
[[noreturn]] void endWith(const char *what, UINT code)
{
    const Entry entry = enter();
    if (entry == Other)
    {
        Sleep(10000);
        TerminateProcess(GetCurrentProcess(), code);
    }
    if (entry == First)
    {
        CrashFilter::Fault fault;
        fault.thread = quint64(GetCurrentThreadId());
        fault.gui = fault.thread == s_guiThread;
        localTime(fault);
        Writer w { s_line, s_line + sizeof(s_line) - 1 };
        w.dec(quint64(fault.hour), 2);
        w.put(':');
        w.dec(quint64(fault.minute), 2);
        w.put(':');
        w.dec(quint64(fault.second), 2);
        w.put('.');
        w.dec(quint64(fault.msec), 3);
        w.text(" F ");
        putThread(w, fault);
        w.text(" [fault] ");
        w.text(what);
        *w.p = 0;
        SessionLog::writeNow(s_line, int(w.p - s_line));
    }
    TerminateProcess(GetCurrentProcess(), code);
    for (;;)
        Sleep(INFINITE);
}

void onTerminate()
{
    endWith("TERMINATE std::terminate: a C++ exception nobody caught, or a pure virtual call", 3);
}

void onAbort(int)
{
    endWith("ABORT abort() was called", 3);
}

#if defined(__x86_64__) || defined(_M_X64)
/* $bytes at $address can be read (a damaged stack is never followed) */
bool readable(quint64 address, quint64 bytes)
{
    MEMORY_BASIC_INFORMATION info;
    if (address == 0 || VirtualQuery(reinterpret_cast<LPCVOID>(quintptr(address)), &info, sizeof(info)) == 0)
        return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0)
        return false;
    const DWORD readMask = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                           PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if ((info.Protect & readMask) == 0)
        return false;
    return address + bytes <= quint64(quintptr(info.BaseAddress)) + quint64(info.RegionSize);
}

/* The stack from the context of the fault (the unwind tables of x64) */
int walk(CONTEXT *context, quint64 *frames, int max)
{
    int n = 0;
    while (n < max)
    {
        const DWORD64 pc = context->Rip;
        const DWORD64 sp = context->Rsp;
        // (a call to nowhere: 0, then where it was called from)
        if (pc == 0 && n > 0)
            break;
        frames[n++] = pc;
        DWORD64 imageBase = 0;
        PRUNTIME_FUNCTION function = pc != 0 ? RtlLookupFunctionEntry(pc, &imageBase, nullptr) : nullptr;
        if (function == nullptr)
        {
            // a leaf function: its return address on top of the stack
            if (readable(sp, 8) == false)
                break;
            context->Rip = *reinterpret_cast<const DWORD64 *>(quintptr(sp));
            context->Rsp = sp + 8;
        }
        else
        {
            PVOID handlerData = nullptr;
            DWORD64 establisher = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, pc, function, context, &handlerData, &establisher, nullptr);
        }
        if (context->Rip == pc && context->Rsp == sp)
            break;
    }
    return n;
}
#endif

LONG WINAPI unhandledFilter(EXCEPTION_POINTERS *pointers)
{
    const EXCEPTION_RECORD *record = pointers != nullptr ? pointers->ExceptionRecord : nullptr;
    const UINT code = record != nullptr ? UINT(record->ExceptionCode) : UINT(0xC0000001);
    const Entry entry = enter();
    if (entry == Again)
    {
        // the stack was too damaged to walk: the line without it
        if (s_headLength > 0)
            SessionLog::writeNow(s_line, s_headLength);
        TerminateProcess(GetCurrentProcess(), code);
    }
    if (entry == Other)
    {
        Sleep(10000);
        TerminateProcess(GetCurrentProcess(), code);
    }

    CrashFilter::Fault fault;
    fault.code = quint32(code);
    if (record != nullptr)
    {
        fault.address = quint64(quintptr(record->ExceptionAddress));
        fault.infoCount = int(qMin<DWORD>(record->NumberParameters, 3));
        for (int i = 0; i < fault.infoCount; i++)
            fault.info[i] = quint64(record->ExceptionInformation[i]);
    }
    fault.thread = quint64(GetCurrentThreadId());
    fault.gui = fault.thread == s_guiThread;
    localTime(fault);
    const int table = s_current.load();
    const CrashFilter::Module *modules = s_modules[table];
    const int count = s_moduleCount[table].load();

    // the line without its stack first (kept if walking it faults)
    s_headLength = CrashFilter::format(s_line, int(sizeof(s_line)), fault, modules, count);
    int length = s_headLength;
#if defined(__x86_64__) || defined(_M_X64)
    if (pointers != nullptr && pointers->ContextRecord != nullptr)
    {
        s_context = *pointers->ContextRecord;
        fault.frameCount = walk(&s_context, s_frames, CrashFilter::kMaxFrames);
        fault.frames = s_frames;
        length = CrashFilter::format(s_line, int(sizeof(s_line)), fault, modules, count);
    }
#endif
    SessionLog::writeNow(s_line, length);
    TerminateProcess(GetCurrentProcess(), code);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

/* --crash-after stack: deep enough to overflow (never inlined into a loop) */
quint64 deep(quint64 depth, volatile quint64 &limit)
{
    volatile char buffer[4096];
    buffer[0] = char(depth);
    if (depth >= limit)
        return quint64(buffer[0]);
    return deep(depth + 1, limit) + quint64(buffer[0]);
}

/*********************************************************************
 * The watchdog
 *********************************************************************/

QElapsedTimer s_clock;
std::atomic<qint64> s_beat { 0 };
std::atomic<bool> s_watching { false };
std::atomic<int> s_stalls { 0 };
std::atomic<qint64> s_lastStall { 0 };
QThread *s_watchThread = nullptr;
QTimer *s_beatTimer = nullptr;
QMutex s_watchMutex;
QWaitCondition s_watchWake;
bool s_watchStop = false;

void watchLoop()
{
    GuiWatchdog::State state;
    QMutexLocker locker(&s_watchMutex);
    while (s_watchStop == false)
    {
        s_watchWake.wait(&s_watchMutex, 1000);
        if (s_watchStop)
            break;
        qint64 ms = 0;
        const GuiWatchdog::Event event = GuiWatchdog::step(state, s_clock.elapsed(), s_beat.load(), &ms);
        if (event == GuiWatchdog::Stalled)
        {
            s_stalls++;
            locker.unlock();
            qCWarning(lcDtc, "the window has not answered for %lld s (the output goes on in its own thread)",
                      qint64(ms / 1000));
            locker.relock();
        }
        else if (event == GuiWatchdog::Answers)
        {
            s_lastStall = ms;
            locker.unlock();
            qCWarning(lcDtc, "the window answers again after %.1f s", double(ms) / 1000.0);
            locker.relock();
        }
    }
}

} // namespace

/*********************************************************************
 * CrashFilter
 *********************************************************************/

const char *CrashFilter::codeName(quint32 code)
{
    switch (code)
    {
    case 0x00000000: return "exit code 0";
    case 0x00000001: return "ended by another program, the Task Manager perhaps";
    case 0x00000003: return "abort";
    case 0xC0000005: return "access violation";
    case 0xC0000006: return "in-page error";
    case 0xC0000008: return "invalid handle";
    case 0xC000000D: return "invalid parameter";
    case 0xC0000017: return "out of memory";
    case 0xC000001D: return "illegal instruction";
    case 0xC0000025: return "noncontinuable exception";
    case 0xC0000026: return "invalid disposition";
    case 0xC000008C: return "array bounds exceeded";
    case 0xC000008E: return "floating-point division by zero";
    case 0xC0000090: return "floating-point invalid operation";
    case 0xC0000091: return "floating-point overflow";
    case 0xC0000094: return "integer division by zero";
    case 0xC0000095: return "integer overflow";
    case 0xC0000096: return "privileged instruction";
    case 0xC00000FD: return "stack overflow";
    case 0xC0000135: return "a DLL is missing";
    case 0xC0000142: return "a DLL failed to start";
    case 0xC000013A: return "ended by Ctrl+C or its console";
    case 0xC0000374: return "heap corruption";
    case 0xC0000409: return "fail-fast or stack buffer overrun";
    case 0xC0000420: return "assertion failure";
    case 0x40000015: return "fatal application exit";
    case 0x40010004: return "ended by a debugger";
    case 0x80000001: return "guard page";
    case 0x80000002: return "datatype misalignment";
    case 0x80000003: return "breakpoint";
    case 0x80000004: return "single step";
    case 0xE06D7363: return "C++ exception";
    case 0x20474343: return "C++ exception";
    default: break;
    }
    return (code & 0xF0000000u) == 0xC0000000u ? "error status" : "unknown";
}

int CrashFilter::format(char *out, int capacity, const Fault &fault, const Module *modules, int moduleCount)
{
    if (out == nullptr || capacity <= 0)
        return 0;
    Writer w { out, out + capacity - 1 };
    w.dec(quint64(qBound(0, fault.hour, 99)), 2);
    w.put(':');
    w.dec(quint64(qBound(0, fault.minute, 99)), 2);
    w.put(':');
    w.dec(quint64(qBound(0, fault.second, 99)), 2);
    w.put('.');
    w.dec(quint64(qBound(0, fault.msec, 999)), 3);
    w.text(" F ");
    putThread(w, fault);
    w.text(" [fault] FAULT 0x");
    w.hex(fault.code, 8);
    w.text(" (");
    w.text(codeName(fault.code));
    // (an access violation: what it did, and where)
    if (fault.code == 0xC0000005u && fault.infoCount >= 2)
    {
        w.text(fault.info[0] == 1 ? " writing 0x" : fault.info[0] == 8 ? " executing 0x" : " reading 0x");
        w.hex(fault.info[1]);
    }
    w.text(") in ");
    putWhere(w, fault.address, modules, moduleCount);
    w.text(", thread ");
    putThread(w, fault);
    if (fault.frames != nullptr && fault.frameCount > 0)
    {
        w.text("; stack:");
        for (int i = 0; i < fault.frameCount && i < kMaxFrames; i++)
        {
            w.put(' ');
            putWhere(w, fault.frames[i], modules, moduleCount);
        }
    }
    *w.p = 0;
    return int(w.p - out);
}

void CrashFilter::refreshModules()
{
#if defined(Q_OS_WIN)
    QMutexLocker locker(&s_refreshMutex);
    HMODULE handles[kMaxModules];
    DWORD needed = 0;
    HANDLE process = GetCurrentProcess();
    if (EnumProcessModules(process, handles, DWORD(sizeof(handles)), &needed) == FALSE)
        return;
    const int found = qMin(int(needed / sizeof(HMODULE)), kMaxModules);
    const int next = 1 - s_current.load();
    int count = 0;
    // (w2fix) one pass, in this process: each module pinned while it is read
    // (one unloaded meanwhile is skipped), its size from its own PE header
    // and its name from the loader of this process. GetModuleInformation
    // and GetModuleBaseNameW walk the whole list for each module (tens of
    // ms with 300 modules, every minute on the window's thread)
    for (int i = 0; i < found; i++)
    {
        HMODULE pinned = nullptr;
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(handles[i]), &pinned) == FALSE)
            continue;
        if (pinned != handles[i])
        {
            FreeLibrary(pinned);
            continue;
        }
        const unsigned char *base = reinterpret_cast<const unsigned char *>(pinned);
        const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
        quint64 size = 0;
        if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0)
        {
            const IMAGE_NT_HEADERS *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
            if (nt->Signature == IMAGE_NT_SIGNATURE)
                size = quint64(nt->OptionalHeader.SizeOfImage);
        }
        wchar_t path[MAX_PATH];
        const DWORD length = size > 0 ? GetModuleFileNameW(pinned, path, MAX_PATH) : 0;
        if (length == 0 || length >= MAX_PATH)
        {
            FreeLibrary(pinned);
            continue;
        }
        // (the name of its file, after its folder)
        DWORD from = 0;
        for (DWORD c = 0; c < length; c++)
        {
            if (path[c] == L'\\' || path[c] == L'/')
                from = c + 1;
        }
        Module &module = s_modules[next][count++];
        module.base = quint64(quintptr(base));
        module.size = size;
        int n = 0;
        for (DWORD c = from; c < length && n < int(sizeof(module.name)) - 1; c++)
            module.name[n++] = path[c] >= 0x20 && path[c] < 0x7F ? char(path[c]) : '?';
        module.name[n] = 0;
        FreeLibrary(pinned);
    }
    s_moduleCount[next] = count;
    s_current = next;
    // (a module of a plugin may have put its own filter: ours again)
    if (s_installed.load())
    {
        const LPTOP_LEVEL_EXCEPTION_FILTER before = SetUnhandledExceptionFilter(unhandledFilter);
        if (before != unhandledFilter)
            qCWarning(lcDtc) << "crash filter: a module had put a filter of its own; ours again";
    }
#endif
}

int CrashFilter::moduleCount()
{
    return s_moduleCount[s_current.load()].load();
}

bool CrashFilter::findModule(quint64 address, Module *out)
{
    const int current = s_current.load();
    const int count = s_moduleCount[current].load();
    for (int i = 0; i < count; i++)
    {
        const Module &m = s_modules[current][i];
        if (address >= m.base && address - m.base < m.size)
        {
            if (out != nullptr)
                *out = m;
            return true;
        }
    }
    return false;
}

void CrashFilter::install()
{
#if defined(Q_OS_WIN)
    if (s_installed.load())
        return;
    s_guiThread = quint64(GetCurrentThreadId());
    // no «dejó de funcionar» box (Windows Error Reporting keeps the process,
    // its DMX USB interface and its lock while it shows it), no «no disk»
    SetErrorMode(GetErrorMode() | SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
    refreshModules();
    SetUnhandledExceptionFilter(unhandledFilter);
    std::set_terminate(onTerminate);
    std::signal(SIGABRT, onAbort);
    s_installed = true;
    qCInfo(lcDtc, "crash filter: on (%d modules)", moduleCount());
#endif
}

bool CrashFilter::installed()
{
    return s_installed.load();
}

void CrashFilter::crashNow(const QString &kind)
{
    qCWarning(lcDtc).noquote() << "a fault on purpose (--crash-after, DTC_CRASH_TEST=1):"
                               << (kind.isEmpty() ? QStringLiteral("access") : kind);
    SessionLog::flush(1000);
    if (kind == QLatin1String("abort"))
        std::abort();
    if (kind == QLatin1String("throw"))
        throw std::runtime_error("a C++ exception on purpose (--crash-after)");
    if (kind == QLatin1String("stack"))
    {
        volatile quint64 limit = ~quint64(0);
        deep(1, limit);
    }
    // (an address no program has: 0 unless DTC_CRASH_ADDRESS says another)
    volatile int *address = reinterpret_cast<volatile int *>(quintptr(qEnvironmentVariableIntValue("DTC_CRASH_ADDRESS")));
    *address = 1;
}

/*********************************************************************
 * GuiWatchdog
 *********************************************************************/

GuiWatchdog::Event GuiWatchdog::step(State &state, qint64 now, qint64 lastBeat, qint64 *ms)
{
    if (ms != nullptr)
        *ms = 0;
    // the computer slept (the watchdog too): nothing is counted across it
    if (state.lastWake >= 0 && now - state.lastWake > kSleptMs)
    {
        const qint64 before = state.lastWake;
        state.baseline = now;
        state.lastWake = now;
        if (state.told)
        {
            state.told = false;
            if (ms != nullptr)
                *ms = qMax(qint64(0), before - state.since);
            return Answers;
        }
        return None;
    }
    state.lastWake = now;
    const qint64 beat = qMax(lastBeat, state.baseline);
    if (state.told)
    {
        if (lastBeat > state.since)
        {
            state.told = false;
            if (ms != nullptr)
                *ms = lastBeat - state.since;
            return Answers;
        }
        if (ms != nullptr)
            *ms = now - state.since;
        return None;
    }
    if (now - beat >= kStallMs)
    {
        state.told = true;
        state.since = beat;
        if (ms != nullptr)
            *ms = now - beat;
        return Stalled;
    }
    return None;
}

void GuiWatchdog::start()
{
    if (s_watching.load())
        return;
    s_clock.start();
    s_beat = 0;
    s_beatTimer = new QTimer();
    s_beatTimer->setInterval(250);
    QObject::connect(s_beatTimer, &QTimer::timeout, s_beatTimer, []() { s_beat = s_clock.elapsed(); });
    s_beatTimer->start();
    {
        QMutexLocker locker(&s_watchMutex);
        s_watchStop = false;
    }
    s_watchThread = QThread::create(watchLoop);
    s_watchThread->setObjectName(QStringLiteral("dtc-watchdog"));
    s_watchThread->start();
    s_watching = true;
}

void GuiWatchdog::stop()
{
    if (s_watching.load() == false)
        return;
    {
        QMutexLocker locker(&s_watchMutex);
        s_watchStop = true;
        s_watchWake.wakeAll();
    }
    s_watchThread->wait();
    delete s_watchThread;
    s_watchThread = nullptr;
    delete s_beatTimer;
    s_beatTimer = nullptr;
    s_watching = false;
}

bool GuiWatchdog::running()
{
    return s_watching.load();
}

int GuiWatchdog::stalls()
{
    return s_stalls.load();
}

qint64 GuiWatchdog::lastStallMs()
{
    return s_lastStall.load();
}
