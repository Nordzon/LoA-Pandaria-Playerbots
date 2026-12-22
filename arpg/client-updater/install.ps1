<#
  Installs the Pandaria ARPG updater into a MoP 5.4.8 client, sets the realm, makes a desktop shortcut and fetches the files.
  Started by Install.cmd. Windows PowerShell 5.1. Safe to run again.
#>
param([string]$Client = '', [string]$Pick = '', [switch]$NoShortcut, [switch]$Unattended)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
try {
  if (-not $Client) { $Client = Read-Host 'Folder of your MoP 5.4.8 client (the one with the Data folder)' }
  $Client = $Client.Trim().Trim('"').TrimEnd('\')
  if (-not $Client -or -not (Test-Path -LiteralPath (Join-Path $Client 'Data\enUS'))) { throw "Not an English (enUS) WoW client folder: '$Client' has no Data\enUS." }
  $Client = (Get-Item -LiteralPath $Client).FullName
  $wow = Join-Path $Client 'Wow-64.exe'
  if ((Test-Path -LiteralPath $wow) -and (Get-Item -LiteralPath $wow).VersionInfo.FilePrivatePart -notin 0, 18414) {
    throw "This client is version $((Get-Item -LiteralPath $wow).VersionInfo.FileVersion); the server needs 5.4.8 (18414)."
  }
  $dir = Join-Path $Client 'ArpgUpdater'
  try {
    New-Item -ItemType Directory -Force $dir | Out-Null
    foreach ($f in 'play.ps1', 'config.json') { Copy-Item -LiteralPath (Join-Path $here $f) -Destination $dir -Force; Unblock-File -LiteralPath (Join-Path $dir $f) }
  } catch { throw "Can't write to $Client. Move the client out of Program Files (for example to C:\Games) and try again.`n($($_.Exception.Message))" }

  # Realm: our address, and no portal line (it makes the client try a Battle.net login).
  $realm = ([IO.File]::ReadAllText((Join-Path $here 'config.json')) | ConvertFrom-Json).realm
  $wtf = Join-Path $Client 'WTF\Config.wtf'
  New-Item -ItemType Directory -Force (Split-Path -Parent $wtf) | Out-Null
  $rest = @(); if (Test-Path -LiteralPath $wtf) { $rest = @([IO.File]::ReadAllLines($wtf) | Where-Object { $_ -notmatch '^\s*SET (realmlist|portal) ' }) }
  [IO.File]::WriteAllLines($wtf, [string[]](@("SET realmlist `"$realm`"") + $rest), (New-Object Text.UTF8Encoding($false)))

  if (-not $NoShortcut) {
    foreach ($s in @('Play Pandaria ARPG', ''), @('Pandaria ARPG Addons', ' -PickAddons -NoStart')) {
      $lnk = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path ([Environment]::GetFolderPath('Desktop')) "$($s[0]).lnk"))
      $lnk.TargetPath = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
      $lnk.Arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$dir\play.ps1`"$($s[1])"
      $lnk.WorkingDirectory = $Client
      $lnk.IconLocation = "$Client\Wow-64-all.exe,0"
      $lnk.Save()
    }
  }
  $argv = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$dir\play.ps1", '-NoStart', '-PickAddons'); if ($Pick) { $argv += '-Pick', $Pick }; if ($Unattended) { $argv += '-Unattended' }
  & (Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe') @argv
  if ($LASTEXITCODE -ne 0) { throw "The files could not be fetched yet (code $LASTEXITCODE). Fix the problem above, then run Install.cmd again." }
  Write-Host 'Installed. Start the game with "Play Pandaria ARPG" on your desktop.' -ForegroundColor Green
  $code = 0
} catch { Write-Host $_.Exception.Message -ForegroundColor Red; $code = 1 }
if (-not $Unattended) { Read-Host 'Press Enter to close' | Out-Null }
exit $code
