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

static void WriteStr(const char* str)
{
    if (str == NULL)
    {
        str = "(null)";
    }
    ssize_t ignored = write(STDOUT_FILENO, str, strlen(str));
    (void)ignored;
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

// Copies a small /proc file straight to the log. Read in one go where possible;
// a short read just means a shorter report, which beats risking a hang here.
static void DumpProcFile(const char* path, const char* title)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        return;
    }

    WriteStr(title);
    char buffer[1024];
    ssize_t bytesRead;
    while ((bytesRead = read(fd, buffer, sizeof(buffer))) > 0)
    {
        ssize_t ignored = write(STDOUT_FILENO, buffer, (size_t)bytesRead);
        (void)ignored;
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

    WriteStr("\n=== CRASH: ");
    WriteStr(SignalName(signalNumber));
    WriteStr(" ===\n");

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
    DumpProcFile("/proc/self/maps", "--- /proc/self/maps ---\n");
    DumpProcFile("/proc/self/status", "--- /proc/self/status ---\n");

    WriteStr("=== END CRASH REPORT ===\n");

    // fd 1 is log.txt on the SD card; without this the report can still be
    // sitting in the kernel page cache if the device is powered off hard.
    fsync(STDOUT_FILENO);

    // Die from the original signal so the shell (and launch_claw.sh's
    // post-mortem block) still reports the real exit code, e.g. 139.
    signal(signalNumber, SIG_DFL);
    raise(signalNumber);
    _exit(128 + signalNumber);
}

void CrashHandler_Install()
{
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

#else // not Linux

void CrashHandler_Install() {}
void CrashHandler_SetContext(const char*) {}

#endif
