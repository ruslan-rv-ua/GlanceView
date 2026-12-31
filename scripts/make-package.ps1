<#
.SYNOPSIS
Packs the Release build into a portable zip with a SHA-256 file next to it.
.DESCRIPTION
Writes GlanceView-<version>-x64.zip and GlanceView-<version>-x64.zip.sha256.
CI runs it for every v* tag.
.PARAMETER Tag
The release tag: v and the version of CMakeLists.txt, optionally with a suffix (v0.1.0, v0.1.0-rc.1).
Any other tag is an error. Without a tag the version of CMakeLists.txt is used.
#>
param(
    [string]$Tag,
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\release\GlanceView.exe'),
    [string]$OutDir = (Join-Path $PSScriptRoot '..\dist')
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot

$cmakeLists = Get-Content -Raw -LiteralPath (Join-Path $root 'CMakeLists.txt')
if ($cmakeLists -notmatch 'project\(GlanceView VERSION (\d+\.\d+\.\d+)') {
    throw 'CMakeLists.txt has no version'
}
$version = $Matches[1]
if ($Tag) {
    if ($Tag -cnotmatch "^v$([regex]::Escape($version))(-[0-9A-Za-z.-]+)?$") {
        throw "The tag $Tag does not match the version $version in CMakeLists.txt"
    }
    $version = $Tag.Substring(1)
}

$null = New-Item -ItemType Directory -Force $OutDir
$zip = Join-Path (Resolve-Path -LiteralPath $OutDir).Path "GlanceView-$version-x64.zip"
Compress-Archive -Force -DestinationPath $zip -LiteralPath @(
    $Exe, (Join-Path $root 'LICENSE'), (Join-Path $root 'README.md'))

$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash.ToLowerInvariant()
# The format of sha256sum; Scoop can read it as well.
[System.IO.File]::WriteAllText("$zip.sha256", "$hash  $(Split-Path -Leaf $zip)`n")

Write-Host "$zip`nSHA-256: $hash"
