#include "stdafx.h"
#include "Main.h"
#include "Splash.h"
#include "App/KillProcess.h"

#ifdef DEF_CORE_NPROTECT
#include "./nProtect/Client_nProtect.h"
#endif

#ifdef SDM_DEF_XIGNCODE3_20181107
#include "./xigncode3/Client_Xigncode3.h"
#endif

#include "SecondaryPasswordConfig.h"
#include "network/cCliAccount.h"
#include "DebugLog.h"

#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#include <time.h>
#include <signal.h>
#include <eh.h>
#include <new.h>
#include <stdlib.h>

#pragma comment(lib, "dbghelp.lib")

#define MAX_STACK_FRAMES 62
#define MAX_NAME_LEN 256
#define HEARTBEAT_FILE "game_alive.tmp"
#define WATCHDOG_INTERVAL_MS 5000

// ============================================================================
// GLOBAL STATE FOR CRASH DETECTION
// ============================================================================
static HANDLE g_hWatchdogThread = NULL;
static volatile LONG g_bShuttingDown = 0;
static volatile DWORD g_dwLastHeartbeat = 0;
static CRITICAL_SECTION g_CrashLogCS;
static bool g_bCrashLogCSInit = false;
static PVOID g_hVectoredHandler = NULL;
static char g_szCrashLogFileName[MAX_PATH] = { 0 };

// Forward declarations
static void WriteCrashLog(const char* crashType, EXCEPTION_POINTERS* exceptionInfo = NULL);
static void WriteStackTrace(FILE* log, EXCEPTION_POINTERS* exceptionInfo);

// Export GetCrashLogFileName() so DebugLog.h can use it (no longer static)
extern "C" const char* GetCrashLogFileName();

// ============================================================================
// UTILITY: THREAD-SAFE TIMESTAMP WRITER
// ============================================================================
static void WriteTimeStamp(FILE* f)
{
	time_t t = time(NULL);
	struct tm tmv;
	localtime_s(&tmv, &t);
	char buf[64];
	strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
	fprintf(f, "%s\n", buf);
}

// ============================================================================
// UTILITY: GET CRASH LOG FILE NAME WITH TIMESTAMP
// Format: HHMMSS_DDMMYY_crashlog.txt
// Path: E:\Private Server\Digimon Master Online\File Client\DMO_GSP_Ver487\
// Exported for use by DebugLog.h and other crash reporting modules
// ============================================================================
const char* GetCrashLogFileName()
{
	if (g_szCrashLogFileName[0] != 0)
		return g_szCrashLogFileName;

	time_t t = time(NULL);
	struct tm tmv;
	localtime_s(&tmv, &t);

	// Format baru: DDMMYY_HHMMSS_crashlog.txt
	sprintf_s(g_szCrashLogFileName, sizeof(g_szCrashLogFileName),
		"%02d%02d%02d_%02d%02d%02d_crashlog.txt",
		tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year % 100,
		tmv.tm_hour, tmv.tm_min, tmv.tm_sec);

	return g_szCrashLogFileName;
}


// ============================================================================
// UTILITY: WRITE STACK TRACE TO FILE
// ============================================================================
static void WriteStackTrace(FILE* log, EXCEPTION_POINTERS* exceptionInfo)
{
	HANDLE process = GetCurrentProcess();
	DWORD symOptions = SymGetOptions();
	symOptions |= SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS;
	SymSetOptions(symOptions);

	if (!SymInitialize(process, NULL, TRUE))
	{
		fprintf(log, "SymInitialize failed: %lu\n", GetLastError());
		return;
	}

	CONTEXT context;
	if (exceptionInfo && exceptionInfo->ContextRecord)
	{
		context = *exceptionInfo->ContextRecord;
	}
	else
	{
		RtlCaptureContext(&context);
	}

	STACKFRAME64 stackFrame;
	memset(&stackFrame, 0, sizeof(STACKFRAME64));

#if defined(_M_IX86)
	DWORD imageType = IMAGE_FILE_MACHINE_I386;
	stackFrame.AddrPC.Offset = context.Eip;
	stackFrame.AddrPC.Mode = AddrModeFlat;
	stackFrame.AddrFrame.Offset = context.Ebp;
	stackFrame.AddrFrame.Mode = AddrModeFlat;
	stackFrame.AddrStack.Offset = context.Esp;
	stackFrame.AddrStack.Mode = AddrModeFlat;
#elif defined(_M_X64)
	DWORD imageType = IMAGE_FILE_MACHINE_AMD64;
	stackFrame.AddrPC.Offset = context.Rip;
	stackFrame.AddrPC.Mode = AddrModeFlat;
	stackFrame.AddrFrame.Offset = context.Rsp;
	stackFrame.AddrFrame.Mode = AddrModeFlat;
	stackFrame.AddrStack.Offset = context.Rsp;
	stackFrame.AddrStack.Mode = AddrModeFlat;
#else
#error "Platform not supported!"
#endif

	fprintf(log, "Stack Trace:\n");

	for (int frame = 0; frame < MAX_STACK_FRAMES; ++frame)
	{
		BOOL result = StackWalk64(
			imageType,
			process,
			GetCurrentThread(),
			&stackFrame,
			&context,
			NULL,
			SymFunctionTableAccess64,
			SymGetModuleBase64,
			NULL);

		if (!result || stackFrame.AddrPC.Offset == 0)
			break;

		BYTE symbolBuffer[sizeof(SYMBOL_INFO) + MAX_NAME_LEN * sizeof(TCHAR)];
		PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)symbolBuffer;
		pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
		pSymbol->MaxNameLen = MAX_NAME_LEN;

		DWORD64 displacement = 0;
		if (SymFromAddr(process, stackFrame.AddrPC.Offset, &displacement, pSymbol))
		{
			IMAGEHLP_LINE64 line;
			DWORD displacementLine = 0;
			memset(&line, 0, sizeof(line));
			line.SizeOfStruct = sizeof(line);

			if (SymGetLineFromAddr64(process, stackFrame.AddrPC.Offset, &displacementLine, &line))
			{
				fprintf(log, "  [%02d] %s + 0x%llx  at %s:%lu\n",
					frame,
					pSymbol->Name,
					(unsigned long long)displacement,
					line.FileName ? line.FileName : "??",
					(unsigned long)line.LineNumber);
			}
			else
			{
				fprintf(log, "  [%02d] %s + 0x%llx\n",
					frame,
					pSymbol->Name,
					(unsigned long long)displacement);
			}
		}
		else
		{
			fprintf(log, "  [%02d] 0x%0llx\n", frame, (unsigned long long)stackFrame.AddrPC.Offset);
		}
	}

	SymCleanup(process);
}

