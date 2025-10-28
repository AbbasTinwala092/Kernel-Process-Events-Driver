#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>

#define IOCTL_GET_PROCINFO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef enum _MON_EVENT_TYPE {
    EVENT_TYPE_PROCESS,
    EVENT_TYPE_THREAD
} MON_EVENT_TYPE;

typedef struct _EVENT_INFO {
    MON_EVENT_TYPE Type;
    ULONG ProcessId;
    ULONG ParentId;
    ULONG ThreadId;
    BOOLEAN IsCreate;
    WCHAR ImageName[260];
    WCHAR CommandLine[521];
} EVENT_INFO;

// Helper: Convert WCHAR* to std::string (UTF-8)
std::string WideToUtf8(const WCHAR* wideStr)
{
    if (!wideStr || wideStr[0] == L'\0') return std::string();

    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, NULL, 0, NULL, NULL);
    if (sizeNeeded <= 0) return std::string();

    std::string strTo(sizeNeeded - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, &strTo[0], sizeNeeded, NULL, NULL);
    return strTo;
}

int main() {
    std::cout << "User Logger Started ->" << std::endl;

    HANDLE hDevice = CreateFile(
        L"\\\\.\\ProcMonLink",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        std::wcerr << L"Failed to open device. Error: " << GetLastError() << std::endl;
        system("pause");
        return 1;
    }
    else {
        std::cout << "Successfully opened device handle!\n";
    }

    const DWORD bufferSize = 1024 * sizeof(EVENT_INFO);
    EVENT_INFO eventList[128];
    DWORD bytesReturned;

    // Build log file path in the same directory as the exe
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    std::string exeDir(exePath);
    exeDir = exeDir.substr(0, exeDir.find_last_of("\\/"));
    std::string logPath = exeDir + "\\process_log.txt";

    std::ofstream logFile(logPath, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Failed to open log file for writing!" << std::endl;
        return 1;
    }

    std::cout << "Logging to: " << logPath << std::endl;

    while (true) {
        BOOL result = DeviceIoControl(
            hDevice,
            IOCTL_GET_PROCINFO,
            NULL,
            0,
            eventList,
            sizeof(eventList),
            &bytesReturned,
            NULL
        );

        if (!result) {
            std::cerr << "DeviceIoControl failed. Error: " << GetLastError() << std::endl;
        }
        else if (bytesReturned > 0) {
            int count = bytesReturned / sizeof(EVENT_INFO);
            std::cout << "IOCTL succeeded, received " << count << " event(s)." << std::endl;

            for (int i = 0; i < count; ++i) {
                if (eventList[i].Type == EVENT_TYPE_PROCESS) {
                    std::string imageName = WideToUtf8(eventList[i].ImageName);
                    std::string commandLine = WideToUtf8(eventList[i].CommandLine);

                    logFile << (eventList[i].IsCreate ? "[PROC CREATED] " : "[PROC TERMINATED] ")
                        << "PID: " << eventList[i].ProcessId
                        << ", Parent: " << eventList[i].ParentId;

                    std::cout << (eventList[i].IsCreate ? "[PROC CREATED] " : "[PROC TERMINATED] ")
                        << "PID: " << eventList[i].ProcessId
                        << ", Parent: " << eventList[i].ParentId;

                    if (!imageName.empty()) {
                        logFile << ", Image: " << imageName;
                        std::cout << ", Image: " << imageName;
                    }
                    if (!commandLine.empty()) {
                        logFile << ", Command Line: " << commandLine;
                        std::cout << ", Command Line: " << commandLine;
                    }


                    logFile << std::endl;
                    std::cout << std::endl;
                }
                else if (eventList[i].Type == EVENT_TYPE_THREAD) {
                    logFile << (eventList[i].IsCreate ? "[THREAD CREATED] " : "[THREAD TERMINATED] ")
                        << "TID: " << eventList[i].ThreadId
                        << ", Process: " << eventList[i].ProcessId
                        << std::endl;

                    std::cout << (eventList[i].IsCreate ? "[THREAD CREATED] " : "[THREAD TERMINATED] ")
                        << "TID: " << eventList[i].ThreadId
                        << ", Process: " << eventList[i].ProcessId
                        << std::endl;
                }
            }

            logFile.flush();
        }

        Sleep(1000); // Poll every second
    }

    logFile.close();
    CloseHandle(hDevice);
    return 0;
}
