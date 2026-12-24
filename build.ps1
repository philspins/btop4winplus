<#
.SYNOPSIS
    Headless build of btop4win (no Visual Studio UI needed).

.DESCRIPTION
    1. (LHM configs only) Fetches the LibreHardwareMonitor C++ export DLL/.lib files
       from https://github.com/aristocratos/LHM-CppExport into .\external
       - by default the wrapper is built from source against LibreHardwareMonitorLib $LhmVersion
         (0.9.5+ uses the PawnIO driver instead of WinRing0, which Windows Defender flags),
       - with -UseReleaseBinaries the prebuilt release asset is downloaded instead (bundles the
         old 0.9.4 library, so Defender reports VulnerableDriver:WinNT/Winring0).
    2. Builds btop4win.sln with MSBuild found via vswhere.

.EXAMPLE
    .\build.ps1                                   # Release-LHM x64
    .\build.ps1 -Configuration Release            # no LHM support, no download
    .\build.ps1 -BuildLhmFromSource -Clean
#>
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'Debug-LHM', 'Release-LHM')]
    [string]$Configuration = 'Release-LHM',
    [ValidateSet('x64', 'Win32')]
    [string]$Platform = 'x64',
    [switch]$UseReleaseBinaries,   # download the prebuilt (older, 0.9.4) LHM-CppExport release instead of building it
    [switch]$BuildLhmFromSource,   # kept for compatibility, building from source is now the default
    [string]$LhmVersion = '0.9.6', # LibreHardwareMonitorLib NuGet version used for the source build
    [switch]$ForceDownload,        # re-fetch LHM files even if .\external already has them
    [switch]$Clean,                # clean before building
    [switch]$InstallMissingComponents  # auto-install the VS C++ ATL component (needs admin)
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Root     = $PSScriptRoot
$Solution = Join-Path $Root 'btop4win.sln'
$External = Join-Path $Root 'external'
$Repo     = 'aristocratos/LHM-CppExport'
$WorkDir  = Join-Path $Root '.build-cache\lhm'   # untrusted downloads live here, separate from scripts