// ============================================================================
// CORE: WRITE CRASH LOG (THREAD-SAFE)
// ============================================================================
static void WriteCrashLog(const char* crashType, EXCEPTION_POINTERS* exceptionInfo)
{
	if (g_bCrashLogCSInit)
		EnterCriticalSection(&g_CrashLogCS);

	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (!log)
	{
		if (g_bCrashLogCSInit)
			LeaveCriticalSection(&g_CrashLogCS);
		MessageBoxA(NULL, "Fatal error. Failed to write crash log.", "Fatal Error", MB_OK | MB_ICONERROR);
		return;
	}

	fprintf(log, "=================================================\n");
	WriteTimeStamp(log);
	fprintf(log, "CRASH TYPE: %s\n", crashType);

	if (exceptionInfo && exceptionInfo->ExceptionRecord)
	{
		fprintf(log, "Exception Code: 0x%08X\n", exceptionInfo->ExceptionRecord->ExceptionCode);
		fprintf(log, "Exception Address: 0x%p\n", exceptionInfo->ExceptionRecord->ExceptionAddress);
	}

	WriteStackTrace(log, exceptionInfo);

	fprintf(log, "=================================================\n\n");
	fflush(log);
	fclose(log);

	if (g_bCrashLogCSInit)
		LeaveCriticalSection(&g_CrashLogCS);
}

// ============================================================================
// LAYER 1: VECTORED EXCEPTION HANDLER (HIGHEST PRIORITY)
// ============================================================================
LONG WINAPI VectoredExceptionHandler(EXCEPTION_POINTERS* exceptionInfo)
{
	if (!exceptionInfo || !exceptionInfo->ExceptionRecord)
		return EXCEPTION_CONTINUE_SEARCH;

	DWORD code = exceptionInfo->ExceptionRecord->ExceptionCode;

	// Only handle fatal exceptions, let non-fatal ones continue
	if (code == EXCEPTION_ACCESS_VIOLATION ||
		code == EXCEPTION_ARRAY_BOUNDS_EXCEEDED ||
		code == EXCEPTION_DATATYPE_MISALIGNMENT ||
		code == EXCEPTION_FLT_DENORMAL_OPERAND ||
		code == EXCEPTION_FLT_DIVIDE_BY_ZERO ||
		code == EXCEPTION_FLT_INEXACT_RESULT ||
		code == EXCEPTION_FLT_INVALID_OPERATION ||
		code == EXCEPTION_FLT_OVERFLOW ||
		code == EXCEPTION_FLT_STACK_CHECK ||
		code == EXCEPTION_FLT_UNDERFLOW ||
		code == EXCEPTION_ILLEGAL_INSTRUCTION ||
		code == EXCEPTION_IN_PAGE_ERROR ||
		code == EXCEPTION_INT_DIVIDE_BY_ZERO ||
		code == EXCEPTION_INT_OVERFLOW ||
		code == EXCEPTION_INVALID_DISPOSITION ||
		code == EXCEPTION_NONCONTINUABLE_EXCEPTION ||
		code == EXCEPTION_PRIV_INSTRUCTION ||
		code == EXCEPTION_STACK_OVERFLOW)
	{
		WriteCrashLog("VECTORED EXCEPTION HANDLER", exceptionInfo);

		char msg[512];
		sprintf_s(msg, sizeof(msg), "Fatal error detected by Vectored Handler.\nPlease check %s for details.", GetCrashLogFileName());
		MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

		return EXCEPTION_EXECUTE_HANDLER;
	}

	return EXCEPTION_CONTINUE_SEARCH;
}

