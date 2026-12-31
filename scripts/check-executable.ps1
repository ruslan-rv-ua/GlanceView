<#
.SYNOPSIS
Checks the finished GlanceView.exe (doc-3 section 4): imported DLLs and file size.
.DESCRIPTION
CI runs the same script. It reports every problem it finds and then exits with code 1.
#>
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\release\GlanceView.exe'),
    [string]$Objdump = (Join-Path $env:GLANCEVIEW_UCRT64 'bin\objdump.exe')
)

$ErrorActionPreference = 'Stop'

# Keep both in step with doc-3 section 4. Names are compared without regard to letter case.
$allowedDlls = @(
    'kernel32.dll', 'user32.dll', 'gdi32.dll', 'ole32.dll', 'shell32.dll', 'shlwapi.dll',
    'advapi32.dll', 'd2d1.dll', 'dwrite.dll', 'windowscodecs.dll', 'api-ms-win-crt-*.dll'
)
$sizeLimit = 500KB

$Exe = (Resolve-Path -LiteralPath $Exe).Path
$problems = @()

$env:LC_ALL = 'C'  # the text of objdump must not be translated
$output = & $Objdump -p $Exe
if ($LASTEXITCODE -ne 0) { throw "objdump failed with code $LASTEXITCODE" }
$imports = @($output | Select-String '^\s*DLL Name:\s*(\S+)' |
    ForEach-Object { $_.Matches[0].Groups[1].Value } | Sort-Object -Unique)
if (-not $imports) { throw "objdump found no imports in $Exe" }

Write-Host 'Imported DLLs:'
foreach ($dll in $imports) {
    $allowed = [bool]($allowedDlls | Where-Object { $dll -like $_ })
    Write-Host "  $dll$(if (-not $allowed) { '  <- NOT ALLOWED' })"
    if (-not $allowed) { $problems += "$dll is not in the list of allowed DLLs" }
}

$size = (Get-Item -LiteralPath $Exe).Length
Write-Host "Size: $size bytes of at most $sizeLimit"
if ($size -gt $sizeLimit) { $problems += "the size of $size bytes is above the limit of $sizeLimit" }

foreach ($problem in $problems) {
    # GitHub shows lines of this form at the top of the run.
    Write-Host "$(if ($env:GITHUB_ACTIONS) { '::error::' } else { 'ERROR: ' })GlanceView.exe: $problem"
}
if ($problems) { exit 1 }
Write-Host 'All checks passed.'
exit 0
