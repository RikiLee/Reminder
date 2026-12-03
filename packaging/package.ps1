#Requires -Version 5.1
<#
.SYNOPSIS
    Builds a self-contained Windows x64 release package for Reminder.

.DESCRIPTION
    Configures a Ninja Release build with the configured Qt 6 installation,
    installs the executable, runs windeployqt to collect the Qt runtime and
    plugins, adds the Chinese Qt translation, and creates a ZIP archive under
    dist\.

.PARAMETER QtRoot
    Root of the Qt 6 MSVC x64 installation, for example E:\Qt\6.8.2\msvc2022_64.
    Can also be supplied through the QT_ROOT environment variable.

.PARAMETER BuildDir
    CMake build directory. Defaults to <repo>\build-release.

.PARAMETER DistDir
    Output directory. Defaults to <repo>\dist.

.PARAMETER Configuration
    Release (default) or Debug. The package name always contains "win64".

.PARAMETER Clean
    Remove the build and staging directories before starting.

.PARAMETER SkipBuild
    Reuse an existing build directory (only install/deploy/zip).
#>
[CmdletBinding()]
param(
    [string]$QtRoot = $env:QT_ROOT,
    [string]$BuildDir,
    [string]$DistDir,
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [switch]$Clean,
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $PSScriptRoot

if (-not $QtRoot)
{
    throw 'QtRoot is required. Pass -QtRoot <path> or set the QT_ROOT environment variable.'
}
if (-not (Test-Path $QtRoot))
{
    throw "QtRoot does not exist: $QtRoot"
}
$QtRoot = (Resolve-Path $QtRoot).Path

$windeployqt = Join-Path $QtRoot 'bin\windeployqt.exe'
if (-not (Test-Path $windeployqt))
{
    throw "windeployqt was not found under $QtRoot."
}

$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake)
{
    throw 'cmake was not found in PATH.'
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere))
{
    throw 'vswhere.exe was not found. Install Visual Studio with the C++ workload.'
}
$vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsInstall)
{
    throw 'No Visual Studio installation with the MSVC x64 toolchain was found.'
}
$vcvars = Join-Path $vsInstall 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars))
{
    throw "vcvars64.bat was not found: $vcvars"
}

if (-not $BuildDir)
{
    $BuildDir = Join-Path $projectDir 'build-release'
}
if (-not $DistDir)
{
    $DistDir = Join-Path $projectDir 'dist'
}
$BuildDir = [System.IO.Path]::GetFullPath($BuildDir)
$DistDir = [System.IO.Path]::GetFullPath($DistDir)

$cmakeText = Get-Content (Join-Path $projectDir 'CMakeLists.txt') -Raw
$version = '1.0.0'
if ($cmakeText -match 'project\s*\(\s*Reminder\s+VERSION\s+([0-9.]+)')
{
    $version = $Matches[1]
}
$versionParts = $version.Split('.')
while ($versionParts.Count -lt 3)
{
    $versionParts += '0'
}
$version = ($versionParts[0..2] -join '.')

$packageName = "Reminder-$version-win64"
$stage = Join-Path $DistDir $packageName
$zipPath = Join-Path $DistDir "$packageName.zip"

Write-Host "Project : $projectDir"
Write-Host "Qt      : $QtRoot"
Write-Host "Build   : $BuildDir ($Configuration)"
Write-Host "Package : $stage"

if ($Clean)
{
    foreach ($path in @($BuildDir, $stage))
    {
        if (Test-Path $path)
        {
            Remove-Item -Recurse -Force $path
        }
    }
}

function Invoke-VsCommand
{
    param([Parameter(Mandatory)][string]$Command)

    $line = "call `"$vcvars`" >nul && $Command"
    & cmd.exe /c $line
    if ($LASTEXITCODE -ne 0)
    {
        throw "Command failed with exit code ${LASTEXITCODE}: $Command"
    }
}

if (-not $SkipBuild)
{
    Write-Host '==> Configuring CMake'
    Invoke-VsCommand "`"$cmake`" -S `"$projectDir`" -B `"$BuildDir`" -G Ninja -DCMAKE_BUILD_TYPE=$Configuration -DCMAKE_PREFIX_PATH=`"$QtRoot`""

    Write-Host '==> Building'
    Invoke-VsCommand "`"$cmake`" --build `"$BuildDir`" --parallel"
}

