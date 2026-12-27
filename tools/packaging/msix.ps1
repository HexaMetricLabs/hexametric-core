# Creates the unsigned MSIX package for the Microsoft Store, which signs it.
# Needs makeappx and makepri from the Windows SDK.
param(
  [Parameter(Mandatory)][string]$AppDir, # Installed "app" component, with bin and share
  [Parameter(Mandatory)][string]$OutputDir,
  [string]$SdkBin # Folder with makeappx.exe, by default the newest installed SDK
)
$ErrorActionPreference = 'Stop'

function Invoke-Tool([string]$Name) {
  $output = & (Join-Path $SdkBin $Name) @args
  if ($LASTEXITCODE -ne 0) {
    $output | Out-Host
    throw "$Name failed with exit code $LASTEXITCODE"
  }
}

if (-not $SdkBin) {
  $makeappx = Get-Item "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" -ErrorAction SilentlyContinue |
    Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
  if (-not $makeappx) { throw 'Windows SDK not found. Install it or set -SdkBin.' }
  $SdkBin = $makeappx.DirectoryName
}

$root = (Resolve-Path "$PSScriptRoot\..\..").ProviderPath
$source = Join-Path $root 'executables\hexametric-gui\windows'
$AppDir = (Resolve-Path $AppDir).ProviderPath
if (-not (Test-Path "$AppDir\bin\hexametric-gui.exe")) { throw "No bin\hexametric-gui.exe in $AppDir" }

$cmake = Get-Content "$root\CMakeLists.txt" -Raw
if ($cmake -notmatch 'project\(hexametric-core VERSION (\d+\.\d+\.\d+)') { throw 'Project version not found' }
$version = "$($Matches[1]).0" # The Store reserves the last number

$work = Join-Path ([IO.Path]::GetTempPath()) "hexametric-msix-$([guid]::NewGuid())"
$stage = Join-Path $work 'package'
try {
  New-Item -ItemType Directory $stage | Out-Null
  Copy-Item "$source\Assets" $stage -Recurse
  $manifest = [xml](Get-Content "$source\AppxManifest.xml" -Raw)
  $manifest.Package.Identity.Version = $version
  $manifest.Save("$stage\AppxManifest.xml")

  # Index the logo sizes before the application is copied, so that only the logos are in the index.
  # Without <packaging>, all sizes go into one resources.pri instead of one per resource package.
  $config = Join-Path $work 'priconfig.xml'
  Invoke-Tool makepri.exe createconfig /cf $config /dq en-US /o
  $xml = [xml](Get-Content $config -Raw)
  $packaging = $xml.SelectSingleNode('/resources/packaging')
  if ($packaging) { [void]$packaging.ParentNode.RemoveChild($packaging) }
  $xml.Save($config)
  Invoke-Tool makepri.exe new /pr $stage /cf $config /mn "$stage\AppxManifest.xml" /of "$stage\resources.pri" /o

  # The CLI stays out: a Store application isn't on the PATH
  Copy-Item "$AppDir\*" $stage -Recurse
  Remove-Item "$stage\bin\hexametric-cli.exe" -ErrorAction SilentlyContinue

  $OutputDir = (New-Item -ItemType Directory -Force $OutputDir).FullName
  $package = Join-Path $OutputDir "HexaMetric_${version}_x64.msix"
  Invoke-Tool makeappx.exe pack /d $stage /p $package /o
  Write-Output $package
} finally {
  Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
}
