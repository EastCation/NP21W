#include	"compiler.h"
#include	"taskmng.h"
#include	"np2.h"

void taskmng_exit(void) {
	
	PostMessage(g_hWndMain, WM_CLOSE, 0, 0);
}

