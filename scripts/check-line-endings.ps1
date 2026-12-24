# Lint: every tracked text file must be LF in the git index and CRLF in the working tree.
# Run from anywhere in the repo:  powershell -File scripts/check-line-endings.ps1
$ErrorActionPreference = 'Stop'
Set-Location (git rev-parse --show-toplevel)
$bad = @()
foreach ($line in (git ls-files --eol)) {
    $meta, $path = $line -split "`t", 2
    $f = $meta -split '\s+' | Where-Object { $_ }
    if ($f[0] -eq 'i/-text') { continue }   # binary
    if ($f[0] -ne 'i/lf' -and $f[0] -ne 'i/none') { $bad += "$path (index is $($f[0]), must be i/lf)" }
    if ($f[1] -ne 'w/crlf' -and $f[1] -ne 'w/none') { $bad += "$path (working tree is $($f[1]), must be w/crlf)" }
}
if ($bad.Count) {
    $bad | ForEach-Object { Write-Host "line endings: $_" }
    Write-Host "Fix: convert the files to CRLF (e.g. 'git add --renormalize .' and re-checkout) and keep .editorconfig honoured."
    exit 1
}
Write-Host 'line endings OK'
