#include "CrashHandler.h"

#if defined(__linux__) && !defined(ANDROID)

#include <signal.h>
#include <ucontext.h>
#include <execinfo.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

// Everything below runs from a signal handler, so it uses only write()/open()/
// read() - no printf, no malloc, nothing that can deadlock if the crash
// happened inside the allocator or stdio.

static volatile const char* g_CrashContext = "startup";
static char g_AltStack[SIGSTKSZ * 4];

// The full report goes into log.txt (fd 1). The same report, minus the bulky
// parts, is also written to CRASH_REPORT_FILE so that a player reporting a bug
// has one small file to attach instead of a 25 kB log. launch_claw.sh moves it
// into crashlogs/ with a timestamp - see docs/REPORTING_CRASHES.md.
#define CRASH_REPORT_FILE "crash-report.txt"
static int g_ReportFd = -1;

#ifndef MIYOO_BUILD_ID
#define MIYOO_BUILD_ID "unknown"
#endif

// bothFiles=false keeps output out of the small report while still logging it.
static void WriteStrTo(const char* str, int bothFiles)
{
    if (str == NULL)
    {
        str = "(null)";
    }
    size_t length = strlen(str);
    ssize_t ignored = write(STDOUT_FILENO, str, length);
    if (bothFiles && g_ReportFd >= 0)
    {
        ignored = write(g_ReportFd, str, length);
    }
    (void)ignored;
}

static void WriteStr(const char* str)
{
    WriteStrTo(str, 1);
}

static void WriteHex(unsigned long value)
{
    char buffer[2 + sizeof(unsigned long) * 2 + 1];
    static const char* digits = "0123456789abcdef";
    int i = sizeof(buffer) - 1;

    buffer[i--] = '\0';
    do
    {
        buffer[i--] = digits[value & 0xf];
        value >>= 4;
    } while (value != 0 && i >= 2);

    buffer[i--] = 'x';
    buffer[i] = '0';
    WriteStr(buffer + i);
}

static void WriteDec(long value)
{
    char buffer[24];
    int i = sizeof(buffer) - 1;
    int negative = (value < 0);
    unsigned long magnitude = negative ? (unsigned long)(-value) : (unsigned long)value;

    buffer[i--] = '\0';
    do
    {
        buffer[i--] = (char)('0' + (magnitude % 10));
        magnitude /= 10;
    } while (magnitude != 0 && i >= 1);

    if (negative)
    {
        buffer[i--] = '-';
    }
    WriteStr(buffer + i + 1);
}

// Copies a small /proc file to the log, line by line. Everything lands in
// log.txt; only lines containing one of the two keywords are repeated into the
// small report (pass NULL/NULL to repeat everything). That is how the ~200-line
// memory map stays out of a report a player has to attach by hand while the two
// lines that matter - where openclaw and libSDL2 are mapped - stay in.
static void DumpProcFile(const char* path, const char* title, const char* keepA, const char* keepB)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        return;
    }

    WriteStr(title);

    char chunk[512];
    char line[512];
    size_t lineLength = 0;
    ssize_t bytesRead;

    while ((bytesRead = read(fd, chunk, sizeof(chunk))) > 0)
    {
        for (ssize_t i = 0; i < bytesRead; i++)
        {
            if (lineLength < sizeof(line) - 2 && chunk[i] != '\n')
            {
                line[lineLength++] = chunk[i];
                continue;
            }

            line[lineLength++] = '\n';
            line[lineLength] = '\0';

            int keepInReport = (keepA == NULL) ||
                (strstr(line, keepA) != NULL) ||
                (keepB != NULL && strstr(line, keepB) != NULL);
            WriteStrTo(line, keepInReport);

            lineLength = 0;
        }
    }
    close(fd);
}

static const char* SignalName(int signalNumber)
{
    switch (signalNumber)
    {
        case SIGSEGV: return "SIGSEGV (invalid memory access)";
        case SIGBUS:  return "SIGBUS (bad alignment / bad address)";
        case SIGILL:  return "SIGILL (illegal instruction)";
        case SIGFPE:  return "SIGFPE (arithmetic error)";
        case SIGABRT: return "SIGABRT (abort / failed assert)";
        default:      return "unknown signal";
    }
}

