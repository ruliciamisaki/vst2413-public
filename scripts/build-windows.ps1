[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [string]$SdkRoot,
    [string]$BuildDir,
    [switch]$BootstrapSdk
)

$ErrorActionPreference = 'Stop'
# Windows PowerShell 5.1 leaves $PSScriptRoot empty in param defaults when started with -File.
if (-not $SdkRoot) { $SdkRoot = Join-Path $PSScriptRoot '..\third_party\vst3sdk' }
if (-not $BuildDir) { $BuildDir = Join-Path $PSScriptRoot '..\build' }
$sdkCommit = '3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96'  # VST3 SDK 3.8.1
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$SdkRoot = [IO.Path]::GetFullPath($SdkRoot)
$BuildDir = [IO.Path]::GetFullPath($BuildDir)

# Native commands do not throw on failure, so check the exit code every time.
function Invoke-Native([string]$Command, [string[]]$Arguments) {
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit code $LASTEXITCODE" }
}

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake 3.25 or newer is required. Install it, then run this script from a Developer PowerShell for Visual Studio.'
}

if (-not (Test-Path (Join-Path $SdkRoot 'CMakeLists.txt'))) {
    if (-not $BootstrapSdk) {
        throw "VST3 SDK was not found at '$SdkRoot'. Re-run with -BootstrapSdk, or pass -SdkRoot."
    }
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        throw 'Git is required to fetch the VST3 SDK.'
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $SdkRoot -Parent) | Out-Null
    Invoke-Native git @('clone', 'https://github.com/steinbergmedia/vst3sdk.git', $SdkRoot)
    Invoke-Native git @('-C', $SdkRoot, 'checkout', $sdkCommit)
    Invoke-Native git @('-C', $SdkRoot, 'submodule', 'update', '--init', 'base', 'cmake', 'pluginterfaces', 'public.sdk')
}

# Without -G, CMake uses the newest Visual Studio it knows. VS 2026 needs CMake 4.2 or newer.
Invoke-Native cmake @('-S', $projectRoot, '-B', $BuildDir, '-A', 'x64', "-DVST3_SDK_ROOT=$SdkRoot")
Invoke-Native cmake @('--build', $BuildDir, '--config', $Configuration, '--target', 'vst2413', 'vst2413r')

Write-Host "Built bundles: $(Join-Path $BuildDir "VST3\$Configuration")"
