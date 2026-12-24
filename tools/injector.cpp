#include <Windows.h>
#include <TlHelp32.h>

#include <cstdio>
#include <string>

namespace {

constexpr DWORD kWaitMs = 15000;
constexpr DWORD kPollMs = 250;

void print_error(const char* what) {
    std::printf("%s failed (%lu)\n", what, GetLastError());
}

bool enable_debug_privilege() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        return false;
    }

    LUID luid{};
    if (!LookupPrivilegeValueW(nullptr, L"SeDebugPrivilege", &luid)) {
        CloseHandle(token);
        return false;
    }

    TOKEN_PRIVILEGES privileges{};
    privileges.PrivilegeCount = 1;
    privileges.Privileges[0].Luid = luid;
    privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    const bool ok = AdjustTokenPrivileges(token, FALSE, &privileges, sizeof(privileges), nullptr, nullptr) &&
                    GetLastError() != ERROR_NOT_ALL_ASSIGNED;
    CloseHandle(token);
    return ok;
}

std::wstring exe_dir() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring full(path);
    const auto slash = full.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : full.substr(0, slash);
}

std::wstring full_path(const std::wstring& path) {
    wchar_t resolved[MAX_PATH]{};
    if (!GetFullPathNameW(path.c_str(), MAX_PATH, resolved, nullptr)) {
        return path;
    }
    return resolved;
}

bool file_exists(const std::wstring& path) {
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

std::wstring find_dll(const std::wstring& explicit_path) {
    if (!explicit_path.empty()) {
        return full_path(explicit_path);
    }

    const std::wstring dir = exe_dir();
    const std::wstring candidates[] = {
        dir + L"\\Il2cppBase.dll",
        dir + L"\\SeriousBignessTrainer.dll",
        full_path(dir + L"\\..\\..\\build\\bin\\Release\\Il2cppBase.dll"),
        full_path(dir + L"\\..\\build\\bin\\Release\\Il2cppBase.dll"),
        full_path(L"build\\bin\\Release\\Il2cppBase.dll"),
    };
    for (const std::wstring& candidate : candidates) {
        if (file_exists(candidate)) {
            return candidate;
        }
    }
    return {};
}

DWORD find_process(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    DWORD pid = 0;
    if (Process32FirstW(snap, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, name) == 0) {
                pid = entry.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return pid;
}

bool module_loaded(DWORD pid, const wchar_t* module_name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }

    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Module32FirstW(snap, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, module_name) == 0) {
                found = true;
                break;
            }
        } while (Module32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return found;
}

bool is_wow64(HANDLE process) {
    BOOL wow64 = FALSE;
    return IsWow64Process(process, &wow64) && wow64;
}

bool inject(DWORD pid, const std::wstring& dll_path) {
    HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION |
                                     PROCESS_VM_WRITE | PROCESS_VM_READ,
                                 FALSE, pid);
    if (!process) {
        print_error("OpenProcess");
        return false;
    }

    if (is_wow64(process)) {
        std::printf("kaiju.exe is 32-bit; this trainer is x64 only\n");
        CloseHandle(process);
        return false;
    }

    const SIZE_T bytes = (dll_path.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        print_error("VirtualAllocEx");
        CloseHandle(process);
        return false;
    }

    if (!WriteProcessMemory(process, remote, dll_path.c_str(), bytes, nullptr)) {
        print_error("WriteProcessMemory");
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        CloseHandle(process);
        return false;
    }

    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    auto load_library = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(kernel, "LoadLibraryW"));
    if (!load_library) {
        print_error("GetProcAddress(LoadLibraryW)");
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        CloseHandle(process);
        return false;
    }

    HANDLE thread = CreateRemoteThread(process, nullptr, 0, load_library, remote, 0, nullptr);
    if (!thread) {
        print_error("CreateRemoteThread");
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        CloseHandle(process);
        return false;
    }

    const DWORD wait = WaitForSingleObject(thread, kWaitMs);
    DWORD exit_code = 0;
    GetExitCodeThread(thread, &exit_code);
    CloseHandle(thread);
    VirtualFreeEx(process, remote, 0, MEM_RELEASE);
    CloseHandle(process);

    if (wait != WAIT_OBJECT_0) {
        std::printf("LoadLibraryW timed out\n");
        return false;
    }
    if (exit_code == 0) {
        std::printf("LoadLibraryW returned null; the DLL did not load\n");
        return false;
    }
    return true;
}

void print_usage() {
    std::printf("Serious Bigness Trainer injector\n");
    std::printf("  SeriousBignessInject.exe [--wait] [--dll path] [--pid id]\n");
    std::printf("  --wait   wait until kaiju.exe is running\n");
    std::printf("  --dll    trainer DLL path (default: Il2cppBase.dll next to this exe)\n");
    std::printf("  --pid    inject into a specific process id\n");
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    bool wait = false;
    DWORD pid = 0;
    std::wstring dll_arg;

    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        if (arg == L"--help" || arg == L"-h") {
            print_usage();
            return 0;
        }
        if (arg == L"--wait") {
            wait = true;
            continue;
        }
        if (arg == L"--dll" && i + 1 < argc) {
            dll_arg = argv[++i];
            continue;
        }
        if (arg == L"--pid" && i + 1 < argc) {
            pid = static_cast<DWORD>(_wtoi(argv[++i]));
            continue;
        }
        std::printf("unknown argument\n");
        print_usage();
        return 1;
    }

    enable_debug_privilege();

    const std::wstring dll_path = find_dll(dll_arg);
    if (dll_path.empty() || !file_exists(dll_path)) {
        std::printf("trainer DLL not found\n");
        std::printf("place Il2cppBase.dll next to SeriousBignessInject.exe, or pass --dll\n");
        return 1;
    }

    const std::wstring process_name = L"kaiju.exe";
    if (pid == 0) {
        pid = find_process(process_name.c_str());
        if (pid == 0 && wait) {
            std::printf("waiting for %ls...\n", process_name.c_str());
            while (pid == 0) {
                Sleep(kPollMs);
                pid = find_process(process_name.c_str());
            }
        }
    }

    if (pid == 0) {
        std::printf("%ls is not running. Start the game, or pass --wait\n", process_name.c_str());
        return 1;
    }

    if (module_loaded(pid, L"Il2cppBase.dll") || module_loaded(pid, L"SeriousBignessTrainer.dll")) {
        std::printf("trainer is already loaded in pid %lu\n", pid);
        return 0;
    }

    std::wprintf(L"injecting %s into pid %lu\n", dll_path.c_str(), pid);
    if (!inject(pid, dll_path)) {
        return 1;
    }

    if (!module_loaded(pid, L"Il2cppBase.dll")) {
        std::printf("injection finished, but Il2cppBase.dll is not listed in the process yet\n");
    }

    std::printf("injected. press Delete in game to open the menu\n");
    std::printf("log: SeriousBignessTrainer.log next to kaiju.exe\n");
    return 0;
}
