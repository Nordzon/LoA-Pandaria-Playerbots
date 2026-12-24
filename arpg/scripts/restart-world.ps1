<#
.SYNOPSIS
  Stops and (re)starts authserver + worldserver, then waits until SOAP answers ".server info".

.DESCRIPTION
  - Checks that the OpenSSL 3.0 / libmysql DLLs sit next to the exes (System32 holds OpenSSL 3.5.2 from
    another app, and Windows loads System32 before PATH) and copies them if missing.
  - Stops a running worldserver cleanly over SOAP (".server shutdown 1"), force-stops it after -StopTimeout.
  - Starts worldserver, waits up to -StartTimeout seconds for SOAP, lets it settle -SettleSeconds, and only THEN starts
    authserver (owner 2026-12-02: a client that logs in while the world is still loading loses item data; with the login
    server down it cannot connect early). Each in its own minimized console. Exit code 0 = both up and SOAP OK.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File arpg\scripts\restart-world.ps1
  powershell -ExecutionPolicy Bypass -File arpg\scripts\restart-world.ps1 -Stop        # stop both servers
  powershell -ExecutionPolicy Bypass -File arpg\scripts\restart-world.ps1 -AuthOnly    # start only a missing authserver
#>
[CmdletBinding()]
param(
  [string]$BinDir,
  [switch]$Stop,
  [switch]$AuthOnly,
  [int]$StartTimeout = 900,
  [int]$StopTimeout = 90,
  [int]$SettleSeconds = 60
)
$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $BinDir) { $BinDir = Join-Path $RepoRoot 'build\bin\RelWithDebInfo' }
$gm = Join-Path $PSScriptRoot 'gm.ps1'

function Write-Step($m) { Write-Host "[$(Get-Date -Format HH:mm:ss)] $m" }

function Test-Soap {
  try { $r = (& $gm '.server info' 2>&1 | Out-String); return ($r -match '(?i)uptime') } catch { return $false }
}

function Stop-World {
  $ws = Get-Process worldserver -ErrorAction SilentlyContinue
  if ($ws) {
    Write-Step 'Stopping worldserver (SOAP .server shutdown 1)'
    try { & $gm '.server shutdown 1' | Out-Null } catch { }
    $deadline = (Get-Date).AddSeconds($StopTimeout)
    while ((Get-Process worldserver -ErrorAction SilentlyContinue) -and (Get-Date) -lt $deadline) { Start-Sleep 2 }
    if (Get-Process worldserver -ErrorAction SilentlyContinue) {
      Write-Step 'worldserver still running: force-stopping'
      Get-Process worldserver -ErrorAction SilentlyContinue | Stop-Process -Force -Confirm:$false
    }
  }
}

if ($Stop) {
  Stop-World
  Get-Process authserver -ErrorAction SilentlyContinue | Stop-Process -Force -Confirm:$false
  Write-Step 'Servers stopped.'; exit 0
}

# --- runtime DLLs next to the exes ---
$dlls = @{
  'libcrypto-3-x64.dll' = 'C:\Program Files\OpenSSL-Win64-3.0\bin\libcrypto-3-x64.dll'
  'libssl-3-x64.dll'    = 'C:\Program Files\OpenSSL-Win64-3.0\bin\libssl-3-x64.dll'
  'legacy.dll'          = 'C:\Program Files\OpenSSL-Win64-3.0\bin\legacy.dll'
  'libmysql.dll'        = 'C:\Program Files\MySQL\MySQL Server 8.0\lib\libmysql.dll'
}
foreach ($name in $dlls.Keys) {
  $dst = Join-Path $BinDir $name
  if (-not (Test-Path $dst) -or (Get-Item $dst).VersionInfo.ProductVersion -ne (Get-Item $dlls[$name]).VersionInfo.ProductVersion) {
    Copy-Item $dlls[$name] $dst -Force; Write-Step "Copied $name"
  }
}
foreach ($f in 'authserver.exe', 'worldserver.exe', 'authserver.conf', 'worldserver.conf') {
  if (-not (Test-Path (Join-Path $BinDir $f))) { throw "Missing $f in $BinDir (build, then write-confs.ps1)" }
}

# A click into a server console would pause the server (QuickEdit selection): switch it off for these two windows only.
function Disable-QuickEdit([int]$ProcessId) {
  Start-Sleep -Milliseconds 800   # let the console window exist
  Start-Process powershell -WindowStyle Hidden -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File',
    (Join-Path $PSScriptRoot 'no-quickedit.ps1'), '-ProcessId', $ProcessId | Out-Null
}

function Start-Auth {
  if (Get-Process authserver -ErrorAction SilentlyContinue) { Write-Step 'authserver already running'; return }
  Write-Step 'Starting authserver: logins open'
  $auth = Start-Process -FilePath (Join-Path $BinDir 'authserver.exe') -WorkingDirectory $BinDir -WindowStyle Minimized -PassThru
  Disable-QuickEdit $auth.Id
  Start-Sleep 3
  if ($auth.HasExited) { Write-Step "authserver exited during startup (code $($auth.ExitCode)); see Auth.log in LogsDir"; exit 4 }
}

if ($AuthOnly) { Start-Auth; exit 0 }   # the running world is left alone

Stop-World
# Login server down while the world loads: nobody can connect before it is ready (started again at the end).
if (Get-Process authserver -ErrorAction SilentlyContinue) {
  Write-Step 'Stopping authserver until the world is ready'
  Get-Process authserver -ErrorAction SilentlyContinue | Stop-Process -Force -Confirm:$false
}
Write-Step 'Starting worldserver'
$proc = Start-Process -FilePath (Join-Path $BinDir 'worldserver.exe') -WorkingDirectory $BinDir -WindowStyle Minimized -PassThru
Disable-QuickEdit $proc.Id

$deadline = (Get-Date).AddSeconds($StartTimeout)
while ((Get-Date) -lt $deadline) {
  if ($proc.HasExited) { Write-Step "worldserver exited during startup (code $($proc.ExitCode)); see Server.log in LogsDir"; exit 2 }
  if (Test-Soap) {
    Write-Step "worldserver up, SOAP OK (pid $($proc.Id)); settling $SettleSeconds s before the login server starts"
    Start-Sleep $SettleSeconds
    Start-Auth
    exit 0
  }
  Start-Sleep 5
}
Write-Step "SOAP did not answer within $StartTimeout s"; exit 3
