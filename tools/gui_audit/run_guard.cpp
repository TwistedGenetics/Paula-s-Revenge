// (NEW-031) see run_guard.h. Plain C++ and the platform's own API, in a file of its own so <windows.h> stays out of the
// tests' JUCE code.
#include "run_guard.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <exception>
#include <string>

#if defined (_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <psapi.h>
 #include <dbghelp.h>
 #if defined (_MSC_VER)
  #pragma comment (lib, "dbghelp.lib")
  #pragma comment (lib, "psapi.lib")
 #endif
#else
 #include <sys/resource.h>
 #if defined (__APPLE__)
  #include <execinfo.h>
 #endif
#endif
namespace prv_native { std::string whatWasThrown (std::exception_ptr); }

namespace prv_test
{
namespace
{
    char program[64] = "test";
    char section[160] = "(before the first section)";
    char lastCheck[240] = "(none)";
    int checksDone = 0;
    char doing[16][120] = {};
    unsigned doingCount = 0;

    void copyText (char* dst, std::size_t n, const char* src)
    {
        std::size_t i = 0;   // (not strncpy: MSVC warns on it)
        for (; src != nullptr && src[i] != 0 && i + 1 < n; ++i) dst[i] = src[i];
        dst[i] = 0;
    }

    void where()
    {
        std::printf ("%s: in section: %s\n%s: checks completed: %d; the last one printed: %s\n", program, section, program, checksDone, lastCheck);
        for (unsigned i = doingCount > 16 ? doingCount - 16 : 0; i < doingCount; ++i) std::printf ("%s: operation %u%s: %s\n", program, i + 1, i + 1 == doingCount ? " (the last)" : "", doing[i % 16]);
        std::fflush (stdout);
    }

   #if defined (_WIN32)
    // the stack from a context: module + offset always, function / file / line where the .pdb is found
    void printStack (const CONTEXT& from)
    {
        HANDLE proc = GetCurrentProcess(), thread = GetCurrentThread();
        SymSetOptions (SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        const bool syms = SymInitialize (proc, nullptr, TRUE) != FALSE;
        CONTEXT c = from;
        STACKFRAME64 f;
        std::memset (&f, 0, sizeof (f));
       #if defined (_M_X64) || defined (__x86_64__)
        const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
        f.AddrPC.Offset = c.Rip; f.AddrFrame.Offset = c.Rbp; f.AddrStack.Offset = c.Rsp;
       #elif defined (_M_ARM64) || defined (__aarch64__)
        const DWORD machine = IMAGE_FILE_MACHINE_ARM64;
        f.AddrPC.Offset = c.Pc; f.AddrFrame.Offset = c.Fp; f.AddrStack.Offset = c.Sp;
       #else
        const DWORD machine = IMAGE_FILE_MACHINE_I386;
        f.AddrPC.Offset = c.Eip; f.AddrFrame.Offset = c.Ebp; f.AddrStack.Offset = c.Esp;
       #endif
        f.AddrPC.Mode = AddrModeFlat; f.AddrFrame.Mode = AddrModeFlat; f.AddrStack.Mode = AddrModeFlat;
        std::printf ("%s: stack%s:\n", program, syms ? "" : " (no symbols)");
        for (int i = 0; i < 40; ++i)
        {
            if (! StackWalk64 (machine, proc, thread, &f, &c, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr) || f.AddrPC.Offset == 0)
                break;
            const DWORD64 pc = f.AddrPC.Offset;
            char modPath[MAX_PATH] = "?";
            HMODULE mod = nullptr;
            if (GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) (ULONG_PTR) pc, &mod))
                GetModuleFileNameA (mod, modPath, MAX_PATH);
            const char* modName = std::strrchr (modPath, '\\');
            modName = modName != nullptr ? modName + 1 : modPath;
            const unsigned long long offset = (unsigned long long) (pc - (DWORD64) (ULONG_PTR) mod);
            union { SYMBOL_INFO info; char bytes[sizeof (SYMBOL_INFO) + 256]; } sym;
            std::memset (&sym, 0, sizeof (sym));
            sym.info.SizeOfStruct = sizeof (SYMBOL_INFO); sym.info.MaxNameLen = 255;
            DWORD64 symDisp = 0; DWORD lineDisp = 0;
            IMAGEHLP_LINE64 line; std::memset (&line, 0, sizeof (line)); line.SizeOfStruct = sizeof (line);
            const bool haveSym = syms && SymFromAddr (proc, pc, &symDisp, &sym.info);
            const bool haveLine = syms && SymGetLineFromAddr64 (proc, pc, &lineDisp, &line);
            std::printf ("  #%02d %s+0x%llx  %s", i, modName, offset, haveSym ? sym.info.Name : "?");
            if (haveLine) std::printf ("  %s:%lu", line.FileName, (unsigned long) line.LineNumber);
            std::printf ("\n");
        }
        std::fflush (stdout);
    }

