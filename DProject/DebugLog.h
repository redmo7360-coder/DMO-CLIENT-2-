#pragma once

#include <windows.h>
#include <stdio.h>
#include <time.h>

// Debug logging utility for crash diagnosis
class CDebugLog
{
private:
    FILE* m_pLogFile;
    bool m_bEnabled;

public:
    CDebugLog() : m_pLogFile(NULL), m_bEnabled(true)
    {
        // Initialize log file
        Initialize();
    }

    ~CDebugLog()
    {
        Close();
    }

    void Initialize()
    {
        if (!m_bEnabled) return;

        // Open debug.txt for writing
        fopen_s(&m_pLogFile, "debug.txt", "w");

        if (m_pLogFile)
        {
            fprintf(m_pLogFile, "=================================================\n");
            fprintf(m_pLogFile, "GDMO Debug Log\n");
            fprintf(m_pLogFile, "=================================================\n");

            // Log system info
            SYSTEM_INFO sysInfo;
            GetSystemInfo(&sysInfo);
            fprintf(m_pLogFile, "CPU Architecture: %d\n", sysInfo.wProcessorArchitecture);
            fprintf(m_pLogFile, "Number of Processors: %d\n", sysInfo.dwNumberOfProcessors);
            fprintf(m_pLogFile, "Page Size: %d\n", sysInfo.dwPageSize);

            // Log time
            time_t now = time(0);
            struct tm timeinfo;
            localtime_s(&timeinfo, &now);
            char timestamp[64];
            strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);
            fprintf(m_pLogFile, "Start Time: %s\n", timestamp);
            fprintf(m_pLogFile, "=================================================\n\n");

            fflush(m_pLogFile);
        }
    }

    void Log(const char* format, ...)
    {
        if (!m_bEnabled || !m_pLogFile) return;

        // Get current time
        time_t now = time(0);
        struct tm timeinfo;
        localtime_s(&timeinfo, &now);
        char timestamp[64];
        strftime(timestamp, sizeof(timestamp), "%H:%M:%S", &timeinfo);

        // Write timestamp
        fprintf(m_pLogFile, "[%s] ", timestamp);

        // Write log message
        va_list args;
        va_start(args, format);
        vfprintf(m_pLogFile, format, args);
        va_end(args);

        fprintf(m_pLogFile, "\n");
        fflush(m_pLogFile);
    }

    void LogError(const char* function, const char* error)
    {
        if (!m_bEnabled || !m_pLogFile) return;

        fprintf(m_pLogFile, "[ERROR] %s: %s (Error Code: %d)\n", function, error, GetLastError());
        fflush(m_pLogFile);
    }

    void LogException(DWORD exceptionCode, PVOID exceptionAddress)
    {
        if (!m_bEnabled) return;

        // Write exception to crashlog.txt (separate from debug.txt)
        // Use the same crash log filename as main.cpp crash handlers
        extern const char* GetCrashLogFileName();  // Forward declaration from main.cpp

        FILE* crashLog = NULL;
        fopen_s(&crashLog, GetCrashLogFileName(), "a");

        if (crashLog)
        {
            // Get current time for timestamp
            time_t now = time(0);
            struct tm timeinfo;
            localtime_s(&timeinfo, &now);
            char timestamp[64];
            strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);

            fprintf(crashLog, "\n=================================================\n");
            fprintf(crashLog, "[%s] EXCEPTION CAUGHT!\n", timestamp);
            fprintf(crashLog, "Exception Code: 0x%08X\n", exceptionCode);
            fprintf(crashLog, "Exception Address: 0x%p\n", exceptionAddress);

            // Decode exception code
            const char* exceptionName = "Unknown";
            switch(exceptionCode)
            {
            case EXCEPTION_ACCESS_VIOLATION:         exceptionName = "Access Violation"; break;
            case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:    exceptionName = "Array Bounds Exceeded"; break;
            case EXCEPTION_BREAKPOINT:               exceptionName = "Breakpoint"; break;
            case EXCEPTION_DATATYPE_MISALIGNMENT:    exceptionName = "Datatype Misalignment"; break;
            case EXCEPTION_FLT_DENORMAL_OPERAND:     exceptionName = "Float Denormal Operand"; break;
            case EXCEPTION_FLT_DIVIDE_BY_ZERO:       exceptionName = "Float Divide By Zero"; break;
            case EXCEPTION_FLT_INVALID_OPERATION:    exceptionName = "Float Invalid Operation"; break;
            case EXCEPTION_ILLEGAL_INSTRUCTION:      exceptionName = "Illegal Instruction"; break;
            case EXCEPTION_IN_PAGE_ERROR:            exceptionName = "In Page Error"; break;
            case EXCEPTION_INT_DIVIDE_BY_ZERO:       exceptionName = "Integer Divide By Zero"; break;
            case EXCEPTION_INVALID_DISPOSITION:      exceptionName = "Invalid Disposition"; break;
            case EXCEPTION_NONCONTINUABLE_EXCEPTION: exceptionName = "Noncontinuable Exception"; break;
            case EXCEPTION_PRIV_INSTRUCTION:         exceptionName = "Privileged Instruction"; break;
            case EXCEPTION_STACK_OVERFLOW:           exceptionName = "Stack Overflow"; break;
            }

            fprintf(crashLog, "Exception Type: %s\n", exceptionName);
            fprintf(crashLog, "=================================================\n\n");
            fflush(crashLog);
            fclose(crashLog);
        }

        // Also log to debug.txt for reference (just a brief note)
        if (m_pLogFile)
        {
            fprintf(m_pLogFile, "[EXCEPTION] Code 0x%08X at 0x%p (see crashlog.txt for details)\n",
                    exceptionCode, exceptionAddress);
            fflush(m_pLogFile);
        }
    }

    void Close()
    {
        if (m_pLogFile)
        {
            fprintf(m_pLogFile, "\n=================================================\n");
            fprintf(m_pLogFile, "Log Closed\n");
            fprintf(m_pLogFile, "=================================================\n");
            fclose(m_pLogFile);
            m_pLogFile = NULL;
        }
    }
};

// Global debug log instance
extern CDebugLog g_DebugLog;

// Global unhandled exception handler (declaration only - defined in main.cpp)
LONG WINAPI UnhandledExceptionHandler(EXCEPTION_POINTERS* exceptionInfo);

// Convenience macros
#define DEBUG_LOG(...)      g_DebugLog.Log(__VA_ARGS__)
#define DEBUG_LOG_ERROR(func, msg) g_DebugLog.LogError(func, msg)
#define DEBUG_LOG_EXCEPTION(code, addr) g_DebugLog.LogException(code, addr)
