// (NEW-031, Test Build 3 independent review) how a test program ends, said in its own log. Test tools only: nothing in the app.
//
// - Windows: an unhandled exception (access violation, stack overflow, an uncaught C++ exception), abort(), std::terminate,
//   a CRT invalid-parameter or pure-call error each print "ABNORMAL END", the exception code and the stack (function, file and
//   line when the program's .pdb is beside it), then end the process with a non-zero status. Fail-fast ends (heap
//   corruption, /GS) bypass every handler: then the log has no ABNORMAL END line, which says that too.
// - Every platform: a resource line at the start of each section (memory; on Windows also GDI / USER objects and handles),
//   and the section and the last check reached in the end message.
#pragma once

namespace prv_test
{
    void installRunGuard (const char* program);
    void runGuardSection (const char* section);                 // prints the resource line
    void runGuardDoing (const char* what);                      // the last few operations, for the end message only
    void runGuardProgress (const char* lastCheck, int checks);  // remembered for the end message only
}