// ============================================================================
// LAYER 2: UNHANDLED EXCEPTION FILTER (BACKUP)
// ============================================================================
LONG WINAPI UnhandledExceptionHandler(EXCEPTION_POINTERS* exceptionInfo)
{
	WriteCrashLog("UNHANDLED EXCEPTION FILTER", exceptionInfo);

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Fatal error detected by Unhandled Exception Filter.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	return EXCEPTION_EXECUTE_HANDLER;
}

// ============================================================================
// LAYER 3: C++ TERMINATE HANDLER
// ============================================================================
void TerminateHandler()
{
	WriteCrashLog("C++ TERMINATE HANDLER (uncaught exception)", NULL);

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Uncaught C++ exception detected.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	abort();
}

// ============================================================================
// LAYER 4: C++ UNEXPECTED HANDLER
// ============================================================================
void UnexpectedHandler()
{
	WriteCrashLog("C++ UNEXPECTED HANDLER (exception specification violation)", NULL);

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Unexpected C++ exception detected.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	abort();
}

// ============================================================================
// LAYER 5: PURE VIRTUAL CALL HANDLER
// ============================================================================
void PureCallHandler()
{
	WriteCrashLog("PURE VIRTUAL FUNCTION CALL", NULL);

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Pure virtual function call detected.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	abort();
}

// ============================================================================
// LAYER 6: INVALID PARAMETER HANDLER
// ============================================================================
void InvalidParameterHandler(const wchar_t* expression, const wchar_t* function,
	const wchar_t* file, unsigned int line, uintptr_t pReserved)
{
	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (log)
	{
		fprintf(log, "=================================================\n");
		WriteTimeStamp(log);
		fprintf(log, "CRASH TYPE: INVALID PARAMETER HANDLER\n");
		fprintf(log, "Expression: %S\n", expression ? expression : L"(null)");
		fprintf(log, "Function: %S\n", function ? function : L"(null)");
		fprintf(log, "File: %S\n", file ? file : L"(null)");
		fprintf(log, "Line: %u\n", line);
		fprintf(log, "=================================================\n\n");
		fflush(log);
		fclose(log);
	}

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Invalid parameter detected.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	abort();
}

// ============================================================================
// LAYER 7: NEW HANDLER (OUT OF MEMORY)
// ============================================================================
int NewHandler(size_t size)
{
	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (log)
	{
		fprintf(log, "=================================================\n");
		WriteTimeStamp(log);
		fprintf(log, "CRASH TYPE: OUT OF MEMORY\n");
		fprintf(log, "Requested size: %zu bytes\n", size);
		fprintf(log, "=================================================\n\n");
		fflush(log);
		fclose(log);
	}

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Out of memory.\nPlease check %s for details.", GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	return 0; // Fail allocation
}

// ============================================================================
// LAYER 8: SIGNAL HANDLERS (SIGABRT, SIGSEGV, etc)
// ============================================================================
void SignalHandler(int signal)
{
	const char* signalName = "UNKNOWN";
	switch (signal)
	{
	case SIGABRT: signalName = "SIGABRT (Abort)"; break;
	case SIGFPE:  signalName = "SIGFPE (Floating Point Exception)"; break;
	case SIGILL:  signalName = "SIGILL (Illegal Instruction)"; break;
	case SIGINT:  signalName = "SIGINT (Interrupt)"; break;
	case SIGSEGV: signalName = "SIGSEGV (Segmentation Fault)"; break;
	case SIGTERM: signalName = "SIGTERM (Termination)"; break;
	}

	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (log)
	{
		fprintf(log, "=================================================\n");
		WriteTimeStamp(log);
		fprintf(log, "CRASH TYPE: SIGNAL HANDLER\n");
		fprintf(log, "Signal: %s (%d)\n", signalName, signal);
		fprintf(log, "=================================================\n\n");
		fflush(log);
		fclose(log);
	}

	char msg[512];
	sprintf_s(msg, sizeof(msg), "Signal %s received.\nPlease check %s for details.", signalName, GetCrashLogFileName());
	MessageBoxA(NULL, msg, "Fatal Error", MB_OK | MB_ICONERROR);

	abort();
}

