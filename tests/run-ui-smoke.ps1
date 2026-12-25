param(
    [string]$WindhawkRoot = (Join-Path $env:ProgramFiles 'Windhawk'),
    # Only the details panel with real data, for a minute. Its pictures show the
    # programs of this computer, so choose a folder outside the repository.
    [string]$LivePanel,
    # Only the README pictures of the details panel, with made-up apps.
    [string]$PanelPictures
)
$ErrorActionPreference = 'Stop'
& python -B (Join-Path $PSScriptRoot 'prepare-ui-source.py')
if ($LASTEXITCODE -ne 0) { throw 'Preparing UI fixture source failed' }
$compilerRoot = Join-Path $WindhawkRoot 'Compiler'
$compiler = Join-Path $compilerRoot 'bin\clang++.exe'
$outputDirectory = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\build-ui-smoke'))
New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null
$output = Join-Path $outputDirectory 'ui-smoke.exe'
$source = Join-Path $PSScriptRoot 'ui-smoke.cpp'
Push-Location $compilerRoot
try {
    & $compiler '-std=c++23' '-O1' '-static' '-municode' '-DUNICODE' '-D_UNICODE' `
        '-DWH_MOD' '-DWH_EDITING' '-DWIN32_LEAN_AND_MEAN' `
        '-DWINVER=0x0A00' '-D_WIN32_WINNT=0x0A00' '-D_WIN32_IE=0x0A00' `
        '-target' 'x86_64-w64-mingw32' $source '-o' $output `
        '-lole32' '-loleaut32' '-lruntimeobject' '-lpdh' '-ldxgi' '-lcomctl32' '-lgdi32' '-lgdiplus' '-liphlpapi' '-lws2_32' '-ldwmapi' '-lversion'
    if ($LASTEXITCODE -ne 0) { throw "UI smoke build failed: $LASTEXITCODE" }
} finally {
    Pop-Location
}
# Embed the Windows compatibility manifest into this freshly built test exe.
# This does not edit system settings or the Windhawk/Explorer process.
if (-not ('TaskbarUiSmokeManifest' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class TaskbarUiSmokeManifest {
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    public static extern IntPtr BeginUpdateResource(string path, bool deleteExisting);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    public static extern bool UpdateResource(IntPtr update, IntPtr type, IntPtr name,
                                             ushort language, byte[] data, uint size);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool EndUpdateResource(IntPtr update, bool discard);
}
// An opened panel activates its window. On a desktop of its own the test never
// takes the focus or the keys of the person at this computer.
public sealed class TaskbarUiSmokeProcess : IDisposable {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct Startup {
        public int size; public string reserved, desktop, title;
        public int x, y, width, height, columns, rows, fill, flags;
        public short show, extra; public IntPtr more, input, output, error;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct Info { public IntPtr process, thread; public int processId, threadId; }
    [DllImport("user32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr CreateDesktop(string name, IntPtr device, IntPtr mode,
                                       int flags, uint access, IntPtr security);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr desktop);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern bool CreateProcess(string file, System.Text.StringBuilder command,
        IntPtr process, IntPtr thread, bool inherit, uint flags, IntPtr environment,
        string directory, ref Startup startup, out Info info);
    [DllImport("kernel32.dll")] static extern uint WaitForSingleObject(IntPtr handle, uint wait);
    [DllImport("kernel32.dll")] static extern bool GetExitCodeProcess(IntPtr process, out int code);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    IntPtr desktop, process;
    public TaskbarUiSmokeProcess(string command, IntPtr output) {
        const string name = "taskbar-ui-smoke";
        desktop = CreateDesktop(name, IntPtr.Zero, IntPtr.Zero, 0, 0x10000000, IntPtr.Zero);
        if (desktop == IntPtr.Zero) throw new System.ComponentModel.Win32Exception();
        var startup = new Startup { desktop = name, flags = 0x100, output = output, error = output };
        startup.size = Marshal.SizeOf(startup);
        Info info;
        // Without a console window; the output goes to the given handle.
        if (!CreateProcess(null, new System.Text.StringBuilder(command), IntPtr.Zero, IntPtr.Zero,
                           true, 0x08000000, IntPtr.Zero, null, ref startup, out info)) {
            var error = new System.ComponentModel.Win32Exception();
            CloseDesktop(desktop);
            throw error;
        }
        CloseHandle(info.thread);
        process = info.process;
    }
    public int Wait() {
        int code;
        WaitForSingleObject(process, 0xFFFFFFFF);
        GetExitCodeProcess(process, out code);
        return code;
    }
    public void Dispose() { CloseHandle(process); CloseDesktop(desktop); }
}
'@
}
$manifestBytes = [System.IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'ui-smoke.manifest'))
$update = [TaskbarUiSmokeManifest]::BeginUpdateResource($output, $false)
if ($update -eq [IntPtr]::Zero) { throw 'Opening manifest resource failed' }
$success = [TaskbarUiSmokeManifest]::UpdateResource(
    $update, [IntPtr]24, [IntPtr]1, 0, $manifestBytes, [uint32]$manifestBytes.Length)
$ended = [TaskbarUiSmokeManifest]::EndUpdateResource($update, -not $success)
if (-not $success -or -not $ended) { throw 'Embedding manifest failed' }
$command = "`"$output`" `"$outputDirectory`""
if ($LivePanel) {
    New-Item -ItemType Directory -Force -Path $LivePanel | Out-Null
    $command = "`"$output`" `"$((Resolve-Path $LivePanel).Path.TrimEnd('\'))`" --live-panel"
} elseif ($PanelPictures) {
    New-Item -ItemType Directory -Force -Path $PanelPictures | Out-Null
    $command = "`"$output`" `"$((Resolve-Path $PanelPictures).Path.TrimEnd('\'))`" --panel-pictures"
}
$pipe = New-Object System.IO.Pipes.AnonymousPipeServerStream ('In', 'Inheritable')
$test = New-Object TaskbarUiSmokeProcess ($command, $pipe.ClientSafePipeHandle.DangerousGetHandle())
$pipe.DisposeLocalCopyOfClientHandle()
$reader = New-Object System.IO.StreamReader ($pipe)
while ($null -ne ($line = $reader.ReadLine())) { $line }
$exitCode = $test.Wait()
$test.Dispose()
$reader.Dispose()
if ($exitCode -ne 0) { throw "UI smoke failed: $exitCode" }