static void FatalSignalHandler(int signalNumber, siginfo_t* signalInfo, void* contextPtr)
{
    // If anything below faults in turn, do not loop forever inside the handler.
    static volatile sig_atomic_t alreadyHandling = 0;
    if (alreadyHandling)
    {
        _exit(128 + signalNumber);
    }
    alreadyHandling = 1;

    // O_TRUNC: only the newest crash lives here; launch_claw.sh archives it.
    g_ReportFd = open(CRASH_REPORT_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    WriteStr("\n=== CRASH: ");
    WriteStr(SignalName(signalNumber));
    WriteStr(" ===\n");

    // Addresses below only mean something against the exact binary they came
    // from, so a report is useless without the build it belongs to.
    WriteStr("build: " MIYOO_BUILD_ID "\n");

    WriteStr("context: ");
    WriteStr((const char*)g_CrashContext);
    WriteStr("\n");

    WriteStr("fault address: ");
    WriteHex((unsigned long)signalInfo->si_addr);
    WriteStr("  si_code: ");
    WriteDec(signalInfo->si_code);
    WriteStr("\n");

#if defined(__arm__)
    // The faulting PC and the link register are the two values that actually
    // name the crash site; backtrace() below often cannot unwind past the
    // frame that faulted on ARM, but these two are always exact.
    ucontext_t* context = (ucontext_t*)contextPtr;
    WriteStr("pc: ");
    WriteHex(context->uc_mcontext.arm_pc);
    WriteStr("  lr: ");
    WriteHex(context->uc_mcontext.arm_lr);
    WriteStr("  sp: ");
    WriteHex(context->uc_mcontext.arm_sp);
    WriteStr("  fp: ");
    WriteHex(context->uc_mcontext.arm_fp);
    WriteStr("\n");
#else
    (void)contextPtr;
#endif

    void* frames[32];
    int frameCount = backtrace(frames, 32);
    WriteStr("backtrace (");
    WriteDec(frameCount);
    WriteStr(" frames):\n");
    for (int i = 0; i < frameCount; i++)
    {
        WriteStr("  #");
        WriteDec(i);
        WriteStr("  ");
        WriteHex((unsigned long)frames[i]);
        WriteStr("\n");
    }

    // Needed to turn the addresses above into source locations: the binary and
    // libSDL2 are loaded at a runtime base that addr2line has to subtract.
    DumpProcFile("/proc/self/maps", "--- memory map ---\n", "openclaw", "libSDL2");
    // VmRSS/VmSwap here tell an out-of-memory death apart from a real bug.
    DumpProcFile("/proc/self/status", "--- process status ---\n", "Vm", NULL);

    WriteStr("=== END CRASH REPORT ===\n");

    // fd 1 is log.txt on the SD card; without this the report can still be
    // sitting in the kernel page cache if the device is powered off hard.
    fsync(STDOUT_FILENO);
    if (g_ReportFd >= 0)
    {
        fsync(g_ReportFd);
        close(g_ReportFd);
        g_ReportFd = -1;
    }

    // Die from the original signal so the shell (and launch_claw.sh's
    // post-mortem block) still reports the real exit code, e.g. 139.
    signal(signalNumber, SIG_DFL);
    raise(signalNumber);
    _exit(128 + signalNumber);
}

void CrashHandler_Install()
{
    // Also at the top of every log, not just crashed ones - bug reports arrive
    // with plain logs too, and the build is the first thing to check.
    WriteStr("openclaw Miyoo Mini port, build " MIYOO_BUILD_ID "\n");

    // backtrace() allocates on its first call; do that now so the handler does
    // not have to touch malloc while the process is already broken.
    void* warmup[4];
    backtrace(warmup, 4);

    // A stack overflow crashes with an unusable stack, so run the handler on
    // its own.
    stack_t altStack;
    memset(&altStack, 0, sizeof(altStack));
    altStack.ss_sp = g_AltStack;
    altStack.ss_size = sizeof(g_AltStack);
    altStack.ss_flags = 0;
    sigaltstack(&altStack, NULL);

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = FatalSignalHandler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&action.sa_mask);

    static const int fatalSignals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    for (unsigned i = 0; i < sizeof(fatalSignals) / sizeof(fatalSignals[0]); i++)
    {
        sigaction(fatalSignals[i], &action, NULL);
    }
}