// ============================================================================
// LAYER 9: WATCHDOG THREAD (SILENT CRASH DETECTION)
// ============================================================================
DWORD WINAPI WatchdogThreadProc(LPVOID lpParam)
{
	while (InterlockedCompareExchange(&g_bShuttingDown, 0, 0) == 0)
	{
		DWORD currentTime = GetTickCount();
		DWORD lastHeartbeat = g_dwLastHeartbeat;

		// Check if main thread is alive
		if (lastHeartbeat > 0)
		{
			DWORD elapsed = currentTime - lastHeartbeat;
			if (elapsed > (WATCHDOG_INTERVAL_MS * 3)) // 15 seconds without heartbeat = frozen
			{
				FILE* log = nullptr;
				errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
				if (log)
				{
					fprintf(log, "=================================================\n");
					WriteTimeStamp(log);
					fprintf(log, "CRASH TYPE: WATCHDOG - SILENT CRASH/FREEZE DETECTED\n");
					fprintf(log, "Main thread has not responded for %lu ms\n", elapsed);
					fprintf(log, "Last heartbeat: %lu\n", lastHeartbeat);
					fprintf(log, "Current time: %lu\n", currentTime);
					fprintf(log, "=================================================\n\n");
					fflush(log);
					fclose(log);
				}

				char msg[512];
				sprintf_s(msg, sizeof(msg), "Application appears to be frozen.\nPlease check %s for details.", GetCrashLogFileName());
				MessageBoxA(NULL, msg, "Application Freeze Detected", MB_OK | MB_ICONWARNING);

				// Force terminate
				TerminateProcess(GetCurrentProcess(), 1);
			}
		}

		Sleep(WATCHDOG_INTERVAL_MS);
	}

	return 0;
}

// ============================================================================
// INITIALIZATION: INSTALL ALL CRASH HANDLERS
// ============================================================================
void InitializeCrashHandlers()
{
	// Initialize critical section for thread-safe logging
	InitializeCriticalSection(&g_CrashLogCS);
	g_bCrashLogCSInit = true;

	// Write startup marker
	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (log)
	{
		fprintf(log, "\n\n");
		fprintf(log, "#################################################\n");
		WriteTimeStamp(log);
		fprintf(log, "APPLICATION STARTED - CRASH DETECTION ACTIVE\n");
		fprintf(log, "#################################################\n\n");
		fflush(log);
		fclose(log);
	}

	// Layer 1: Vectored Exception Handler (HIGHEST priority - called first)
	g_hVectoredHandler = AddVectoredExceptionHandler(1, VectoredExceptionHandler);

	// Layer 2: Unhandled Exception Filter (backup for SEH)
	SetUnhandledExceptionFilter(UnhandledExceptionHandler);

	// Layer 3: C++ terminate handler
	std::set_terminate(TerminateHandler);

	// Layer 4: C++ unexpected handler
	std::set_unexpected(UnexpectedHandler);

	// Layer 5: Pure virtual call handler
	_set_purecall_handler(PureCallHandler);

	// Layer 6: Invalid parameter handler
	_set_invalid_parameter_handler(InvalidParameterHandler);

	// Layer 7: New handler (out of memory)
	_set_new_handler(NewHandler);

	// Layer 8: Signal handlers
	signal(SIGABRT, SignalHandler);
	signal(SIGFPE, SignalHandler);
	signal(SIGILL, SignalHandler);
	signal(SIGINT, SignalHandler);
	signal(SIGSEGV, SignalHandler);
	signal(SIGTERM, SignalHandler);

	// Layer 9: Watchdog thread for silent crashes
	g_dwLastHeartbeat = GetTickCount();
	g_hWatchdogThread = CreateThread(NULL, 0, WatchdogThreadProc, NULL, 0, NULL);

	// Write confirmation
	DEBUG_LOG("=== MULTI-LAYER CRASH DETECTION INITIALIZED ===");
	DEBUG_LOG("Layer 1: Vectored Exception Handler - ACTIVE");
	DEBUG_LOG("Layer 2: Unhandled Exception Filter - ACTIVE");
	DEBUG_LOG("Layer 3: C++ Terminate Handler - ACTIVE");
	DEBUG_LOG("Layer 4: C++ Unexpected Handler - ACTIVE");
	DEBUG_LOG("Layer 5: Pure Virtual Call Handler - ACTIVE");
	DEBUG_LOG("Layer 6: Invalid Parameter Handler - ACTIVE");
	DEBUG_LOG("Layer 7: New Handler (OOM) - ACTIVE");
	DEBUG_LOG("Layer 8: Signal Handlers - ACTIVE");
	DEBUG_LOG("Layer 9: Watchdog Thread - ACTIVE (checking every %dms)", WATCHDOG_INTERVAL_MS);
}

// ============================================================================
// SHUTDOWN: CLEANUP CRASH HANDLERS
// ============================================================================
void ShutdownCrashHandlers()
{
	DEBUG_LOG("=== SHUTTING DOWN CRASH DETECTION ===");

	// Signal watchdog to stop
	InterlockedExchange(&g_bShuttingDown, 1);

	// Wait for watchdog thread to exit
	if (g_hWatchdogThread)
	{
		WaitForSingleObject(g_hWatchdogThread, 2000);
		CloseHandle(g_hWatchdogThread);
		g_hWatchdogThread = NULL;
	}

	// Remove vectored handler
	if (g_hVectoredHandler)
	{
		RemoveVectoredExceptionHandler(g_hVectoredHandler);
		g_hVectoredHandler = NULL;
	}

	// Write shutdown marker
	FILE* log = nullptr;
	errno_t err = fopen_s(&log, GetCrashLogFileName(), "a");
	if (log)
	{
		fprintf(log, "\n");
		fprintf(log, "#################################################\n");
		WriteTimeStamp(log);
		fprintf(log, "APPLICATION SHUTDOWN - NORMAL EXIT\n");
		fprintf(log, "#################################################\n\n");
		fflush(log);
		fclose(log);
	}

	// Cleanup critical section
	if (g_bCrashLogCSInit)
	{
		DeleteCriticalSection(&g_CrashLogCS);
		g_bCrashLogCSInit = false;
	}

	DEBUG_LOG("Crash detection shutdown complete");
}

