<#
  Moves the MySQL 8.0 data folder from C:\ProgramData to D: and turns off binary logging (owner 2026-12-14: C: full,
  ~30 GB was MySQL; our databases are ~1 GB, the rest is binlogs - only needed for replication, which we do not use).
  Run ONCE, elevated (Administrator). Steps, each logged to D:\WoWMoPProject\ServerData\pipeline\move-mysql.log:
    1. game servers down (SOAP .server shutdown, then wait / kill)  2. row counts before  3. stop MySQL80
    4. copy Data -> $Target without the binlogs  5. NetworkService full control on the copy
    6. my.ini: datadir -> $Target, log-bin -> skip-log-bin (old my.ini kept as my.ini.pre-move)
    7. old Data renamed Data.old  8. start MySQL80, compare row counts
    9. counts match -> Data.old deleted (frees C:); anything wrong -> roll back to the old folder and my.ini.
  The game servers are NOT restarted here (run restart-world.ps1 / rebuild-and-test.ps1 afterwards).
#>
param(
  [string]$Target = 'D:\WoWMoPProject\ServerData\mysql-data',
  [switch]$KeepOld,         # keep C:\...\Data.old instead of deleting it after a good start
  [string]$ExpectedCounts   # counts to compare with when MySQL is already down (first try 2026-12-14: 1082/24316/313954/101)
)
$ErrorActionPreference = 'Stop'
$Log = 'D:\WoWMoPProject\ServerData\pipeline\move-mysql.log'
$Ini = 'C:\ProgramData\MySQL\MySQL Server 8.0\my.ini'
$Old = 'C:\ProgramData\MySQL\MySQL Server 8.0\Data'
$Mysql = 'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
$Cnf = Join-Path $PSScriptRoot 'mysql.local.cnf'
function Say($m) { $l = "[{0:yyyy-MM-dd HH:mm:ss}] {1}" -f (Get-Date), $m; Write-Host $l; Add-Content -Path $Log -Value $l }
function Counts {
  $q = "SELECT (SELECT COUNT(*) FROM characters.characters),(SELECT COUNT(*) FROM characters.item_instance),(SELECT COUNT(*) FROM world.creature),(SELECT COUNT(*) FROM auth.account)"
  (& $Mysql "--defaults-extra-file=$Cnf" -N -e $q 2>$null | Out-String).Trim()
}

if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
  Write-Host 'Run this as Administrator.'; exit 2
}
Say '==== move-mysql-data start'
if ((Get-Content $Ini -Raw) -match '(?m)^\s*datadir\s*=\s*"?D:') { Say 'my.ini already points to D: - nothing to do'; Say 'DONE ok (already moved)'; exit 0 }

# 1. game servers down
$world = Get-Process worldserver -ErrorAction SilentlyContinue
if ($world) {
  Say 'shutting the world server down (saves players)'
  try { & (Join-Path $PSScriptRoot 'gm.ps1') '.server shutdown 1' | Out-Null } catch { }
  $deadline = (Get-Date).AddSeconds(90)
  while ((Get-Date) -lt $deadline -and (Get-Process worldserver -ErrorAction SilentlyContinue)) { Start-Sleep 2 }
  Get-Process worldserver -ErrorAction SilentlyContinue | Stop-Process -Force
}
Get-Process authserver -ErrorAction SilentlyContinue | Stop-Process -Force
Say 'game servers down'

# 2. counts before (MySQL already down after a failed first try: take them from -ExpectedCounts)
if ((Get-Service MySQL80).Status -eq 'Running') { $before = Counts } else { $before = $ExpectedCounts -replace '/', "`t" }
Say "counts before: $before"
if (-not $before) { Say 'DONE FAIL could not read row counts before the move (MySQL down? pass -ExpectedCounts) - nothing changed'; exit 3 }

# 3. stop MySQL
Stop-Service MySQL80
Say 'MySQL80 stopped'

# The my.ini backup goes to D: (2026-12-14: C: had 0 bytes free, the backup copy on C: failed).
$iniBackup = 'D:\WoWMoPProject\ServerData\pipeline\my.ini.pre-move'
try {
  # 4. copy without binlogs
  New-Item -ItemType Directory -Force $Target | Out-Null
  & robocopy $Old $Target /MIR /COPY:DAT /XF 'MSI-bin.*' '*-bin.0*' '*-bin.index' /R:1 /W:1 /NP /NFL /NDL | Out-Null
  if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE)" }
  $gb = (Get-ChildItem $Target -Recurse -File | Measure-Object Length -Sum).Sum / 1GB
  Say ("copied to {0} ({1:N2} GB, binlogs left out)" -f $Target, $gb)

  # 4b. the old binlogs are not needed anywhere (no replication): deleting them first frees C: before any write there.
  #     The index goes too, so a rolled-back server starts a fresh binlog instead of looking for the deleted files.
  $bin = Get-ChildItem $Old -File | Where-Object { $_.Name -match '-bin\.(\d+|index)$' }
  $binGb = ($bin | Measure-Object Length -Sum).Sum / 1GB
  $bin | Remove-Item -Force
  Say ("old binlogs deleted: {0} files, {1:N1} GB; C: free {2:N1} GB" -f $bin.Count, $binGb, ((Get-PSDrive C).Free / 1GB))

  # 5. rights for the service account
  & icacls $Target /grant '*S-1-5-20:(OI)(CI)F' /T /Q | Out-Null   # S-1-5-20 = NETWORK SERVICE
  Say 'NetworkService granted full control'

  # 6. my.ini
  Copy-Item $Ini $iniBackup -Force
  $text = [IO.File]::ReadAllText($Ini)
  $fwd = $Target -replace '\\', '/'
  $text = [regex]::Replace($text, '(?m)^\s*datadir\s*=.*$', "datadir=`"$fwd`"")
  $text = [regex]::Replace($text, '(?m)^\s*log-bin\s*=.*$', 'skip-log-bin')
  if ($text -notmatch '(?m)^skip-log-bin') { $text = [regex]::Replace($text, '(?m)^\[mysqld\]\s*$', "[mysqld]`r`nskip-log-bin", 1) }
  [IO.File]::WriteAllText($Ini, $text, [Text.Encoding]::ASCII)   # not $ini: PowerShell names ignore case
  Say "my.ini: datadir=$fwd, skip-log-bin (backup: $iniBackup)"

  # 7. old folder aside
  Rename-Item $Old 'Data.old'
  Say 'old Data renamed to Data.old'

  # 8. start + compare
  Start-Service MySQL80
  Start-Sleep 5
  $after = Counts
  Say "counts after:  $after"
  if ($after -ne $before) { throw "row counts differ (before '$before', after '$after')" }
}
catch {
  Say "ERROR: $($_.Exception.Message) - rolling back"
  Stop-Service MySQL80 -ErrorAction SilentlyContinue
  if (Test-Path $iniBackup) { Copy-Item $iniBackup $Ini -Force }
  if ((Test-Path "$Old.old") -and -not (Test-Path $Old)) { Rename-Item "$Old.old" 'Data' }
  Start-Service MySQL80 -ErrorAction SilentlyContinue
  Say 'DONE FAIL rolled back to the old folder on C: (the copy on D: is left for inspection)'
  exit 4
}

# 9. free C:
if (-not $KeepOld) {
  Remove-Item "$Old.old" -Recurse -Force
  Say 'Data.old deleted'
}
$free = (Get-PSDrive C).Free / 1GB
Say ("DONE ok: MySQL runs from {0}, binlogs off, C: free {1:N1} GB. Start the game servers again." -f $Target, $free)
