param(
  [ValidateSet('all','static','firmware')][string]$Mode='all',
  [string]$IdfRoot='D:\esp\ap553'
)
$ErrorActionPreference='Stop'
$project=Split-Path $PSScriptRoot
$bash=Join-Path (Split-Path (Split-Path (Get-Command git.exe).Source)) 'bin\bash.exe'
if (!(Test-Path $bash)) { throw "Git Bash is missing at $bash" }
Push-Location $project
$lock=$null
try {
  $lock=[IO.FileStream]::new((Join-Path $project 'firmware-validation.lock'),
    [IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None,
    4096,[IO.FileOptions]::DeleteOnClose)
  . "$PSScriptRoot\enter-idf.ps1" -Root $IdfRoot
  python tools/sync-firmware.py
  if ($LASTEXITCODE) { throw 'Shared sources differ' }
  Set-Location firmware
  & $bash ./tools/validate.sh "--$Mode"
  if ($LASTEXITCODE) { throw "Official validation failed ($Mode)" }
  if ($Mode -ne 'static') {
    $image=Get-Item build/FoloToy-AI-Passport-full.bin
    $hash=(Get-FileHash $image.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    python tools/archive_firmware.py verify "build/firmware/$hash"
    if ($LASTEXITCODE) { throw 'Archive verification failed' }
    "$hash  $($image.FullName)"
  }
} finally {
  if ($lock) { $lock.Dispose() }
  Pop-Location
}
