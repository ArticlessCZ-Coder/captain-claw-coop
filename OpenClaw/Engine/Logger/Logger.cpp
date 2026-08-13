#include "Logger.h"
#include <cstdio>
#include <cstring>
#ifdef MIYOO_MINI
#include <unistd.h>
#endif

namespace Logger
{
    void FlushLogToDisk()
    {
        fflush(stdout);
#ifdef MIYOO_MINI
        fsync(fileno(stdout));
#endif
    }

    void LogMemCheckpoint(const std::string& tag)
    {
        FILE* f = fopen("/proc/self/status", "r");
        char line[128];
        long vmrss = -1, vmswap = -1, vmdata = -1, vmstk = -1, vmexe = -1, vmlib = -1;

        if (!f)
        {
            return;
        }
        while (fgets(line, sizeof(line), f))
        {
            if (strncmp(line, "VmRSS:", 6) == 0)
            {
                sscanf(line + 6, "%ld", &vmrss);
            }
            else if (strncmp(line, "VmSwap:", 7) == 0)
            {
                sscanf(line + 7, "%ld", &vmswap);
            }
            else if (strncmp(line, "VmData:", 7) == 0)
            {
                sscanf(line + 7, "%ld", &vmdata);
            }
            else if (strncmp(line, "VmStk:", 6) == 0)
            {
                sscanf(line + 6, "%ld", &vmstk);
            }
            else if (strncmp(line, "VmExe:", 6) == 0)
            {
                sscanf(line + 6, "%ld", &vmexe);
            }
            else if (strncmp(line, "VmLib:", 6) == 0)
            {
                sscanf(line + 6, "%ld", &vmlib);
            }
        }
        fclose(f);
        // VmData = heap + anonymous mappings (actor objects, physics bodies,
        // TinyXML, ResourceCache raw bytes...) - the counterpart to the SDL
        // render backend's own "live texture bytes" log, so the two together
        // show whether a given memory jump is textures or "everything else".
        SDL_Log("[MEM t=%u ms %s] VmRSS=%ld kB VmSwap=%ld kB VmData=%ld kB VmStk=%ld kB VmExe=%ld kB VmLib=%ld kB",
            SDL_GetTicks(), tag.c_str(), vmrss, vmswap, vmdata, vmstk, vmexe, vmlib);
        FlushLogToDisk();
    }

    void GetOutputString(std::string& outOutputBuffer, const std::string& tag, const std::string& message, const char* funcName, const char* sourceFile, unsigned int lineNum)
    {
        if (funcName != NULL && sourceFile != NULL)
        {
            outOutputBuffer = "[" + std::string(sourceFile) + ", " + funcName + "] ";
        }
        else if (funcName != NULL)
        {
            outOutputBuffer = "[" + std::string(funcName) + "] ";
        }
        else if (sourceFile != NULL)
        {
            outOutputBuffer = "[" + std::string(sourceFile) + "] ";
        }

        outOutputBuffer += message;

        /*if (lineNum != 0)
        {
            outOutputBuffer += "\nLine: ";
            char lineNumBuffer[11];
            memset(lineNumBuffer, 0, sizeof(char));
            outOutputBuffer += _itoa_s(lineNum, lineNumBuffer, 10);
        }*/

        outOutputBuffer += "\n";
    }
}