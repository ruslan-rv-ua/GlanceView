<#
.SYNOPSIS
Measures GlanceView startup (doc-1 section 2): launches the Release build and prints the median.
.PARAMETER Cold
One launch without a warm-up. Run it as the first launch after a reboot.
#>
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\release\GlanceView.exe'),
    [ValidateRange(1, 1000)][int]$Runs = 20,
    [switch]$Cold
)

$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path $Exe).Path
$traceFile = Join-Path ([System.IO.Path]::GetTempPath()) "glanceview-trace-$PID.txt"

function Measure-Launch {
    $process = Start-Process -FilePath $Exe -ArgumentList '--trace-startup', "`"$traceFile`"" -PassThru -Wait
    if ($process.ExitCode -ne 0) { throw "GlanceView exited with code $($process.ExitCode)" }
    $values = @{}
    foreach ($line in Get-Content -LiteralPath $traceFile) {
        $key, $value = $line -split '=', 2
        $values[$key] = $value
    }
    $values
}

try {
    if ($Cold) { $Runs = 1 } else { $null = Measure-Launch }  # the warm-up launch is not counted

    $launches = @(for ($i = 0; $i -lt $Runs; $i++) { Measure-Launch })
    $times = @($launches | ForEach-Object {
        [long]$_['T_window_us'] / 1000
    } | Sort-Object)

    $middle = [math]::Floor($times.Count / 2)
    $median = if ($times.Count % 2) { $times[$middle] } else { ($times[$middle - 1] + $times[$middle]) / 2 }

    [pscustomobject]@{
        Mode           = if ($Cold) { 'cold' } else { 'warm' }
        Runs           = $times.Count
        T_window_ms    = [math]::Round($median, 1)
        Min_ms         = [math]::Round($times[0], 1)
        Max_ms         = [math]::Round($times[-1], 1)
        DpiAwareness   = $launches[0]['dpi_awareness']
        Processor      = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name.Trim()
        Windows        = [Environment]::OSVersion.Version.ToString()
        Date           = Get-Date -Format 'yyyy-MM-dd'
    }
}
finally {
    Remove-Item -LiteralPath $traceFile -ErrorAction SilentlyContinue
}
