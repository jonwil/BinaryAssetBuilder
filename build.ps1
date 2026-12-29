<#
.SYNOPSIS
    Sets up the compilers and builds BinaryAssetBuilder for the selected SAGE SDKs.

.DESCRIPTION
    1. Installs what Windows lacks: .NET Framework 3.5 (which includes 2.0), the Visual C++ 2005
       runtime and Python 3.
    2. Downloads and unpacks the compilers and libraries into toolchain\ (scripts\setup-deps.py).
    3. Builds the tools into out\<SDK> (scripts\build.py).
    4. With -PackageRelease, packs each of them into a zip file in release\.

.PARAMETER Sdk
    The tools to build: TW, KW, RA3, RA3EP1, TT or all (the default).

.PARAMETER Assembly
    Build only these assemblies (for example BinaryAssetBuilder.AudioCompiler) and what they need.

.PARAMETER Out
    The folder for the built tools (default: out).

.PARAMETER Cache
    The folder for the downloaded archives (default: toolchain\.downloads).

.PARAMETER NoRtm
    Do not keep the first release of Visual C++ 2005. The native libraries for TW and KW are then compiled with
    Service Pack 1.

.PARAMETER Sp1Only
    Compile the native libraries for TW and KW with Service Pack 1 even if the first release is there.

.PARAMETER DebugBuild
    Compile without optimisation and keep the debug information.

.PARAMETER Clean
    Remove the previous build first.

.PARAMETER SkipPrerequisites
    Do not check or install the programs of step 1.

.PARAMETER SkipSetup
    Do not check or download the compilers and libraries of step 2.

.PARAMETER DeleteDownloads
    Delete the downloaded archives after unpacking them.

.PARAMETER Insecure
    Skip TLS certificate verification when downloading (archives are still checked by SHA-256).

.PARAMETER PackageRelease
    Pack each selected SDK into release\BinaryAssetBuilder-<SDK>.zip.
#>
param(
    [ValidateSet('TW', 'KW', 'RA3', 'RA3EP1', 'TT', 'all')]
    [string]$Sdk = 'all',
    [string[]]$Assembly = @(),
    [string]$Out,
    [string]$Cache,
    [switch]$NoRtm,
    [switch]$Sp1Only,
    [switch]$DebugBuild,
    [switch]$Clean,
    [switch]$SkipPrerequisites,
    [switch]$SkipSetup,
    [switch]$DeleteDownloads,
    [switch]$Insecure,
    [switch]$PackageRelease
)