    void stackHere()
    {
        CONTEXT c;
        std::memset (&c, 0, sizeof (c));
        RtlCaptureContext (&c);
        printStack (c);
    }

    const char* exceptionName (DWORD code)
    {
        switch (code)
        {
            case EXCEPTION_ACCESS_VIOLATION:      return "access violation";
            case EXCEPTION_STACK_OVERFLOW:        return "stack overflow";
            case EXCEPTION_ILLEGAL_INSTRUCTION:   return "illegal instruction";
            case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "integer divide by zero";
            case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array bounds exceeded";
            case EXCEPTION_IN_PAGE_ERROR:         return "in-page error";
            case EXCEPTION_PRIV_INSTRUCTION:      return "privileged instruction";
            case 0xE06D7363:                      return "an uncaught C++ exception (MSVC)";
            case 0xC0000409:                      return "stack buffer overrun / fail-fast";
            case 0xC0000374:                      return "heap corruption";
            default:                              return "unhandled exception";
        }
    }

    LONG WINAPI onUnhandled (EXCEPTION_POINTERS* ep)
    {
        const EXCEPTION_RECORD* r = ep->ExceptionRecord;
        std::printf ("\n%s: ABNORMAL END - %s, exception 0x%08lX at %p", program, exceptionName (r->ExceptionCode), (unsigned long) r->ExceptionCode, r->ExceptionAddress);
        if ((r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r->ExceptionCode == EXCEPTION_IN_PAGE_ERROR) && r->NumberParameters >= 2)
            std::printf (" (%s address %p)", r->ExceptionInformation[0] == 0 ? "reading" : r->ExceptionInformation[0] == 1 ? "writing" : "executing",
                         (void*) r->ExceptionInformation[1]);
        std::printf ("\n");
        where();
        if (r->ExceptionCode != EXCEPTION_STACK_OVERFLOW)   // (on the reserve stack: the walk itself could overflow it)
            printStack (*ep->ContextRecord);
        std::fflush (stdout);
        return EXCEPTION_EXECUTE_HANDLER;   // the process ends with the exception code as its status; no error-report dialog
    }

    void onAbortSignal (int)
    {
        std::printf ("\n%s: ABNORMAL END - abort() (SIGABRT)\n", program);
        where(); stackHere();
        std::_Exit (3);
    }