Write-Host '==> Installing application files'
if (Test-Path $stage)
{
    Remove-Item -Recurse -Force $stage
}
& $cmake --install $BuildDir --prefix $stage
if ($LASTEXITCODE -ne 0)
{
    throw "cmake --install failed with exit code $LASTEXITCODE."
}

Write-Host '==> Deploying Qt runtime'
$deployMode = if ($Configuration -eq 'Debug') { '--debug' } else { '--release' }
Invoke-VsCommand "`"$windeployqt`" $deployMode --no-translations --no-compiler-runtime --dir `"$stage`" `"$stage\Reminder.exe`""

$qtChinese = Join-Path $QtRoot 'translations\qtbase_zh_CN.qm'
if (Test-Path $qtChinese)
{
    $translationDir = Join-Path $stage 'translations'
    New-Item -ItemType Directory -Force -Path $translationDir | Out-Null
    Copy-Item -Force $qtChinese $translationDir
}
else
{
    Write-Warning "qtbase_zh_CN.qm was not found under $QtRoot\translations; Chinese Qt dialogs will use English."
}

# windeployqt's --compiler-runtime only copies vc_redist.x64.exe. Copy the CRT
# DLLs next to the executable so the portable package needs no redistribution install.
$redistRoot = Join-Path $vsInstall 'VC\Redist\MSVC'
$crtSource = $null
if (Test-Path $redistRoot)
{
    $redistVersion = Get-ChildItem $redistRoot -Directory |
        Where-Object { $_.Name -match '^\d+(\.\d+)+$' } |
        Sort-Object { [version]$_.Name } -Descending |
        Select-Object -First 1
    if ($redistVersion)
    {
        $crtDir = Get-ChildItem (Join-Path $redistVersion.FullName 'x64') -Directory -Filter 'Microsoft.VC*.CRT' -ErrorAction SilentlyContinue |
            Select-Object -First 1
        if ($crtDir)
        {
            $crtSource = $crtDir.FullName
        }
    }
}
if (-not $crtSource)
{
    throw "MSVC redistributable DLLs were not found under $redistRoot."
}
Write-Host "==> Copying MSVC runtime from $crtSource"
Get-ChildItem $crtSource -Filter '*.dll' | ForEach-Object {
    Copy-Item -Force $_.FullName $stage
}
$vcRedist = Join-Path $stage 'vc_redist.x64.exe'
if (Test-Path $vcRedist)
{
    Remove-Item -Force $vcRedist
}

$requiredFiles = @(
    'Reminder.exe',
    'Qt6Core.dll',
    'Qt6Gui.dll',
    'Qt6Widgets.dll',
    'Qt6Multimedia.dll',
    'platforms\qwindows.dll',
    'qt.conf',
    'vcruntime140.dll',
    'msvcp140.dll'
)
foreach ($relativePath in $requiredFiles)
{
    if (-not (Test-Path (Join-Path $stage $relativePath)))
    {
        throw "The package is incomplete; missing: $relativePath"
    }
}

$mediaPlugin = Get-ChildItem (Join-Path $stage 'multimedia') -Filter '*mediaplugin.dll' -ErrorAction SilentlyContinue
if (-not $mediaPlugin)
{
    Write-Warning 'No Qt Multimedia plugin was deployed; audio/video playback may not work.'
}

Write-Host '==> Creating archive'
if (Test-Path $zipPath)
{
    Remove-Item -Force $zipPath
}
$sevenZip = 'C:\Program Files\7-Zip\7z.exe'
if (Test-Path $sevenZip)
{
    Push-Location $DistDir
    try
    {
        & $sevenZip a -tzip $zipPath $packageName -mx=9 | Out-Null
        if ($LASTEXITCODE -ne 0)
        {
            throw "7-Zip failed with exit code $LASTEXITCODE."
        }
    }
    finally
    {
        Pop-Location
    }
}
else
{
    Compress-Archive -Path $stage -DestinationPath $zipPath -Force
}

$hash = (Get-FileHash $zipPath -Algorithm SHA256).Hash
$hashFile = "$zipPath.sha256"
Set-Content -Path $hashFile -Value "$hash  $packageName.zip" -Encoding ASCII

Write-Host ''
Write-Host 'Package created:'
Write-Host "  Folder : $stage"
Write-Host "  Archive: $zipPath"
Write-Host "  SHA256 : $hashFile"