void CrashHandler_SetContext(const char* context)
{
    g_CrashContext = context;
}

#elif defined(_WIN32)

// Windows: an unhandled exception filter that walks the stack and names every
// frame with dbghelp, which ships with Windows. Function names and line
// numbers need openclaw.pdb next to the exe (build_win.sh copies it); without
// it the report still has the raw addresses.

#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>

#pragma comment(lib, "dbghelp.lib")

static const char* volatile g_CrashContext = "startup";

static void WriteCrashLine(FILE* pLog, const char* line)
{
    fputs(line, stderr);
    if (pLog)
    {
        fputs(line, pLog);
    }
}

static LONG WINAPI WindowsCrashFilter(EXCEPTION_POINTERS* pInfo)
{
    FILE* pLog = fopen("log.txt", "a");
    char line[1024];

    snprintf(line, sizeof(line), "\n=== CRASH: exception 0x%08lX at %p, context: %s ===\n",
        pInfo->ExceptionRecord->ExceptionCode, pInfo->ExceptionRecord->ExceptionAddress,
        (const char*)g_CrashContext);
    WriteCrashLine(pLog, line);

    HANDLE process = GetCurrentProcess();
    HANDLE thread = GetCurrentThread();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    SymInitialize(process, NULL, TRUE);

    CONTEXT context = *pInfo->ContextRecord;
    STACKFRAME64 frame;
    memset(&frame, 0, sizeof(frame));
#ifdef _M_IX86
    DWORD machine = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = context.Eip;
    frame.AddrFrame.Offset = context.Ebp;
    frame.AddrStack.Offset = context.Esp;
#else
    DWORD machine = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = context.Rip;
    frame.AddrFrame.Offset = context.Rbp;
    frame.AddrStack.Offset = context.Rsp;
#endif
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Mode = AddrModeFlat;

    char symbolBuffer[sizeof(SYMBOL_INFO) + 256];
    for (int depth = 0; depth < 40; depth++)
    {
        if (!StackWalk64(machine, process, thread, &frame, &context, NULL,
            SymFunctionTableAccess64, SymGetModuleBase64, NULL) || frame.AddrPC.Offset == 0)
        {
            break;
        }

        SYMBOL_INFO* pSymbol = (SYMBOL_INFO*)symbolBuffer;
        memset(pSymbol, 0, sizeof(SYMBOL_INFO));
        pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbol->MaxNameLen = 255;

        DWORD64 symDisplacement = 0;
        const char* name = "?";
        if (SymFromAddr(process, frame.AddrPC.Offset, &symDisplacement, pSymbol))
        {
            name = pSymbol->Name;
        }

        IMAGEHLP_LINE64 lineInfo;
        memset(&lineInfo, 0, sizeof(lineInfo));
        lineInfo.SizeOfStruct = sizeof(lineInfo);
        DWORD lineDisplacement = 0;
        if (SymGetLineFromAddr64(process, frame.AddrPC.Offset, &lineDisplacement, &lineInfo))
        {
            snprintf(line, sizeof(line), "  #%02d %s  (%s:%lu)\n", depth, name, lineInfo.FileName, lineInfo.LineNumber);
        }
        else
        {
            snprintf(line, sizeof(line), "  #%02d %s  [0x%llx]\n", depth, name, (unsigned long long)frame.AddrPC.Offset);
        }
        WriteCrashLine(pLog, line);
    }

    WriteCrashLine(pLog, "=== end of crash report ===\n");
    if (pLog)
    {
        fclose(pLog);
    }

    return EXCEPTION_EXECUTE_HANDLER;
}

void CrashHandler_Install()
{
    SetUnhandledExceptionFilter(WindowsCrashFilter);
}

void CrashHandler_SetContext(const char* context)
{
    g_CrashContext = context;
}

#else // neither Linux nor Windows

void CrashHandler_Install() {}
void CrashHandler_SetContext(const char*) {}

#endif
