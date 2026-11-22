/*
  DMX Total Control
  crashfilter.h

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

#ifndef CRASHFILTER_H
#define CRASHFILTER_H

#include <QtGlobal>
#include <QString>

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: what the program does at a fault
 * (Windows), installed by the program that holds the single-instance lock.
 *
 * No «dejó de funcionar» box (SetErrorMode): Windows Error Reporting would
 * keep the dying process, its DMX USB interface and its lock alive while it
 * shows it. At an unhandled exception the filter only formats into a static
 * buffer «FAULT 0xC0000005 (access violation reading 0x18) in
 * qlcplusengine.dll+0x1A2B30, thread G; stack: …» (the module names come
 * from a table filled at the start and after each plugin load: no call of
 * the loader at the fault), writes it after the lines of the session log
 * not written yet, flushes the file and ends the process at once with the
 * exception code (TerminateProcess) — nothing else: no heap, no lock, no
 * new process (the guardian, SessionGuard, starts the program again). An
 * uncaught C++ exception (std::terminate) and abort() write a TERMINATE or
 * ABORT line the same way. No minidump.
 */
class CrashFilter
{
public:
    /** The filter, the box off, the module table (only the program that
     *  holds the lock: its session log is the one written) */
    static void install();
    static bool installed();
    /** The module table again (after plugins load; every minute) */
    static void refreshModules();
    /** The modules in the table now */
    static int moduleCount();

    /** --crash-after (DTC_CRASH_TEST=1, never in the screenshots nor the
     *  tests): a fault now, to try the filter, the log line, the guardian
     *  and the start after it by hand. $kind: "access" (an access violation,
     *  the default), "abort", "throw" (a C++ exception nobody catches),
     *  "stack" (a stack overflow) */
    static void crashNow(const QString &kind);

    /** A module of the table */
    struct Module
    {
        quint64 base = 0;
        quint64 size = 0;
        char name[64] = {};
    };
    /** (w2fix) The module of the table $address is in (tests) */
    static bool findModule(quint64 address, Module *out = nullptr);
    /** A fault, as the filter formats it */
    struct Fault
    {
        quint32 code = 0;
        /** Where it happened */
        quint64 address = 0;
        /** The exception's information (an access violation: 0 read, 1 write,
         *  8 execute; the address) */
        int infoCount = 0;
        quint64 info[3] = {};
        /** The stack from the fault, at most maxFrames() */
        const quint64 *frames = nullptr;
        int frameCount = 0;
        /** The thread: the window's (G) or its number */
        quint64 thread = 0;
        bool gui = false;
        /** The local time */
        int hour = 0;
        int minute = 0;
        int second = 0;
        int msec = 0;
    };
    static constexpr int kMaxFrames = 24;

    /** The name of an exception or exit code ("access violation"), English */
    static const char *codeName(quint32 code);
    /** The line, as the session log has them: "23:41:07.512 F G [fault]
     *  FAULT 0x… (…) in module+0x…, thread G; stack: module+0x… …" into
     *  $out (at most $capacity bytes with its 0). No heap. @return its length */
    static int format(char *out, int capacity, const Fault &fault, const Module *modules, int moduleCount);
};

/**
 * Parte 2 · 2: the window's thread watched. A timer of the window beats
 * every 250 ms; a thread «dtc-watchdog» looks every second. 5 s without a
 * beat: one line «the window has not answered for 5 s (the output goes on in
 * its own thread)», and «the window answers again after 12.3 s» when it
 * does. It never ends nor stops anything: the master timer keeps the light
 * going meanwhile. A computer that slept is not a stall.
 */
class GuiWatchdog
{
public:
    /** From the window's thread, once the window is shown */
    static void start();
    static void stop();
    static bool running();

    /** The stalls of 5 s or more this session, and how long the last one
     *  lasted (ms; 0: none yet). For the health pilot */
    static int stalls();
    static qint64 lastStallMs();

    /** What a look of the watchdog finds (pure) */
    struct State
    {
        qint64 lastWake = -1;
        /** A beat counted from here at least (after a sleep of the computer) */
        qint64 baseline = -1;
        /** The last beat before the stall told */
        qint64 since = -1;
        bool told = false;
    };
    enum Event { None, Stalled, Answers };
    static constexpr qint64 kStallMs = 5000;
    /** The watchdog itself woke this late: the computer slept */
    static constexpr qint64 kSleptMs = 3000;
    /** At $now, the last beat at $lastBeat: $ms the stall so far (Stalled)
     *  or how long it lasted (Answers) */
    static Event step(State &state, qint64 now, qint64 lastBeat, qint64 *ms);
};

#endif
