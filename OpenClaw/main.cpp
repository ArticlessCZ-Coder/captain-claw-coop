//#define SDL_MAIN_HANDLED
//#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")

#include <cstdio>
#include "Engine/GameApp/MainLoop.h"
#include "Engine/GameApp/CrashHandler.h"
#include "ClawGameApp.h"

#ifdef ANDROID
#include <jni.h>
#endif

ClawGameApp testApp;

int main(int argc, char* argv[]);

#ifdef ANDROID
extern "C" void SDL_Android_Init(JNIEnv* env, jclass cls);

// Start up the SDL app
extern "C" void Java_org_libsdl_app_SDLActivity_nativeInit( \
    JNIEnv* env, jclass cls, jobject obj) {
    /* This interface could expand with ABI negotiation, calbacks, etc. */
    SDL_Android_Init(env, cls);

    SDL_SetMainReady();

    /* Run the application code! */
    int status;
    char *argv[2];
    argv[0] = strdup("SDL_app");
    argv[1] = NULL;
    status = main(1, argv);

/* Do not issue an exit or the whole application will terminate instead of just the SDL thread */
//exit(status);
}
#endif //ANDROID

#ifdef _WIN32
// SDL on Windows sends SDL_Log only to OutputDebugString, so without a debugger
// attached nothing is visible. Mirror every line into log.txt next to the exe.
static FILE* g_pLogFile = NULL;

static void WindowsLogOutput(void*, int, SDL_LogPriority priority, const char* message)
{
    static const char* s_Prefix[SDL_NUM_LOG_PRIORITIES] =
        { "", "VERBOSE", "DEBUG", "INFO", "WARN", "ERROR", "CRITICAL" };
    const char* prefix = (priority >= 0 && priority < SDL_NUM_LOG_PRIORITIES) ? s_Prefix[priority] : "";
    fprintf(stderr, "%s: %s\n", prefix, message);
    if (g_pLogFile)
    {
        fprintf(g_pLogFile, "%s: %s\n", prefix, message);
        fflush(g_pLogFile);
    }
}
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    // Keep the previous run: players often restart before sending a log,
    // which used to erase the failed online attempt we needed to see.
    remove("log-previous.txt");
    rename("log.txt", "log-previous.txt");
    g_pLogFile = fopen("log.txt", "w");
    SDL_LogSetOutputFunction(WindowsLogOutput, NULL);
    CrashHandler_Install();
#endif
#ifdef MIYOO_MINI
    // stdout is fully buffered when redirected to a file (log.txt via
    // launch_claw.sh), so a hard crash (SIGSEGV etc) loses every buffered
    // SDL_Log line — log.txt ends up with nothing but the shell's own
    // "Segmentation fault". Force line buffering so each log line lands on
    // disk as it's printed, regardless of how the process dies.
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);

    // The game still crashes during play; a stripped Release build otherwise
    // leaves only exit code 139 behind. This writes the faulting PC/LR plus the
    // memory map into log.txt on the way down - see CrashHandler.h for how to
    // turn those addresses back into function names.
    CrashHandler_Install();
#endif
#ifdef _CRTDBG_MAP_ALLOC
    _CrtSetReportMode( _CRT_WARN, _CRTDBG_MODE_FILE );
    _CrtSetReportFile( _CRT_WARN, _CRTDBG_FILE_STDOUT );
    _CrtSetReportMode( _CRT_ERROR, _CRTDBG_MODE_FILE );
    _CrtSetReportFile( _CRT_ERROR, _CRTDBG_FILE_STDOUT );
//    _CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_FILE );
//    _CrtSetReportFile( _CRT_ASSERT, _CRTDBG_FILE_STDOUT );
    _CrtSetDbgFlag ( _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF );
#endif
    return RunGameEngine(argc, argv);
}
