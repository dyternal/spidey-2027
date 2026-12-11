#include <windows.h>
#include <cstdio>
#include <cstring>

int main() {
    const char* gameDir = "D:\\Oyunlar\\Activision\\Spider-Man";
    char exePath[MAX_PATH];
    snprintf(exePath, MAX_PATH, "%s\\SpideyPC.exe", gameDir);

    char dllPath[MAX_PATH];
    GetModuleFileNameA(NULL, dllPath, MAX_PATH);
    char* lastSlash = strrchr(dllPath, '\\');
    if (lastSlash) {
        strcpy(lastSlash + 1, "spider.dll");
    }

    if (GetFileAttributesA(dllPath) == INVALID_FILE_ATTRIBUTES) {
        printf("HATA: spider.dll bulunamadi: %s\n", dllPath);
        return 1;
    }

    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};

    if (!CreateProcessA(exePath, NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, gameDir, &si, &pi)) {
        printf("HATA: SpideyPC.exe baslatilamadi! Kod: %lu\n", GetLastError());
        return 1;
    }

    // PEB uzerinden SpideyPC.exe taban adresini ve entry point konumunu oku
    CONTEXT ctx = {};
    ctx.ContextFlags = CONTEXT_INTEGER;
    GetThreadContext(pi.hThread, &ctx);

    DWORD imageBase = 0;
    ReadProcessMemory(pi.hProcess, (LPCVOID)(ctx.Ebx + 8), &imageBase, sizeof(DWORD), NULL);

    IMAGE_DOS_HEADER dosHeader = {};
    ReadProcessMemory(pi.hProcess, (LPCVOID)imageBase, &dosHeader, sizeof(dosHeader), NULL);

    IMAGE_NT_HEADERS32 ntHeaders = {};
    ReadProcessMemory(pi.hProcess, (LPCVOID)(imageBase + dosHeader.e_lfanew), &ntHeaders, sizeof(ntHeaders), NULL);

    LPVOID entryPoint = (LPVOID)(imageBase + ntHeaders.OptionalHeader.AddressOfEntryPoint);

    // Entry point'e gecici jmp -2 (EB FE) yaz ki ntdll loader baslatilsin
    BYTE origBytes[2] = {};
    BYTE loopBytes[2] = { 0xEB, 0xFE };
    DWORD oldProtect = 0;

    ReadProcessMemory(pi.hProcess, entryPoint, origBytes, 2, NULL);
    VirtualProtectEx(pi.hProcess, entryPoint, 2, PAGE_EXECUTE_READWRITE, &oldProtect);
    WriteProcessMemory(pi.hProcess, entryPoint, loopBytes, 2, NULL);
    FlushInstructionCache(pi.hProcess, entryPoint, 2);

    ResumeThread(pi.hThread);
    Sleep(100);

    // spider.dll enjekte et ve yuklendigini dogrula
    size_t pathLen = strlen(dllPath) + 1;
    LPVOID remoteMem = VirtualAllocEx(pi.hProcess, NULL, pathLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    DWORD remoteModule = 0;

    if (remoteMem) {
        WriteProcessMemory(pi.hProcess, remoteMem, dllPath, pathLen, NULL);

        LPTHREAD_START_ROUTINE loadLib = (LPTHREAD_START_ROUTINE)GetProcAddress(
            GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
        HANDLE hThread = CreateRemoteThread(pi.hProcess, NULL, 0, loadLib, remoteMem, 0, NULL);

        if (hThread) {
            WaitForSingleObject(hThread, INFINITE);
            GetExitCodeThread(hThread, &remoteModule);
            CloseHandle(hThread);
        }
        VirtualFreeEx(pi.hProcess, remoteMem, 0, MEM_RELEASE);
    }

    printf("spider.dll yukleme adresi: 0x%08lX\n", remoteModule);
    fflush(stdout);

    if (remoteModule == 0) {
        printf("HATA: spider.dll SpideyPC.exe icine yuklenemedi!\n");
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return 1;
    }

    // Orijinal entry point baytlarini geri yukle ve oyunu calistir
    SuspendThread(pi.hThread);
    WriteProcessMemory(pi.hProcess, entryPoint, origBytes, 2, NULL);
    FlushInstructionCache(pi.hProcess, entryPoint, 2);
    VirtualProtectEx(pi.hProcess, entryPoint, 2, oldProtect, &oldProtect);

    printf("SpideyPC.exe (PID: %lu) baslatiliyor...\n", pi.dwProcessId);
    fflush(stdout);
    //getchar();

    ResumeThread(pi.hThread);

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    printf("SpideyPC.exe kapandi. Cikis kodu: 0x%08lX (%lu)\n", exitCode, exitCode);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}