    void onInvalidParameter (const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
    {
        std::printf ("\n%s: ABNORMAL END - the C runtime's invalid-parameter handler\n", program);
        where(); stackHere();
        std::_Exit (4);
    }

    void onPureCall()
    {
        std::printf ("\n%s: ABNORMAL END - a pure virtual function call\n", program);
        where(); stackHere();
        std::_Exit (5);
    }
   #endif

    void onTerminate()
    {
        std::printf ("\n%s: ABNORMAL END - std::terminate", program);
        if (auto e = std::current_exception())
        {
            std::printf (" (an uncaught exception: %s)", prv_native::whatWasThrown (e).c_str());   // (NEW-088: the Mac's own exceptions by name and reason)
        }
        std::printf ("\n");
        where();
       #if defined (_WIN32)
        stackHere();
       #elif defined (__APPLE__)
        std::fflush (stdout);
        void* frames[28]; const int n = backtrace (frames, 28);
        if (char** names = backtrace_symbols (frames, n)) for (int i = 1; i < n; ++i) std::printf ("  %.150s\n", names[i]);
        std::fflush (stdout);
        std::signal (SIGABRT, SIG_DFL); std::abort();   // (not _Exit: so that macOS writes its own crash report, with every thread, as well)
       #endif
        std::_Exit (6);
    }
}

void installRunGuard (const char* name)
{
    copyText (program, sizeof (program), name);
    std::set_terminate (onTerminate);
   #if defined (_WIN32)
    SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    ULONG reserve = 64 * 1024;   // room for the handler after a stack overflow
    SetThreadStackGuarantee (&reserve);
    SetUnhandledExceptionFilter (onUnhandled);
   #if defined (_MSC_VER) || defined (_UCRT)
    _set_abort_behavior (0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);   // (no message box, no fail-fast after our handler)
   #endif
    std::signal (SIGABRT, onAbortSignal);
    _set_invalid_parameter_handler (onInvalidParameter);
    _set_purecall_handler (onPureCall);
   #endif
    // (macOS and Linux: no handlers of its own, so a sanitizer's own reports are not displaced; their crash ends are already
    // explicit in the shell's status)
}

void runGuardSection (const char* name)
{
    copyText (section, sizeof (section), name);
   #if defined (_WIN32)
    PROCESS_MEMORY_COUNTERS_EX m;
    std::memset (&m, 0, sizeof (m)); m.cb = sizeof (m);
    GetProcessMemoryInfo (GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*) &m, sizeof (m));
    DWORD handles = 0; GetProcessHandleCount (GetCurrentProcess(), &handles);
    std::printf ("        [run guard] %s: private %.1f MB, working set %.1f MB (peak %.1f MB), GDI objects %lu, USER objects %lu, handles %lu\n", name,
                 m.PrivateUsage / 1048576.0, m.WorkingSetSize / 1048576.0, m.PeakWorkingSetSize / 1048576.0,
                 (unsigned long) GetGuiResources (GetCurrentProcess(), GR_GDIOBJECTS), (unsigned long) GetGuiResources (GetCurrentProcess(), GR_USEROBJECTS),
                 (unsigned long) handles);
   #elif defined (__linux__)
    long rss = -1, hwm = -1;
    if (FILE* f = std::fopen ("/proc/self/status", "r"))
    {
        char l[256];
        while (std::fgets (l, sizeof (l), f) != nullptr)
        {
            if (std::strncmp (l, "VmRSS:", 6) == 0) rss = std::atol (l + 6);
            if (std::strncmp (l, "VmHWM:", 6) == 0) hwm = std::atol (l + 6);
        }
        std::fclose (f);
    }
    std::printf ("        [run guard] %s: resident %.1f MB (peak %.1f MB)\n", name, rss / 1024.0, hwm / 1024.0);
   #else
    struct rusage u;
    std::memset (&u, 0, sizeof (u));
    getrusage (RUSAGE_SELF, &u);
    std::printf ("        [run guard] %s: peak resident %.1f MB\n", name, (double) u.ru_maxrss / 1048576.0);   // (bytes on macOS)
   #endif
    std::fflush (stdout);
}

void runGuardDoing (const char* what) { copyText (doing[doingCount++ % 16], sizeof (doing[0]), what); }

void runGuardProgress (const char* last, int checks)
{
    copyText (lastCheck, sizeof (lastCheck), last);
    checksDone = checks;
}
}