function Find-MSBuild {
    # Prefer a VS install that has the C++ ATL component (btop_collect.cpp needs <atlstr.h>).
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) {
        throw 'vswhere.exe not found. Install Visual Studio 2022+ or the Build Tools with the "Desktop development with C++" workload.'
    }
    $atlId = 'Microsoft.VisualStudio.Component.VC.ATL'
    $inst = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild $atlId -property installationPath |
        Select-Object -First 1
    if (-not $inst) {
        $inst = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath |
            Select-Object -First 1
        if (-not $inst) { throw 'No Visual Studio install with MSBuild found.' }
        if (-not $InstallMissingComponents) {
            throw "No Visual Studio install has the C++ ATL component ($atlId, needed for atlstr.h). " +
                  "Re-run with -InstallMissingComponents from an elevated prompt, or add it in the Visual Studio Installer."
        }
        $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
                 ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
        if (-not $admin) { throw 'Installing VS components needs an elevated (Administrator) PowerShell.' }
        Write-Host "Installing $atlId into $inst ..."
        $p = Start-Process (Join-Path (Split-Path $vswhere) 'setup.exe') -Wait -PassThru -ArgumentList @(
            'modify', '--installPath', "`"$inst`"", '--add', $atlId, '--quiet', '--norestart', '--force')
        if ($p.ExitCode -notin 0, 3010) { throw "VS installer failed (exit $($p.ExitCode))." }
    }
    $msbuild = Get-ChildItem (Join-Path $inst 'MSBuild') -Recurse -Filter MSBuild.exe |
        Where-Object FullName -match '\\Bin\\(amd64\\)?MSBuild.exe$' | Sort-Object FullName | Select-Object -First 1
    if (-not $msbuild) { throw "MSBuild.exe not found under $inst" }

    # Pick the newest MSVC toolset dir that ships ATL and map it to a PlatformToolset.
    $script:Toolset = $null
    $ver = Get-ChildItem (Join-Path $inst 'VC\Tools\MSVC') -Directory -ErrorAction SilentlyContinue |
        Where-Object { Test-Path (Join-Path $_.FullName 'atlmfc\include\atlstr.h') } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
    if ($ver) {
        $minor = ([version]$ver.Name).Minor
        $script:Toolset = if ($minor -ge 50) { 'v145' } elseif ($minor -ge 40) { 'v143' } else { $null }
    }
    return $msbuild.FullName
}

function Copy-LhmArtifacts([string]$From) {
    $files = Get-ChildItem -Path $From -Recurse -Include *.dll, *.lib |
        Where-Object { $_.FullName -notmatch '\\(obj|Debug)\\' }
    if (-not $files) { return $false }
    New-Item -ItemType Directory -Force -Path $External | Out-Null
    $files | ForEach-Object { Copy-Item $_.FullName -Destination $External -Force }
    return $true
}

function Get-LhmFromRelease {
    Write-Host "Querying latest release of $Repo ..."
    $rel = Invoke-RestMethod "https://api.github.com/repos/$Repo/releases/latest" `
        -Headers @{ 'User-Agent' = 'btop4win-build-script' }
    $asset = $rel.assets | Where-Object name -like '*.zip' | Select-Object -First 1
    if (-not $asset) { Write-Warning 'Latest release has no .zip asset.'; return $false }

    $dl = Join-Path $WorkDir 'release'
    if (Test-Path $dl) { Remove-Item $dl -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $dl | Out-Null
    $zip = Join-Path $dl $asset.name
    Write-Host "Downloading $($asset.name) ($($rel.tag_name)) ..."
    Invoke-WebRequest $asset.browser_download_url -OutFile $zip
    $ex = Join-Path $dl 'extracted'
    Expand-Archive $zip -DestinationPath $ex -Force
    return (Copy-LhmArtifacts $ex)
}

function Build-LhmFromSource([string]$MSBuild) {
    $src = Join-Path $WorkDir 'src'
    if (Test-Path $src) { Remove-Item $src -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $WorkDir | Out-Null
    Write-Host "Cloning $Repo ..."
    & git clone --depth 1 "https://github.com/$Repo.git" $src
    if ($LASTEXITCODE) { throw 'git clone failed.' }

    # Retarget the wrapper to the newer LibreHardwareMonitorLib NuGet package (packages.config -> PackageReference).
    $csproj = Join-Path $src 'Exporter\Exporter.csproj'
    $x = Get-Content $csproj -Raw
    $x = [regex]::Replace($x, '(?s)\s*<Reference Include="(HidSharp|LibreHardwareMonitorLib|System\.CodeDom)[^>]*>.*?</Reference>', '')
    $x = $x.Replace('<None Include="packages.config" />', "<PackageReference Include=`"LibreHardwareMonitorLib`" Version=`"$LhmVersion`" />")
    $x = $x.Replace('<Deterministic>true</Deterministic>', '<Deterministic>true</Deterministic><CopyLocalLockFileAssemblies>true</CopyLocalLockFileAssemblies>')
    # The package keeps the runtime assembly under runtimes\win-x64, which the old style project does not copy on its own.
    $copy = '<Target Name="CopyLhmRuntime" AfterTargets="Build"><Copy SourceFiles="$(NuGetPackageRoot)librehardwaremonitorlib\' + $LhmVersion +
            '\runtimes\win-x64\lib\net472\LibreHardwareMonitorLib.dll" DestinationFolder="$(OutDir)" /></Target>'
    $x = $x.Replace('</Project>', "$copy</Project>")
    Set-Content $csproj $x -Encoding UTF8
    Remove-Item (Join-Path $src 'Exporter\packages.config') -ErrorAction SilentlyContinue
    # Wrapper outputs go to external\, remove stale files from older versions first.
    Get-ChildItem $External -Include *.dll, *.lib -Recurse -ErrorAction SilentlyContinue | Remove-Item -Force

    $sln = Get-ChildItem $src -Filter *.sln -Recurse | Select-Object -First 1
    if (-not $sln) { throw 'No .sln found in LHM-CppExport.' }
    Write-Host "Building $($sln.Name) (Release|x64) ..."
    & $MSBuild $sln.FullName /restore /m /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 @toolsetArg
    if ($LASTEXITCODE) { throw 'LHM-CppExport build failed.' }

    $out = Join-Path $sln.DirectoryName 'x64\Release'
    if (-not (Test-Path $out)) { $out = $src }
    if (-not (Copy-LhmArtifacts $out)) { throw "No .dll/.lib files found after building LHM-CppExport ($out)." }
}

$MSBuild = Find-MSBuild
$toolsetArg = @(if ($Toolset) { "/p:PlatformToolset=$Toolset" })
Write-Host "Using MSBuild: $MSBuild (PlatformToolset override: $(if ($Toolset) { $Toolset } else { 'none' }))"

if ($Configuration -like '*-LHM') {
    $have = (Test-Path $External) -and (Get-ChildItem $External -Filter *.lib -ErrorAction SilentlyContinue) `
            -and (Get-ChildItem $External -Filter *.dll -ErrorAction SilentlyContinue)
    $lib = Join-Path $External 'LibreHardwareMonitorLib.dll'
    # Files from the old prebuilt release (LHM 0.9.4, WinRing0 driver) are replaced unless that was asked for.
    if ($have -and -not $UseReleaseBinaries -and ((-not (Test-Path $lib)) -or ([version](Get-Item $lib).VersionInfo.FileVersion) -lt [version]'0.9.5')) {
        Write-Host 'Existing LHM files are older than 0.9.5, rebuilding them.'
        $have = $false
    }
    if ($have -and -not $ForceDownload -and -not $BuildLhmFromSource) {
        Write-Host "LHM files already present in $External (use -ForceDownload to refresh)."
    } else {
        $ok = $false
        if ($UseReleaseBinaries) {
            try { $ok = Get-LhmFromRelease } catch { Write-Warning "Release download failed: $_" }
        }
        if (-not $ok) { Build-LhmFromSource $MSBuild }
        Write-Host "LHM files placed in $External"
    }
}

$target = if ($Clean) { 'Rebuild' } else { 'Build' }
Write-Host "Building btop4win: $Configuration|$Platform ($target) ..."
& $MSBuild $Solution /t:$target /m /nologo /v:minimal `
    "/p:Configuration=$Configuration" "/p:Platform=$Platform" @toolsetArg
if ($LASTEXITCODE) { throw "btop4win build failed (exit $LASTEXITCODE)." }

$exe = Get-ChildItem $Root -Filter btop4win.exe -Recurse -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match [regex]::Escape("$Platform\$Configuration") -or $_.FullName -match $Configuration } |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
Write-Host "Build succeeded. $(if ($exe) { $exe.FullName })"
