[CmdletBinding()]
param(
    [string]$Version, # defaults to the project version in CMakeLists.txt
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [string]$BuildDir,
    [string]$OutputDir
)

$ErrorActionPreference = 'Stop'
# Windows PowerShell 5.1 leaves $PSScriptRoot empty in param defaults when started with -File.
if (-not $BuildDir) { $BuildDir = Join-Path $PSScriptRoot '..\build' }
if (-not $OutputDir) { $OutputDir = Join-Path $PSScriptRoot '..\dist' }
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$BuildDir = [IO.Path]::GetFullPath($BuildDir)
$OutputDir = [IO.Path]::GetFullPath($OutputDir)
if (-not $Version) {
    $cmakeLists = Get-Content -Raw (Join-Path $projectRoot 'CMakeLists.txt')
    if ($cmakeLists -notmatch 'project\(vst2413 VERSION (\S+)') { throw 'Project version not found in CMakeLists.txt' }
    $Version = $Matches[1]
}
$packageName = "VST2413-$Version-windows-x86_64"
$stage = Join-Path $OutputDir $packageName
$zip = Join-Path $OutputDir "$packageName.zip"

if (Test-Path $stage) { throw "Staging directory already exists: $stage" }
if (Test-Path $zip) { throw "Package already exists: $zip" }

$bundles = @('vst2413', 'vst2413r') | ForEach-Object {
    Join-Path $BuildDir "VST3\\$Configuration\\$_.vst3"
}
foreach ($bundle in $bundles) {
    if (-not (Test-Path $bundle -PathType Container)) { throw "Bundle not found: $bundle" }
}

New-Item -ItemType Directory -Force -Path $stage | Out-Null
foreach ($bundle in $bundles) { Copy-Item -Recurse -Path $bundle -Destination $stage }
Copy-Item -Path (Join-Path $projectRoot 'README.md'), (Join-Path $projectRoot 'LICENSE'), (Join-Path $projectRoot 'ACKNOWLEDGMENTS.md'), (Join-Path $projectRoot 'NOTICE.md'), (Join-Path $projectRoot 'THIRD_PARTY_NOTICES.md') -Destination $stage
Copy-Item -Recurse -Path (Join-Path $projectRoot 'docs') -Destination $stage
# Compress-Archive of Windows PowerShell 5.1 writes '\' into the paths, which some tools cannot extract.
& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $OutputDir $packageName
if ($LASTEXITCODE -ne 0) { throw "tar failed with exit code $LASTEXITCODE" }

Write-Host "Created: $zip"
