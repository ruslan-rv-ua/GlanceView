<#
.SYNOPSIS
Measures GlanceView startup (doc-1 section 2): launches the Release build and prints the median.
.PARAMETER Image
An image to open, normally a 12 MP JPEG on a local SSD. T_image is measured only with it.
.PARAMETER Cold
One launch without a warm-up. Run it as the first launch after a reboot.
#>
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\release\GlanceView.exe'),
    [string]$Image,
    [ValidateRange(1, 1000)][int]$Runs = 20,
    [switch]$Cold
)

$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path $Exe).Path
$traceFile = Join-Path ([System.IO.Path]::GetTempPath()) "glanceview-trace-$PID.txt"

$arguments = @('--trace-startup', "`"$traceFile`"")
if ($Image) { $arguments += "`"$((Resolve-Path -LiteralPath $Image).Path)`"" }

function Measure-Launch {
    $process = Start-Process -FilePath $Exe -ArgumentList $arguments -PassThru -Wait
    if ($process.ExitCode -ne 0) { throw "GlanceView exited with code $($process.ExitCode)" }
    $values = @{}
    foreach ($line in Get-Content -LiteralPath $traceFile) {
        $key, $value = $line -split '=', 2
        $values[$key] = $value
    }
    $values
}

# Median, minimum and maximum of one time mark in milliseconds.
function Get-Summary($launches, [string]$key) {
    $times = @($launches | ForEach-Object { [long]$_[$key] / 1000 } | Sort-Object)
    $middle = [math]::Floor($times.Count / 2)
    $median = if ($times.Count % 2) { $times[$middle] } else { ($times[$middle - 1] + $times[$middle]) / 2 }
    $median, $times[0], $times[-1] | ForEach-Object { [math]::Round($_, 1) }
}

try {
    if ($Cold) { $Runs = 1 } else { $null = Measure-Launch }  # the warm-up launch is not counted

    $launches = @(for ($i = 0; $i -lt $Runs; $i++) { Measure-Launch })

    $result = [ordered]@{
        Mode = if ($Cold) { 'cold' } else { 'warm' }
        Runs = $launches.Count
    }
    $result.T_window_ms, $result.T_window_min, $result.T_window_max = Get-Summary $launches 'T_window_us'
    if ($Image) {
        $result.T_image_ms, $result.T_image_min, $result.T_image_max = Get-Summary $launches 'T_image_us'
    }
    $result.DpiAwareness = $launches[0]['dpi_awareness']
    $result.Processor = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name.Trim()
    $result.Windows = [Environment]::OSVersion.Version.ToString()
    $result.Date = Get-Date -Format 'yyyy-MM-dd'
    [pscustomobject]$result
}
finally {
    Remove-Item -LiteralPath $traceFile -ErrorAction SilentlyContinue
}
