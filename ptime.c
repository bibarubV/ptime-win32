#define __USE_MINGW_ANSI_STDIO 0

#include <stdio.h>
#include <windows.h>
#ifdef MSC_VER /* use -lwinmm with mingw */
#pragma comment(lib, "Winmm.lib")
#endif

void printCopyright(void) {
    puts("\nptime 1.0 for Win32, Freeware - http://www.pc-tools.net/");
    puts("Copyright(C) 2002, Jem Berkes <jberkes@pc-tools.net>\n");
}

void printHelp(void) {
    puts("Syntax: ptime command [arguments ...]\n");
    puts("ptime will run the specified command and measure the execution time");
    puts("(run time) in seconds, accurate to 5 millisecond or better. It is an");
    puts("automatic process timer, or program timer.");
}

int wmain(int argc, wchar_t *argv[]) {
	wchar_t *commandLine, *commandToExecute;
    char *elapsedTimeFormat;
    HANDLE stdoutHandle;
	size_t lengthOfPtimePath;
#ifdef USE_QPC
    LARGE_INTEGER frequency, startTime, endTime = {0};
#else
	DWORD startTime, endTime;
#endif
	double elapsedTime;
#ifdef USE_CREATE_PROCESS
    BOOL bResult;
    DWORD lastError;
    PROCESS_INFORMATION processInformation = {0};
    STARTUPINFO startupInfo = {0};
#endif

    printCopyright();
    if (argc == 1) { /* print the help message if no arguments were passed */
        printHelp();
        return -1;
    }

    commandLine = GetCommandLineW();

    lengthOfPtimePath = wcslen(argv[0]) + 1; /* 1 for the space */
    if (commandLine[0] == L'\"')
        lengthOfPtimePath += 2; /* account for the quotes around the exe path */
    if (commandLine[lengthOfPtimePath] == L' ') /* check if there's still an extra space left (hello windows 8) */
        lengthOfPtimePath += 1;

    if (lengthOfPtimePath >= wcslen(commandLine)) {
        fprintf(stderr, "Error parsing command line");
        return -1;
    }

#ifdef USE_CREATE_PROCESS
    startupInfo.cb = sizeof(STARTUPINFO);
#endif

    commandToExecute = &commandLine[lengthOfPtimePath];
    stdoutHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    printf("=== ");
    WriteConsoleW(stdoutHandle, commandToExecute, wcslen(commandToExecute), NULL, NULL); /* wprintf does not properly in older versions of the MSVCRT, hence this fuckery */
    printf(" ===\n");

#ifdef USE_QPC
    elapsedTimeFormat = "\nExecution time: %.7f s\n";
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&startTime);
#else
    elapsedTimeFormat = "\nExecution time: %.3f s\n";
    timeBeginPeriod(1);
    startTime = timeGetTime();
#endif

#ifdef USE_CREATE_PROCESS
    bResult = CreateProcessW(NULL, commandToExecute, NULL, NULL, FALSE, NORMAL_PRIORITY_CLASS, NULL, NULL, &startupInfo, &processInformation);
    if (!bResult) {
        fprintf(stderr, "\nERROR: ");
        lastError = GetLastError();
        switch (lastError) {
            case 2:
                fprintf(stderr, "The system cannot find the file specified.\n");
                break;
            case 740:
                fprintf(stderr, "The requested operation requires elevation.\n");
                break;
            default:
                fprintf(stderr, "code %lu\n", lastError);
        }
        return -1;
    }
    WaitForSingleObject(processInformation.hProcess, INFINITE);
#else
    _wsystem(commandToExecute);
#endif

#ifdef USE_QPC
    QueryPerformanceCounter(&endTime);
    elapsedTime = (double)(endTime.QuadPart - startTime.QuadPart) / frequency.QuadPart;
#else
    endTime = timeGetTime();
    timeEndPeriod(1);
    elapsedTime = (double)(endTime - startTime) / 1000;
#endif

    printf(elapsedTimeFormat, elapsedTime);

#ifdef USE_CREATE_PROCESS
    CloseHandle(processInformation.hProcess);
    CloseHandle(processInformation.hThread);
#endif
        
    return 0;
}
