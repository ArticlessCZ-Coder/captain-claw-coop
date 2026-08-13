#include "Logger.h"
#include <cstdio>
#include <cstring>

namespace Logger
{
    void LogMemCheckpoint(const std::string& tag)
    {
        FILE* f = fopen("/proc/self/status", "r");
        char line[128];
        long vmrss = -1, vmswap = -1;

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
        }
        fclose(f);
        SDL_Log("[MEM %s] VmRSS=%ld kB VmSwap=%ld kB", tag.c_str(), vmrss, vmswap);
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