// ============================================================================
// HEARTBEAT: UPDATE WATCHDOG (CALL THIS IN MAIN LOOP)
// ============================================================================
void UpdateHeartbeat()
{
	g_dwLastHeartbeat = GetTickCount();
}

//#include ".\Dummper\cDumper.hpp"

// Global debug log instance (used by DEBUG_LOG macros throughout codebase)
CDebugLog g_DebugLog;

bool			g_bInstallStart = false;

CsLog			g_CriticalLog;

int				g_nScreenWidth = DEFAULT_SCREEN_WIDTH;
int				g_nScreenHeight = DEFAULT_SCREEN_HEIGHT;
float			g_fDeltaTime = 0.0f;
NiRenderer*		g_pRenderer = NULL;
//eLOOP_PLAY_STATE	g_eLoopPlayState = LPS_NONE;

volatile bool g_bActive = false;
bool		g_bUseFilePack = false;

#ifdef IME_WINDOW_POSITION
int		g_nIMEWidth  = 0;
int		g_nIMEHeight = 0;
bool	g_bIMEPosition = false;
#endif//IME_WINDOW_POSITION


bool g_bFirstLoding = true;
bool g_bFirstConnetChar = false;

// //////////////////////////////////////////////////////////////////////////////////////////////
// //																							//
// //																							//
// //																							//
// //////////////////////////////////////////////////////////////////////////////////////////////
void Release()
{
#ifdef USE_BARCODE_REDER
	nsBARCODE::FreeLibrary();
#endif//USE_BARCODE_REDER

#ifdef USE_DUMPER
	g_Dumper.SetCodeState( cDumper::SERVER );
#endif//_GIVE

	net::stop();
	net::end();

#ifdef USE_DUMPER
	g_Dumper.SetCodeState( cDumper::NORMAL );
	g_Dumper.SetCodeState( cDumper::GBShutDown );
#endif//_GIVE

	SAFE_NIDELETE( g_pEngine );
	CEngine::ShutDown();
}

//---------------------------------------------------------------------------
//---------------------------------------------------------------------------

bool GetUsingFilePack()
{

#ifdef _DEBUG
/*	cProfile x1("./dmo.ini");
	if( x1.GetInt("DEBUG", "FilePack") == 1)
		return true;
	else
		return false;*/
	return true;
#elif defined _GIVE
	return true;
#elif defined PC_BANG_SERVICE_TEST	//Produção do CLA de acesso ao servidor Alpha relacionado ao teste da sala de PC
	return true;
#else//_DEBUG
		return true;
#endif	//_DEBUG

}

//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
bool Kor_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Kor );

	if( bSkipAuth )
		return true;

	size_t size = tokkens.size();
	if( size < 3 )
	{
		CsMessageBox( MB_OK, _LAN( "Por favor, corra no lançador !!" ) );
		return false;
	}

	for( size_t n = 0; n < size; ++n )
	{
		std::string value = tokkens[n];
		switch( n )
		{
		case 0:	GLOBALDATA_ST.SetAccountID( value );	break;// User ID
		case 1:	GLOBALDATA_ST.SetAccountPW( value );	break;// User PW
		case 2: GLOBALDATA_ST.SetUserType( value ); break;
		}
	}
	return true;
};

bool USA_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Eng );

#ifdef _GIVE
	bSkipAuth = true;
#endif

	if( bSkipAuth )
		return true;

	if( tokkens.empty() )
	{
		CsMessageBox( MB_OK, _LAN( "z" ) );
		return false;
	}

	if( tokkens[0].compare( "Aeria" ) == 0 )
	{
		size_t size = tokkens.size();
		if( size < 3 )
		{
			CsMessageBox( MB_OK, _LAN( "Y" ) );
			return false;
		}

		GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Aeria );
		GLOBALDATA_ST.SetAuthCode( tokkens[1] );
		GLOBALDATA_ST.SetAccountID( tokkens[2] );
		GLOBALDATA_ST.SetAccountPW( "AeriaUser" );
	}
	else if( tokkens[0].compare( DIMA_OAUTH_KEY_VALUE ) != 0 )
	{
		CsMessageBox( MB_OK, _LAN( "S" ) );
		return false;
	}

	return true;
};

