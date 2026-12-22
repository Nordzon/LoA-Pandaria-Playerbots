<#
.SYNOPSIS
  Tests publishing, the /client/ routes, the installer and the updater end to end (m8-friends 4b). Safe while someone plays.

.DESCRIPTION
  Everything runs in a temp folder on a test port, with a made-up client: the real client, the published files, the desktop and the
  database are not touched. Installer and updater run in Windows PowerShell 5.1, as on a mate's PC. Exit 0 = all OK.
#>
[CmdletBinding()]
param([int]$Port = 8098)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$t = Join-Path $env:TEMP ('arpg updater [test] ' + [guid]::NewGuid().ToString('N').Substring(0, 8))   # space + brackets on purpose
$mate = Join-Path $t 'mate'; $kit = Join-Path $t 'kit'
$fails = 0
function Check($what, $ok) { if ($ok) { Write-Host "PASS  $what" } else { Write-Host "FAIL  $what" -ForegroundColor Red; $script:fails++ } }
function Put($path, $text) { [void][IO.Directory]::CreateDirectory((Split-Path -Parent $path)); [IO.File]::WriteAllText($path, $text) }
function Txt($rel) { $p = Join-Path $mate $rel; if ([IO.File]::Exists($p)) { [IO.File]::ReadAllText($p) } else { '<missing>' } }
function PS51($file, [string[]]$argv) {
  $out = & "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $file @argv 2>&1 | Out-String
  @{ Code = $LASTEXITCODE; Out = $out }
}
function Publish { & (Join-Path $PSScriptRoot 'publish-client.ps1') -Client $src2 -Addons $addons2 -Out $pub2 -NoKit | Out-Null; if ($LASTEXITCODE) { throw 'publish failed' } }
function Update { PS51 (Join-Path $mate 'ArpgUpdater\play.ps1') @('-NoStart', '-Unattended') }
# Raw request: web clients resolve "../" before they send it.
function Get-Status($path) {
  $c = New-Object Net.Sockets.TcpClient '127.0.0.1', $Port
  try {
    $s = $c.GetStream(); $b = [Text.Encoding]::ASCII.GetBytes("GET $path HTTP/1.0`r`n`r`n"); $s.Write($b, 0, $b.Length)
    [int](((New-Object IO.StreamReader $s).ReadLine() -split ' ')[1])
  } finally { $c.Dispose() }
}

