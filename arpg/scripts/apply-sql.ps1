<#
.SYNOPSIS
  Applies mod_arpg SQL files (modules\mod_arpg\sql\world\*.sql -> world DB, sql\characters\*.sql -> characters DB),
  in file-name order. Files are idempotent by rule (CLAUDE.md), so re-running is safe.
  First, pending upstream updates (sql\updates\<db>, not yet in the db's `updates` table) via apply-upstream-sql.ps1, so
  our files always run after upstream's (2026-12-17; -SkipUpstream to leave them out).

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File arpg\scripts\apply-sql.ps1
#>
[CmdletBinding()]
param([string]$Filter = '*', [switch]$SkipUpstream)
$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$mysql = 'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
$cnf = Join-Path $PSScriptRoot 'mysql.local.cnf'
$failed = 0
if (-not $SkipUpstream -and $Filter -eq '*') {
  & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'apply-upstream-sql.ps1')
  $failed += $LASTEXITCODE
}
foreach ($pair in @(@('world', 'world'), @('characters', 'characters'))) {
  $dir = Join-Path $RepoRoot "modules\mod_arpg\sql\$($pair[0])"
  if (-not (Test-Path $dir)) { continue }
  foreach ($f in Get-ChildItem $dir -Filter "$Filter.sql" | Sort-Object Name) {
    $path = $f.FullName -replace '\\', '/'
    $out = & $mysql "--defaults-extra-file=$cnf" $pair[1] -e "source $path" 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { $failed++; Write-Host "FAIL  $($pair[1])  $($f.Name)`n$out" -ForegroundColor Red }
    else { Write-Host "ok    $($pair[1])  $($f.Name)" }
  }
}
exit $failed