bool Steam_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Eng );
#ifdef VERSION_STEAM

	if( !bSkipAuth )
	{
		if( tokkens.empty() || tokkens[0].compare( DIMA_OAUTH_KEY_VALUE ) != 0 )
		{
			CsMessageBox( MB_OK, _LAN( "Por favor, corra no lançador !!" ) );
			return false;
		}
	}

	CREATE_SINGLETON( Steam::CSteam_Client );
	if( !STEAM_ST.InitSteam() )
	{
		DESTROY_SINGLETON( STEAM_STPTR );
		return false;
	}

	Steam::UserData sUserData;
	STEAM_ST.GetUserData( sUserData );

	std::string userID;
	DmCS::StringFn::FormatA( userID, "%I64d", sUserData.m_cSteamID.ConvertToUint64() );
	GLOBALDATA_ST.SetAccountID( userID );
	GLOBALDATA_ST.SetAccountPW( "SteamUser" );
	GLOBALDATA_ST.SetUserType("STEAM");
	return true;
#else
	return false;
#endif
};

bool Hongkong_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{ 
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Hongkong );
	if( bSkipAuth )
		return true;

	if( tokkens.empty() || tokkens[0].compare( "true" ) != 0 )
	{
		CsMessageBox( MB_OK, _LAN( "Execute-o a partir do lançador!!" ) );
		return false;
	}

	return true;
};

bool Taiwan_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Taiwan );
	if( bSkipAuth )
		return true;

	if( tokkens.empty() || tokkens[0].compare( "true" ) != 0 )
	{
		CsMessageBox( MB_OK, _LAN( "런쳐에서 실행하여 주십시오!!" ) );
		return false;
	}
	return true;
};

bool Thailand_Command( std::vector<std::string> const& tokkens, bool bSkipAuth )
{
	GLOBALDATA_ST.SetLanguage( GData::eLanguage_Thailand );
	if( bSkipAuth )
		return true;

	if( tokkens.empty() || tokkens[0].compare( "true" ) != 0 )
	{
		CsMessageBox( MB_OK, _LAN( "런쳐에서 실행하여 주십시오!!" ) );
		return false;
	}
	return true;
};

bool SetCommandParameter( LPTSTR lpszCmdLine )
{
	std::string cmdParam;
	DmCS::StringFn::ToMB( lpszCmdLine, cmdParam );

	std::vector<std::string> tokken;
	DmCS::StringFn::Cut( cmdParam, " ", tokken );

	bool bSkipAuth = false;

#ifndef _GIVE
	bSkipAuth = true;
#endif

	switch( GLOBALDATA_ST.GetConnectionCountryType() )
	{
	case GData::eCountry_Aeria:
	case GData::eCountry_GSP:		return USA_Command( tokken, bSkipAuth );
	case GData::eCountry_Kor:		return Kor_Command( tokken, bSkipAuth );
	case GData::eCountry_Steam:		return Steam_Command( tokken, bSkipAuth );
	case GData::eCountry_Thailand:	return Thailand_Command( tokken, bSkipAuth );
	case GData::eCountry_Taiwan:	return Taiwan_Command( tokken, bSkipAuth );
	case GData::eCountry_Hongkong:	return Hongkong_Command( tokken, bSkipAuth );
	default:
		return false;
	}
}

int APIENTRY _tWinMain( HINSTANCE p_hInstance,
                        HINSTANCE p_hPrevInstance,
                        LPTSTR    p_lpszCmdLine,
                        int       p_iCmdShow )
{
	// Initialize multi-layer crash detection system
	InitializeCrashHandlers();

	DEBUG_LOG("=== WinMain Entry Point ===");
	DEBUG_LOG("Command Line: %S", p_lpszCmdLine);
	DEBUG_LOG("HINSTANCE: 0x%p", p_hInstance);

#ifdef USECONSOLE
	DEBUG_LOG("Console mode enabled (USECONSOLE defined)");
	FILE	*pStream = NULL;
	AllocConsole();
	freopen_s(&pStream, "CONIN$", "r", stdin);
	freopen_s(&pStream, "CONOUT$", "w", stderr);
	freopen_s(&pStream, "CONOUT$", "w", stdout);

	//_crtBreakAlloc = 232352;	//{,,msvcr100d.dll}	_CrtSetBreakAlloc(num);
	//_CrtSetDbgFlag( _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF );
#else
	DEBUG_LOG("Console mode disabled");
#endif

	int iRet = 0;
#ifdef _GIVE 	
	int nProcessCount = 1;
#else	
	int nProcessCount = 10;
#endif

	// Verificação de execução duplicada
	DEBUG_LOG("Checking for duplicate process (limit: %d)", nProcessCount);
	if( ProcessKill(nProcessCount) == false )
	{
		DEBUG_LOG("ProcessKill failed - duplicate process detected or error");
		return iRet;
	}
	DEBUG_LOG("Process check passed");

	// Registro da função de conversão de string
	DEBUG_LOG("Setting string conversion functions");
	DmCS::StringFn::SetConvFn(  &App::CWin32App::UnicodeToUTF8,
								&App::CWin32App::UnicodeToMultiByte,
								&App::CWin32App::UTF8ToUnicode,
								&App::CWin32App::MultiByteToUnicode );

	DEBUG_LOG("Creating global data singleton");
	CREATE_SINGLETON(GData::CGlobalData);	// Gerenciador de dados global

#ifdef VERSION_KOR
	DEBUG_LOG("Setting country type: Korea");
	GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Kor );
