<#
.SYNOPSIS
  Applies upstream SQL updates (sql\updates\<db>\*.sql) that the database has not recorded in its `updates` table, in
  file-name order, and records each one (name, sha1, speed) the way the core's DB updater does.

  Why: our worldserver.conf has Updates.EnableDatabases = 0, so the server never applies them itself (found 2026-12-17:
  50 world updates from the syncs of 11-22 .. 12-08 had never reached the database).

  Stops a database at its first failing file (updates are one-way and may depend on each other); the rest of that
  database stays pending and is listed. Exit code = number of failed files.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File arpg\scripts\apply-upstream-sql.ps1 -DryRun   # list what is pending
  powershell -ExecutionPolicy Bypass -File arpg\scripts\apply-upstream-sql.ps1           # apply it (back up first)
#>
[CmdletBinding()]
param(
  [switch]$DryRun,
  [string[]]$Databases = @('auth', 'characters', 'world')
)
$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$mysql = 'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
$cnf = Join-Path $PSScriptRoot 'mysql.local.cnf'
$failed = 0

foreach ($db in $Databases) {
  $dir = Join-Path $RepoRoot "sql\updates\$db"
  if (-not (Test-Path $dir)) { continue }
  $applied = @(& $mysql "--defaults-extra-file=$cnf" $db -N -e 'SELECT name FROM updates' 2>$null | ForEach-Object { $_.Trim() })
  if ($LASTEXITCODE -ne 0) { Write-Host "skip  $db (no updates table?)" -ForegroundColor Yellow; continue }
  $pending = @(Get-ChildItem $dir -Filter '*.sql' | Sort-Object Name | Where-Object { $applied -notcontains $_.Name })
  if (-not $pending.Count) { Write-Host "ok    $db  no pending upstream updates"; continue }
  Write-Host "$db  $($pending.Count) pending upstream update(s)"
  foreach ($f in $pending) {
    if ($DryRun) { Write-Host "  pending  $($f.Name)"; continue }
    $path = $f.FullName -replace '\\', '/'
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $out = & $mysql "--defaults-extra-file=$cnf" $db -e "source $path" 2>&1 | Out-String
    $sw.Stop()
    if ($LASTEXITCODE -ne 0 -or $out -match 'ERROR \d+') {
      $failed++
      Write-Host "FAIL  $db  $($f.Name)`n$out" -ForegroundColor Red
      Write-Host "      stopped $db here; later files stay pending" -ForegroundColor Red
      break
    }
    $hash = (Get-FileHash $f.FullName -Algorithm SHA1).Hash
    $name = $f.Name -replace "'", "''"
    & $mysql "--defaults-extra-file=$cnf" $db -e "REPLACE INTO updates (name, hash, state, speed) VALUES ('$name', '$hash', 'RELEASED', $([int]$sw.ElapsedMilliseconds))" 2>&1 | Out-Null
    Write-Host "ok    $db  upstream $($f.Name)"
  }
}
exit $failed
