// NCM865 Wi-Fi Driver Installer
//
// Small launcher used to run the boot probe with administrator rights. It
// keeps the UAC consent dialog meaningful: the shell sees a signed program
// named after the driver instead of a bare shell command.

#include <windows.h>
#include <wchar.h>

static void LogLine(const wchar_t *text)
{
    wchar_t path[MAX_PATH];
    wchar_t line[1024];
    DWORD written = 0;

    if (!GetEnvironmentVariableW(L"NCM865_LOG", path, MAX_PATH))
        return;
    if (!path[0])
        return;
    swprintf_s(line, _TRUNCATE, L"%s\r\n", text);
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    WriteFile(file, line, (DWORD)(wcslen(line) * sizeof(wchar_t)), &written, NULL);
    CloseHandle(file);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR commandLine, int show)
{
    wchar_t directory[MAX_PATH];
    wchar_t script[MAX_PATH];
    wchar_t inf[MAX_PATH];
    wchar_t parameters[2048];
    SHELLEXECUTEINFOW info;
    DWORD exitCode = 1;

    (void)instance;
    (void)previous;
    (void)commandLine;
    (void)show;

    if (!GetModuleFileNameW(NULL, directory, MAX_PATH))
        return 1;
    *wcsrchr(directory, L'\\') = L'\0';

    swprintf_s(script, _TRUNCATE, L"%s\\run-boot-probe.ps1", directory);
    swprintf_s(inf, _TRUNCATE, L"%s\\ncm865-diag.inf", directory);

    LogLine(L"NCM865 installer started");

    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    info.lpVerb = L"open";
    info.lpFile = L"powershell.exe";
    swprintf_s(parameters, _TRUNCATE,
               L"-NoProfile -ExecutionPolicy Bypass -File \"%s\" -Inf \"%s\"",
               script, inf);
    info.lpParameters = parameters;
    info.lpDirectory = directory;

    if (!ShellExecuteExW(&info)) {
        LogLine(L"ShellExecuteEx failed");
        return 1;
    }

    WaitForSingleObject(info.hProcess, INFINITE);
    GetExitCodeProcess(info.hProcess, &exitCode);
    CloseHandle(info.hProcess);
    LogLine(L"NCM865 installer finished");
    return (int)exitCode;
}
