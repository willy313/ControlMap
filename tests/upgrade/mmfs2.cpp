// A stand-in for Fusion's mmfs2.dll, without which the extension cannot be loaded. run.ps1 writes exports.h: everything that
// the extension wants from it. Only GetSurfacePrototype is called in the test, all others end the program.
#include <windows.h>
#include <cstdio>
#include "exports.h"

extern "C" void notForTheTest()
{
	std::puts("FAILED: the extension called a function of Fusion that the test does not have");
	std::fflush(stdout);
	ExitProcess(1);
}
extern "C" BOOL __stdcall getSurfacePrototype(void**, int, int, int) { return TRUE; }
