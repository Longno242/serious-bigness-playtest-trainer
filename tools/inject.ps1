param(
    [int]$ProcessId = 0,
    [string]$DllPath = "",
    [switch]$Wait
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$injector = Join-Path $root 'build\bin\Release\SeriousBignessInject.exe'
if (-not (Test-Path $injector)) {
    $injector = Join-Path $root 'build\bin\Debug\SeriousBignessInject.exe'
}

if (Test-Path $injector) {
    $args = @()
    if ($Wait) { $args += '--wait' }
    if ($ProcessId -gt 0) { $args += @('--pid', "$ProcessId") }
    if ($DllPath) { $args += @('--dll', (Resolve-Path $DllPath).Path) }
    & $injector @args
    exit $LASTEXITCODE
}

if (-not $DllPath) {
    $DllPath = Join-Path $root 'build\bin\Release\Il2cppBase.dll'
}
$DllPath = (Resolve-Path $DllPath).Path
if (-not (Test-Path $DllPath)) { throw "DLL not found: $DllPath" }

if ($ProcessId -le 0) {
    $game = Get-Process kaiju -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $game -and $Wait) {
        Write-Host 'waiting for kaiju.exe...'
        while (-not $game) {
            Start-Sleep -Milliseconds 250
            $game = Get-Process kaiju -ErrorAction SilentlyContinue | Select-Object -First 1
        }
    }
    if (-not $game) { throw 'kaiju.exe is not running' }
    $ProcessId = $game.Id
}

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using System.Text;

public static class NativeInject {
    [DllImport("kernel32", SetLastError = true)]
    public static extern IntPtr OpenProcess(uint access, bool inherit, int pid);

    [DllImport("kernel32", SetLastError = true)]
    public static extern IntPtr VirtualAllocEx(IntPtr proc, IntPtr addr, UIntPtr size, uint type, uint protect);

    [DllImport("kernel32", SetLastError = true)]
    public static extern bool WriteProcessMemory(IntPtr proc, IntPtr addr, byte[] buffer, UIntPtr size, out UIntPtr written);

    [DllImport("kernel32", SetLastError = true)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);

    [DllImport("kernel32", SetLastError = true)]
    public static extern IntPtr GetModuleHandle(string name);

    [DllImport("kernel32", SetLastError = true)]
    public static extern IntPtr CreateRemoteThread(IntPtr proc, IntPtr attr, UIntPtr stack, IntPtr start, IntPtr param, uint flags, out uint id);

    [DllImport("kernel32", SetLastError = true)]
    public static extern uint WaitForSingleObject(IntPtr handle, uint ms);

    [DllImport("kernel32", SetLastError = true)]
    public static extern bool CloseHandle(IntPtr handle);
}
"@

$PROCESS_ALL = 0x1F0FFF
$MEM_COMMIT = 0x1000
$MEM_RESERVE = 0x2000
$PAGE_READWRITE = 0x04

$proc = [NativeInject]::OpenProcess($PROCESS_ALL, $false, $ProcessId)
if ($proc -eq [IntPtr]::Zero) { throw "OpenProcess failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())" }

$bytes = [Text.Encoding]::Unicode.GetBytes($DllPath + [char]0)
$remote = [NativeInject]::VirtualAllocEx($proc, [IntPtr]::Zero, [UIntPtr]::new([uint32]$bytes.Length), $MEM_COMMIT -bor $MEM_RESERVE, $PAGE_READWRITE)
if ($remote -eq [IntPtr]::Zero) { throw "VirtualAllocEx failed" }

$written = [UIntPtr]::Zero
if (-not [NativeInject]::WriteProcessMemory($proc, $remote, $bytes, [UIntPtr]::new([uint32]$bytes.Length), [ref]$written)) {
    throw "WriteProcessMemory failed"
}

$load = [NativeInject]::GetProcAddress([NativeInject]::GetModuleHandle("kernel32.dll"), "LoadLibraryW")
$tid = [uint32]0
$thread = [NativeInject]::CreateRemoteThread($proc, [IntPtr]::Zero, [UIntPtr]::Zero, $load, $remote, 0, [ref]$tid)
if ($thread -eq [IntPtr]::Zero) { throw "CreateRemoteThread failed: $([Runtime.InteropServices.Marshal]::GetLastWin32Error())" }

[NativeInject]::WaitForSingleObject($thread, 15000) | Out-Null
[NativeInject]::CloseHandle($thread) | Out-Null
[NativeInject]::CloseHandle($proc) | Out-Null
Write-Host "injected $DllPath into pid $ProcessId"