#elif defined(VERSION_USA)
	#ifdef VERSION_STEAM
		DEBUG_LOG("Setting country type: Steam (USA)");
		GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Steam );
	#else
		DEBUG_LOG("Setting country type: GSP (USA)");
		GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_GSP );
	#endif
#elif defined(VERSION_HK)
	DEBUG_LOG("Setting country type: Hong Kong");
	GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Hongkong );
#elif defined(VERSION_TW)
	DEBUG_LOG("Setting country type: Taiwan");
	GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Taiwan );
#elif defined(VERSION_TH)
	DEBUG_LOG("Setting country type: Thailand");
	GLOBALDATA_ST.SetConnectionCountryType( GData::eCountry_Thailand );
#endif

	DEBUG_LOG("Setting command line parameters");
	if( !SetCommandParameter(p_lpszCmdLine) )
	{
		DEBUG_LOG("SetCommandParameter failed - exiting");
		DESTROY_SINGLETON(GLOBALDATA_STPTR);
		return iRet;
	}
	DEBUG_LOG("Command parameters set successfully");

	//
	DEBUG_LOG("Setting current directory to exe position");
	nBase::SetCurDir2ExeFilePos();

#ifdef SPLASH_LOGO
	DEBUG_LOG("SPLASH_LOGO defined - creating splash screen");
	CSplash splash( _T( "Data\\NP\\Splash\\Splash.bmp" ), RGB(255, 0, 255));
	splash.ShowSplash();
#else
	DEBUG_LOG("SPLASH_LOGO not defined");
#endif//SPLASH_LOGO

#ifdef USE_DUMPER
	DEBUG_LOG("USE_DUMPER defined - initializing dumper");
	g_Dumper;
	EnableNetLog( false );
#else
	DEBUG_LOG("USE_DUMPER not defined");
#endif //_GIVE

#ifdef SDM_DEF_XIGNCODE3_20181107
	DEBUG_LOG("XignCode defined - initializing");
	if( !XignCode_Initialize() )
	{
		DEBUG_LOG("XignCode initialization FAILED - exiting");
		return iRet;
	}
	DEBUG_LOG("XignCode initialized successfully");
#else
	DEBUG_LOG("XignCode not defined");
#endif

	DEBUG_LOG("Initializing CriticalLog");
	g_CriticalLog.Init( _T( "CriticalLog" ), true, false );
	g_CriticalLog.DeleteFile();

	g_CriticalLog.Log( _T("g_Dumper Create") );

	DEBUG_LOG("Checking UserData folder");
	g_bInstallStart = ( _taccess_s( _T( "UserData" ), 0 ) != 0 );
	DEBUG_LOG("Install start: %d", g_bInstallStart);

	DEBUG_LOG("Reading version file: %s", VERSION_FILE);
	cProfile x3( VERSION_FILE );
	int nVersion = x3.GetInt("VERSION", "version");
	GLOBALDATA_ST.SetDownloadPatchVersion( nVersion );
	DEBUG_LOG("Version: %d", nVersion);
	//DUMPLOGA( "DownloadVersion : %d", nVersion);

	DEBUG_LOG("Getting module file name");
	TCHAR name[MAX_PATH] = { 0, };
	GetModuleFileName(NULL, name, MAX_PATH);
	WORD wMajor;	WORD wMinor;	WORD wbuild;	WORD wRev;
	DmCS::FileFn::GetFileVersionInfos(name, wMajor, wMinor, wbuild, wRev);
	DEBUG_LOG("Client version: %d.%d.%d.%d", wMajor, wMinor, wbuild, wRev);

#ifdef USE_DUMPER
	DUMPLOGW( "Client File Name : %s", name);
	DUMPLOGA( "ClientVersoin : %d.%d.%d.%d", wMajor, wMinor, wbuild, wRev);
	std::string exeHash = DmCS::sha256_file( name );
	DUMPLOGA( "Client Hash : %s", exeHash.c_str() );
