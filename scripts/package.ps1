<#
.SYNOPSIS
    Packages an already built configuration into a release zip (plus a .sha256 file).

.EXAMPLE
    .\build.ps1 -Configuration Release-GPU
    .\scripts\package.ps1 -Configuration Release-GPU -Version 1.1.0

    Produces dist\btop4winplus-gpu-1.1.0-x64.zip. The "Release" configuration (no GPU/sensor support)
    produces dist\btop4winplus-1.1.0-x64.zip.
#>
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Release-GPU')]
    [string]$Configuration = 'Release-GPU',
    [string]$Platform = 'x64',
    [string]$Version,                       # defaults to Global::Version from src\btop.cpp
    [string]$OutDir = 'dist'
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent

if (-not $Version) {
    $m = Select-String -Path (Join-Path $Root 'src\btop.cpp') -Pattern 'const string Version = "([^"]+)"' | Select-Object -First 1
    if (-not $m) { throw 'Could not read the version from src\btop.cpp, pass -Version.' }
    $Version = $m.Matches[0].Groups[1].Value
}

$bin = Join-Path $Root "$Platform\$Configuration"
if (-not (Test-Path (Join-Path $bin 'btop4win.exe'))) {
    throw "btop4win.exe not found in $bin, run build.ps1 -Configuration $Configuration first."
}

$flavor = if ($Configuration -eq 'Release-GPU') { 'btop4winplus-gpu' } else { 'btop4winplus' }
$name   = "$flavor-$Version-$Platform"
$out    = Join-Path $Root $OutDir
$stage  = Join-Path $out "stage\$name"
$folder = Join-Path $stage 'btop4winplus'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $folder | Out-Null

# The exe and its runtime DLLs (only the GPU build has any). Config and log files from test runs are left out.
Copy-Item (Join-Path $bin 'btop4win.exe') $folder
Get-ChildItem $bin -Filter *.dll | Copy-Item -Destination $folder
Copy-Item (Join-Path $Root 'themes') (Join-Path $folder 'themes') -Recurse
foreach ($f in 'LICENSE', 'README.md', 'CHANGELOG.md') { Copy-Item (Join-Path $Root $f) $folder }

$zip = Join-Path $out "$name.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
# Entries are written by hand so they always use forward slashes, whichever PowerShell/.NET runs this.
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::Open($zip, 'Create')
try {
    Get-ChildItem $stage -Recurse -File | ForEach-Object {
        $entry = $_.FullName.Substring($stage.Length).TrimStart('\', '/').Replace('\', '/')
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $_.FullName, $entry, [IO.Compression.CompressionLevel]::Optimal)
    }
}
finally { $archive.Dispose() }
Remove-Item (Join-Path $out 'stage') -Recurse -Force

$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
Set-Content -Path "$zip.sha256" -Value "$hash  $(Split-Path $zip -Leaf)" -Encoding ascii
Write-Host "Created $zip"
Write-Host "SHA256  $hash"
