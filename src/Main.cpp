#include "stdafx.h"

int main(int argc, char *argv[])
{
#if OS_NAME == OS_WINDOWS
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    _set_error_mode(_OUT_TO_MSGBOX); // failed assert can be ignored in message box
#endif
    gSystem.Run(argc - 1, argv + 1);
    return 0;
}