$ErrorActionPreference = 'Stop'
$Sdk = switch ($Sdk.ToLowerInvariant()) {
    'tw'     { 'TW' }
    'kw'     { 'KW' }
    'ra3'    { 'RA3' }
    'ra3ep1' { 'RA3EP1' }
    'tt'     { 'TT' }
    default  { 'all' }
}
# powershell -File passes "A,B" as one string.
$Assembly = @($Assembly | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
if ($PackageRelease -and $Assembly.Count -gt 0) {
    throw '-PackageRelease cannot be combined with -Assembly (a release zip must contain the full toolset).'
}
$Release = Join-Path $PSScriptRoot 'release'

function Write-Step([string]$text) { Write-Host "== $text" -ForegroundColor Cyan }

function Resolve-Folder([string]$path) {
    $resolved = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path)
    if ($resolved.Length -gt 3) { $resolved = $resolved.TrimEnd('\', '/') }
    return $resolved
}

function Enable-DotNet35 {
    $command = 'Enable-WindowsOptionalFeature -Online -FeatureName NetFx3 -All -NoRestart -ErrorAction Stop | Out-Null'
    $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command', $command)
    $identity = New-Object Security.Principal.WindowsPrincipal ([Security.Principal.WindowsIdentity]::GetCurrent())
    if ($identity.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        & powershell @arguments
        $code = $LASTEXITCODE
    } else {
        $code = (Start-Process powershell -Verb RunAs -Wait -PassThru -ArgumentList $arguments).ExitCode
    }
    if ($code -ne 0) { throw 'Windows could not enable .NET Framework 3.5. Turn it on in Windows Features, or use the standalone installer: https://learn.microsoft.com/dotnet/framework/install/dotnet-35-windows-11' }
}

function Install-Package([string]$id) {
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw "winget is missing. Install $id by hand, or App Installer from the Microsoft Store."
    }
    & winget install --id $id --exact --silent --accept-package-agreements --accept-source-agreements
    $alreadyInstalled = -1978335189
    if ($LASTEXITCODE -ne 0 -and $LASTEXITCODE -ne $alreadyInstalled) { throw "winget could not install $id ($LASTEXITCODE)." }
}

function Find-Python {
    $candidates = New-Object System.Collections.Generic.List[string]
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $add = {
        param([string]$path)
        if ($path -and $path -like '*.exe' -and $path -notlike '*\WindowsApps\*' -and (Test-Path -LiteralPath $path -PathType Leaf)) {
            if ($seen.Add($path)) { [void]$candidates.Add($path) }
        }
    }

    # The python.exe in WindowsApps only opens the Microsoft Store; require .exe so extensionless shims
    # (for example from Git Bash or MSYS2) are never invoked via ShellExecute.
    foreach ($cmd in (Get-Command python.exe -All -ErrorAction SilentlyContinue)) {
        & $add $cmd.Source
    }
    foreach ($py in (Get-Command py.exe -All -ErrorAction SilentlyContinue)) {
        if ($py.Source -like '*.exe' -and $py.Source -notlike '*\WindowsApps\*') {
            try {
                $global:LASTEXITCODE = 1
                $exe = (& $py.Source -3 -c 'import os, sys; sys.exit(1) if ord(os.sep) != 92 or sys.version_info < (3, 8) else print(sys.executable)' 2>$null | Select-Object -First 1)
                if ($LASTEXITCODE -eq 0 -and $exe) { & $add $exe.Trim() }
            } catch {}
        }
    }
    $globs = @(
        "$env:LOCALAPPDATA\Programs\Python\Python3*\python.exe",
        "$env:ProgramFiles\Python3*\python.exe",
        "${env:ProgramFiles(x86)}\Python3*\python.exe",
        "$env:SystemDrive\Python3*\python.exe"
    )
    foreach ($item in (Get-ChildItem -Path $globs -ErrorAction SilentlyContinue | Sort-Object FullName -Descending)) {
        & $add $item.FullName
    }
    foreach ($python in $candidates) {
        try {
            $global:LASTEXITCODE = 1
            & $python -c 'import os, sys; sys.exit(ord(os.sep) != 92 or sys.version_info < (3, 8))' 2>$null
            if ($LASTEXITCODE -eq 0) { return $python }
        } catch {}
    }
}

function Invoke-Script([string]$name, [string[]]$arguments) {
    & $Python (Join-Path $PSScriptRoot "scripts\$name") @arguments
    if ($LASTEXITCODE -ne 0) {
        Write-Host "scripts\$name failed." -ForegroundColor Red
        exit 1
    }
}

if (-not $SkipPrerequisites) {
    Write-Step 'Prerequisites'
    if (-not (Test-Path "$env:WINDIR\Microsoft.NET\Framework\v2.0.50727\csc.exe")) {
        Write-Host 'Turning on .NET Framework 3.5 (includes 2.0). Windows asks for administrator rights.'
        Enable-DotNet35
    }
    if (-not (Test-Path "$env:WINDIR\WinSxS\x86_microsoft.vc80.crt_*")) {
        Write-Host 'Installing the Visual C++ 2005 runtime'
        Install-Package 'Microsoft.VCRedist.2005.x86'
    }
    if (-not (Find-Python)) {
        Write-Host 'Installing Python 3'
        Install-Package 'Python.Python.3.12'
    }
}
$Python = Find-Python
if (-not $Python) { throw 'Python 3.8 or later was not found. Install it, or run this script without -SkipPrerequisites.' }

if (-not $SkipSetup) {
    Write-Step 'Compilers and libraries'
    $arguments = @('--sdk', $Sdk)
    if ($NoRtm) { $arguments += '--no-rtm' }
    if ($DeleteDownloads) { $arguments += '--delete-downloads' }
    if ($Insecure) { $arguments += '--insecure' }
    if ($Cache) { $arguments += '--cache', (Resolve-Folder $Cache) }
    Invoke-Script 'setup-deps.py' $arguments
}

Write-Step 'Build'
$Target = if ($Out) { Resolve-Folder $Out } else { Join-Path $PSScriptRoot 'out' }
$arguments = @('--sdk', $Sdk, '--out', $Target)
if ($Assembly) { $arguments += @('--assembly') + $Assembly }
if ($Sp1Only -or $NoRtm) { $arguments += '--sp1-only' }
if ($DebugBuild) { $arguments += '--debug' }
if ($Clean) { $arguments += '--clean' }
Invoke-Script 'build.py' $arguments

if ($PackageRelease) {
    Write-Step 'Release'
    New-Item -ItemType Directory -Force -Path $Release | Out-Null
    foreach ($name in @('TW', 'KW', 'RA3', 'RA3EP1', 'TT') | Where-Object { $Sdk -in 'all', $_ }) {
        $zip = Join-Path $Release "BinaryAssetBuilder-$name.zip"
        # Only what the build makes or supplies: the folder can hold logs and other files as well.
        $products = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'third_party\managed') -File | ForEach-Object { $_.Name })
        foreach ($folder in Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot "source\$name") -Directory) {
            $products += "$($folder.Name).dll", "$($folder.Name).exe", "$($folder.Name).exe.config"
        }
        $files = @(Get-ChildItem -LiteralPath (Join-Path $Target $name) -File | Where-Object { $_.Name -in $products })
        Compress-Archive -LiteralPath $files.FullName -DestinationPath $zip -CompressionLevel Optimal -Force
        Write-Host "$zip"
        Write-Host "  $($files.Count) files, SHA-256 $((Get-FileHash -LiteralPath $zip).Hash.ToLower())"
    }
}