$server = $null; $game = $null
# The owner's side sits in a plain folder (its scripts only ever see the owner's fixed paths).
$plain = Join-Path $env:TEMP ('arpg-pub-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
$src2 = Join-Path $plain 'owner'; $addons2 = Join-Path $plain 'addons'; $pub2 = Join-Path $plain 'pub'
try {
  Put "$src2\Data\enUS\wow-update-enUS-20000.MPQ" ('patch one ' * 200000)
  [void][IO.Directory]::CreateDirectory($src2); [IO.File]::Copy("$env:SystemRoot\System32\PING.EXE", "$src2\Wow-64-all.exe")
  foreach ($a in 'ArpgUI', 'ArpgLock', 'ArpgGatherData') { Put "$addons2\$a\$a.toc" "toc $a"; Put "$addons2\$a\Main.lua" "main $a v1" }
  Put "$addons2\ArpgUI\Old.lua" 'old'
  [void][IO.Directory]::CreateDirectory("$mate\Data\enUS")
  Put "$mate\Interface\AddOns\DBM-Core\DBM.lua" 'dbm'
  Put "$mate\WTF\Config.wtf" "SET portal `"EU`"`r`nSET realmlist `"other.example`"`r`nSET gxWindow `"1`"`r`n"

  Publish
  & (Join-Path $PSScriptRoot 'make-client-kit.ps1') -Realm 127.0.0.1 -Port $Port -Out "$pub2\kit.zip" | Out-Null
  $cfg = Join-Path $plain 'web.json'
  @{ bind = '127.0.0.1'; port = $Port; client_dir = $pub2; log = "$plain\web.log" } | ConvertTo-Json | Set-Content $cfg
  $server = Start-Process py -ArgumentList '-I', "`"$root\arpg\signup\signup.py`"", '--config', "`"$cfg`"" -PassThru -WindowStyle Hidden
  $deadline = (Get-Date).AddSeconds(15)
  do { Start-Sleep -Milliseconds 300; try { $page = (Invoke-WebRequest "http://127.0.0.1:$Port/" -UseBasicParsing -TimeoutSec 2).Content } catch { $page = '' } } until ($page -or (Get-Date) -gt $deadline)
  Check 'sign-up page offers the kit' ($page -match '/client/kit\.zip')
  foreach ($bad in '/client/files/../manifest.json', '/client/files/..%2f..%2fweb.json', '/client/web.json', "/client/files/$('0' * 64)", '/client/') {
    Check "route refused: $bad" ((Get-Status $bad) -eq 404)
  }

  Invoke-WebRequest "http://127.0.0.1:$Port/client/kit.zip" -UseBasicParsing -OutFile "$plain\kit.zip"
  [void][IO.Directory]::CreateDirectory($kit)
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [IO.Compression.ZipFile]::ExtractToDirectory("$plain\kit.zip", $kit)
  Check 'kit has Install.cmd' ([IO.File]::Exists("$kit\Install.cmd"))
  $r = PS51 "$kit\install.ps1" @('-Client', $mate, '-NoShortcut', '-Unattended')
  Check "first install (exit $($r.Code))" ($r.Code -eq 0)
  if ($r.Code) { Write-Host $r.Out }
  Check 'patch, exe and all three addons installed' ((Txt 'Data\enUS\wow-update-enUS-20000.MPQ').Length -eq 2000000 -and [IO.File]::Exists("$mate\Wow-64-all.exe") -and
    (Txt 'Interface\AddOns\ArpgUI\Main.lua') -eq 'main ArpgUI v1' -and (Txt 'Interface\AddOns\ArpgLock\Main.lua') -eq 'main ArpgLock v1' -and (Txt 'Interface\AddOns\ArpgGatherData\Main.lua') -eq 'main ArpgGatherData v1')
  $w = Txt 'WTF\Config.wtf'
  Check 'realm set, portal line gone, other settings kept' ($w -match 'SET realmlist "127\.0\.0\.1"' -and $w -notmatch 'portal|other\.example' -and $w -match 'gxWindow')
  $r = Update
  Check 'second run: up to date' ($r.Code -eq 0 -and $r.Out -match 'Up to date')

  Put "$addons2\ArpgUI\Main.lua" 'main ArpgUI v2'; [IO.File]::Delete("$addons2\ArpgUI\Old.lua")
  Publish
  $r = Update
  Check 'only the changed file is downloaded' ($r.Code -eq 0 -and ([regex]::Matches($r.Out, 'downloading')).Count -eq 1 -and (Txt 'Interface\AddOns\ArpgUI\Main.lua') -eq 'main ArpgUI v2')
  Check 'removed addon file deleted, other addon kept' ((Txt 'Interface\AddOns\ArpgUI\Old.lua') -eq '<missing>' -and (Txt 'Interface\AddOns\DBM-Core\DBM.lua') -eq 'dbm')

  Put "$mate\Interface\AddOns\ArpgLock\Main.lua" 'broken by hand'
  $r = Update
  Check 'a damaged local file is repaired' ((Txt 'Interface\AddOns\ArpgLock\Main.lua') -eq 'main ArpgLock v1')

  # damaged download: two files change, one arrives damaged -> neither is installed
  Put "$addons2\ArpgUI\Main.lua" 'main ArpgUI v3'; Put "$addons2\ArpgLock\Main.lua" 'main ArpgLock v3'
  Publish
  $m = Get-Content "$pub2\manifest.json" -Raw | ConvertFrom-Json
  $blob = "$pub2\files\" + ($m.files | Where-Object path -eq 'Interface/AddOns/ArpgUI/Main.lua').sha256
  [IO.File]::WriteAllText($blob, 'main ArpgUI vX')
  $r = Update
  Check "damaged download refused, nothing installed (exit $($r.Code))" ($r.Code -eq 4 -and $r.Out -match 'Damaged' -and (Txt 'Interface\AddOns\ArpgUI\Main.lua') -eq 'main ArpgUI v2' -and (Txt 'Interface\AddOns\ArpgLock\Main.lua') -eq 'main ArpgLock v1')
  [IO.File]::WriteAllText($blob, 'main ArpgUI v3')

  # game running from the mate's folder
  $game = Start-Process "$mate\Wow-64-all.exe" -ArgumentList '-n', '60', '127.0.0.1' -PassThru -WindowStyle Hidden
  Start-Sleep 1
  $r = Update
  Check "WoW running: nothing changed (exit $($r.Code))" ($r.Code -eq 3 -and (Txt 'Interface\AddOns\ArpgUI\Main.lua') -eq 'main ArpgUI v2')
  Stop-Process -Id $game.Id -Force; $game.WaitForExit(); $game = $null
  $r = Update
  Check 'after closing it: updated' ($r.Code -eq 0 -and (Txt 'Interface\AddOns\ArpgUI\Main.lua') -eq 'main ArpgUI v3')

  $r = PS51 "$mate\ArpgUpdater\play.ps1" @('-Unattended')
  Check "shortcut run starts the game (exit $($r.Code))" ($r.Code -eq 0)
  if ($r.Code) { Write-Host $r.Out }

  # lists that name other paths
  $good = [IO.File]::ReadAllText("$pub2\manifest.json")
  foreach ($bad in '../evil.txt', 'Interface/AddOns/DBM-Core/DBM.lua', 'Interface/AddOns/ArpgUI/../DBM-Core/DBM.lua', 'WTF/Config.wtf', 'C:/evil.lua', 'Interface/AddOns/ArpgUI/x.exe') {
    $m = $good | ConvertFrom-Json; $m.files[0].path = $bad
    [IO.File]::WriteAllText("$pub2\manifest.json", ($m | ConvertTo-Json -Depth 4))
    $r = Update
    Check "list with '$bad' refused" ($r.Code -eq 4 -and $r.Out -match 'may not touch')
  }
  [IO.File]::WriteAllText("$pub2\manifest.json", $good)
  Check 'other addon + settings still untouched' ((Txt 'Interface\AddOns\DBM-Core\DBM.lua') -eq 'dbm' -and (Txt 'WTF\Config.wtf') -eq $w)

  Get-CimInstance Win32_Process -Filter "ParentProcessId = $($server.Id)" | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
  Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue; $server = $null
  $r = Update
  Check "server off: clear message (exit $($r.Code))" ($r.Code -eq 2 -and $r.Out -match 'Tailscale')
} finally {
  if ($game) { Stop-Process -Id $game.Id -Force -ErrorAction SilentlyContinue }
  if ($server) {
    Get-CimInstance Win32_Process -Filter "ParentProcessId = $($server.Id)" | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
    Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue
  }
  Start-Sleep -Milliseconds 500
  foreach ($d in $t, $plain) { if ([IO.Directory]::Exists($d)) { [IO.Directory]::Delete($d, $true) } }
}
if ($fails) { Write-Host "test-client-updater: $fails FAILED" -ForegroundColor Red; exit 1 }
Write-Host 'test-client-updater: ALL OK'
exit 0