#endif

	// Gamebryo Init
	DEBUG_LOG("Initializing Gamebryo engine");
	CEngine::GBInit();
	DEBUG_LOG("Gamebryo initialized");

	g_bUseFilePack = GetUsingFilePack();
	DEBUG_LOG("Use file pack: %d", g_bUseFilePack);
	std::list<std::string> vecReadFiles;
	//CsMessageBox(MB_OK, _T("Vai ler o arquivo pacote?"));
	if( g_bUseFilePack )
	{
		DEBUG_LOG("Adding file packs to load list");
		//CsMessageBoxA(MB_OK, "Tentando ler o pacote de arquivos de %s!", GLOBALDATA_ST.GetLoadResourceFile());
		vecReadFiles.push_back(GLOBALDATA_ST.GetLoadResourceFile());
		vecReadFiles.push_back(GLOBALDATA_ST.GetLoadTableFile());
	}

	DEBUG_LOG("Initializing File Pack System");
	if( !CsFPS::CsFPSystem::Initialize( g_bUseFilePack, vecReadFiles, false ) )
	{
		DEBUG_LOG("***** FILE PACK SYSTEM INITIALIZATION FAILED *****");
		DEBUG_LOG("Table load failed - this is the exit point!");
#ifdef SPLASH_LOGO
		splash.CloseSplash();
#endif
		DESTROY_SINGLETON(GLOBALDATA_STPTR);
		CsMessageBox( MB_OK, L"Table Load False" );
		DEBUG_LOG("Showing error message box and exiting");
		return iRet;
	}
	DEBUG_LOG("File Pack System initialized successfully");

	DEBUG_LOG("Creating cResist object");
	g_pResist = NiNew cResist;
	g_pResist->Init();
	DEBUG_LOG("cResist initialized");

	// Set screen resolution from Resist settings BEFORE creating window
	// This ensures the window is created at the correct resolution from the start
	g_nScreenWidth = g_pResist->m_Global.s_nResolutionWidth;
	g_nScreenHeight = g_pResist->m_Global.s_nResolutionHeight;
	DEBUG_LOG("Screen resolution set from Resist: %dx%d", g_nScreenWidth, g_nScreenHeight);

	// Initialize secondary password configuration
	DEBUG_LOG("Setting secondary password: %s", DISABLE_SECONDARY_PASSWORD ? "DISABLED" : "ENABLED");
	cCliAccount::SetSecondaryPasswordEnabled(!DISABLE_SECONDARY_PASSWORD);
	DEBUG_LOG("Secondary password configured");


#ifdef SPLASH_LOGO
	Sleep( 2500 );//  Close the splash screen
	splash.CloseSplash();
#endif//SPLASH_LOGO

	DEBUG_LOG("Preparing game application");
	dm_string_t title;
	DmCS::StringFn::Format(title, _T("Client Version %d.%d.%d(%d)"), wMajor, wMinor, wbuild, wRev);
	TCHAR lpszName[] = _T( "DMO" );

	DEBUG_LOG("Creating CGameApp singleton");
	CREATE_SINGLETON(App::CGameApp);

	DEBUG_LOG("Starting game application (window creation)");
	DEBUG_LOG("Creating window with size: %dx%d", g_nScreenWidth, g_nScreenHeight);
	if( GAMEAPP_ST.Startup( lpszName, title.c_str(), 0, 0, g_nScreenWidth, g_nScreenHeight, FALSE ) )
	{
		DEBUG_LOG("Game application startup SUCCESSFUL");
#ifdef DEF_CORE_NPROTECT
		DEBUG_LOG("nProtect defined - initializing");
		if( nProtect_Init() == TRUE )
		{
			nProtect_SetHwnd(GAMEAPP_ST.GetHWnd());
			DEBUG_LOG("nProtect initialized successfully");
#else
		DEBUG_LOG("nProtect NOT defined");
#endif
			DEBUG_LOG("Entering main game loop (GAMEAPP_ST.Run)");
			iRet = GAMEAPP_ST.Run();
			DEBUG_LOG("Main game loop exited with code: %d", iRet);

#ifdef DEF_CORE_NPROTECT
		}
		else
		{
			DEBUG_LOG("nProtect initialization FAILED");
		}
#endif
	}
	else
	{
		DEBUG_LOG("***** GAME APPLICATION STARTUP FAILED *****");
		DEBUG_LOG("Window creation or initialization failed");
	}

	if( g_pResist != NULL )
	{
#ifdef GUILD_MARK_DOWN
		if( g_pDataMng && g_pDataMng->GetGuildMark() )
			g_pDataMng->GetGuildMark()->ResetCheck();
#endif
		g_pResist->SaveGlobal();
		SAFE_NIDELETE( g_pResist );
	}

#ifdef VERSION_STEAM
	STEAM_ST.ReleaseSteam();
	DESTROY_SINGLETON( STEAM_STPTR );
#endif

	// App Shutdown
	GAMEAPP_ST.Shutdown();
	CsFPS::CsFPSystem::Destroy();

	if( GAMEAPP_STPTR )
		DESTROY_SINGLETON(GAMEAPP_STPTR);	

	if( GLOBALDATA_STPTR )
		DESTROY_SINGLETON( GLOBALDATA_STPTR );

#ifdef DEF_CORE_NPROTECT
	nProtect_End();
#endif

#ifdef SDM_DEF_XIGNCODE3_20181107
	XignCode_UnInitialize();
#endif

#ifdef USECONSOLE
	fclose( pStream );
	FreeConsole();		//Libere o console atribuído
	_CrtCheckMemory();
	_CrtMemDumpAllObjectsSince(0);
#endif

	Release();

	DEBUG_LOG("=== WinMain Exiting Normally ===");
	DEBUG_LOG("Return Code: %d", iRet);

	// Shutdown crash detection system
	ShutdownCrashHandlers();

	return iRet;
}