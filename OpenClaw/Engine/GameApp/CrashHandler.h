#ifndef __CRASH_HANDLER_H__
#define __CRASH_HANDLER_H__

// Crash reporting for the Miyoo Mini port.
//
// The game is built as Release and stripped before it is copied onto the
// device, so a crash otherwise leaves nothing behind but the shell's exit code
// (139 = SIGSEGV) recorded by launch_claw.sh. This installs a fatal signal
// handler that appends the faulting PC/LR, a backtrace and the process memory
// map to log.txt (fd 1) *before* the process dies, which is enough to name the
// exact function with:
//
//   arm-linux-gnueabihf-addr2line -f -C -e Build_Release/openclaw.unstripped <pc>
//
// Everything it does happens only on the way down - there is no cost during
// normal gameplay, which is why this can stay in the shipped build unlike the
// per-frame instrumentation that was removed once the level-load bugs were
// understood.

// Installs handlers for SIGSEGV/SIGBUS/SIGILL/SIGFPE/SIGABRT. Safe to call
// once, early in main().
void CrashHandler_Install();

// Records a coarse breadcrumb ("loading level 1", "gameplay") printed as part
// of the crash report. Just stores the pointer - pass string literals only.
// Cheap enough for state transitions; not for per-frame use.
void CrashHandler_SetContext(const char* context);

#endif
