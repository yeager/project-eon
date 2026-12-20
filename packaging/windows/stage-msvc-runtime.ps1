param([Parameter(Mandatory = $true)][string]$Destination)

$ErrorActionPreference = 'Stop'
# Use the release x64 redistributable supplied by the runner's Visual Studio.
# Never stage debug CRTs, import libraries, or arbitrary DLLs from PATH.
$allowed = @('msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll',
  'msvcp140_atomic_wait.dll', 'msvcp140_codecvt_ids.dll',
  'vcruntime140.dll', 'vcruntime140_1.dll', 'vcruntime140_threads.dll', 'concrt140.dll')
$required = @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) { throw 'vswhere is unavailable' }
$installation = (& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
if ($LASTEXITCODE -ne 0 -or -not $installation) { throw 'Visual Studio C++ tools are unavailable' }
$redistRoot = Join-Path $installation 'VC\Redist\MSVC'
$versions = @(Get-ChildItem -LiteralPath $redistRoot -Directory | Where-Object {
  $_.Name -match '^\d+\.\d+\.\d+(\.\d+)?$'
} | Sort-Object { [version]$_.Name } -Descending)
$crt = $null
foreach ($version in $versions) {
  $candidates = @(Get-ChildItem -LiteralPath (Join-Path $version.FullName 'x64') -Directory -Filter 'Microsoft.VC*.CRT' -ErrorAction SilentlyContinue)
  if ($candidates.Count -gt 1) { throw 'Ambiguous x64 release CRT directory' }
  if ($candidates.Count -eq 1) { $crt = $candidates[0]; break }
}
if (-not $crt) { throw 'Visual Studio x64 release redistributable not found' }
foreach ($name in $required) {
  if (-not (Test-Path -LiteralPath (Join-Path $crt.FullName $name) -PathType Leaf)) {
    throw "Visual Studio redistributable lacks $name"
  }
}
foreach ($name in $allowed) {
  $source = Join-Path $crt.FullName $name
  if (Test-Path -LiteralPath $source -PathType Leaf) { Copy-Item -LiteralPath $source -Destination $Destination }
}

# Windows-provided desktop DLLs. API-set forwarders are handled separately.
# Keep this list explicit so a runner-installed third-party DLL cannot hide a
# missing dependency in the installer.
$systemDlls = @(
  'advapi32.dll', 'avrt.dll', 'bcrypt.dll', 'cfgmgr32.dll', 'combase.dll',
  'comdlg32.dll', 'crypt32.dll', 'd3d11.dll', 'd3d12.dll', 'd3dcompiler_47.dll', 'dbghelp.dll',
  'dinput8.dll', 'dnsapi.dll', 'dsound.dll', 'dwmapi.dll', 'dxgi.dll',
  'gdi32.dll', 'hid.dll', 'imm32.dll', 'iphlpapi.dll', 'kernel32.dll',
  'kernelbase.dll', 'ksuser.dll', 'mmdevapi.dll', 'msimg32.dll', 'msvcrt.dll',
  'normaliz.dll', 'ntdll.dll', 'ole32.dll', 'oleaut32.dll', 'opengl32.dll',
  'powrprof.dll', 'propsys.dll', 'psapi.dll', 'rpcrt4.dll', 'secur32.dll',
  'setupapi.dll', 'shell32.dll', 'shlwapi.dll', 'ucrtbase.dll', 'user32.dll',
  'userenv.dll', 'usp10.dll', 'uxtheme.dll', 'version.dll', 'winhttp.dll',
  'wininet.dll', 'winmm.dll', 'winspool.drv', 'wintrust.dll', 'ws2_32.dll',
  'wtsapi32.dll', 'xinput1_4.dll'
)
# /dependents reports normal and delay-load imports. Inspect every staged PE,
# including dependencies of the CRT and of third-party libraries.
$tools = @(Get-ChildItem -LiteralPath (Join-Path $installation 'VC\Tools\MSVC') -Directory |
  Sort-Object { [version]$_.Name } -Descending)
$dumpbin = $null
foreach ($tool in $tools) {
  $candidate = Join-Path $tool.FullName 'bin\Hostx64\x64\dumpbin.exe'
  if (Test-Path -LiteralPath $candidate -PathType Leaf) { $dumpbin = $candidate; break }
}
if (-not $dumpbin) { throw 'x64 dumpbin is unavailable' }
foreach ($binary in Get-ChildItem -LiteralPath $Destination -File | Where-Object { $_.Extension -in '.dll', '.exe' }) {
  $imports = & $dumpbin /nologo /dependents $binary.FullName
  if ($LASTEXITCODE -ne 0) { throw "Unable to inspect $($binary.Name)" }
  if (-not ($imports -match 'Image has the following (?:delay load )?dependencies:')) {
    throw "Unrecognized dumpbin dependency output for $($binary.Name)"
  }
  $inDependencies = $false
  foreach ($line in $imports) {
    if ($line -match 'Image has the following (?:delay load )?dependencies:') {
      $inDependencies = $true
      continue
    }
    if ($line -match '^\s*Summary\s*$') { $inDependencies = $false; continue }
    if (-not $inDependencies -or [string]::IsNullOrWhiteSpace($line)) { continue }
    if ($line -match '^\s*([a-zA-Z0-9_.+-]+\.(?:dll|drv))\s*$') {
      $name = $Matches[1].ToLowerInvariant()
      if ($name -match '^(?:msvcp|vcruntime|concrt)\d' -and $name -notin $allowed) {
        throw "Unapproved CRT dependency $name imported by $($binary.Name)"
      }
      if ($name -in $systemDlls -or $name -match '^(?:api|ext)-ms-win-[a-z0-9-]+\.dll$') { continue }
      if (-not (Test-Path -LiteralPath (Join-Path $Destination $name) -PathType Leaf)) {
        throw "Unstaged or unapproved DLL dependency $name imported by $($binary.Name)"
      }
    } else {
      throw "Unrecognized dependency entry in $($binary.Name): $line"
    }
  }
}
Write-Output "Staged and checked x64 release CRT from $($crt.Name)"
