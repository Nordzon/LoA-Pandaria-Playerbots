<#
.SYNOPSIS
  Runs GM-command test scripts (arpg\tests\*.gmtest) against the running worldserver via SOAP.

.DESCRIPTION
  .gmtest format, one directive per line:
      # comment
      > .some gm command          send it; its reply becomes "the last reply"
      ? regex                     last reply must match (case-insensitive)
      ! regex                     last reply must NOT match
      ~ 500                       wait 500 ms (respawns, ticks)
      * regex                     like ?, but re-sends the last command every 2 s until it matches (max 20 s; timer events)
      *180 regex                  the same with its own time limit in seconds
  A file passes if every ? and ! holds. Exit code = number of failed files.

.EXAMPLE
  .\arpg\scripts\run-gmtests.ps1                  # all tests except the quest files (84*)
  .\arpg\scripts\run-gmtests.ps1 -Quests          # really all: nightly runs
  .\arpg\scripts\run-gmtests.ps1 -Filter scaling  # files whose name contains "scaling"
#>
param([string]$Filter = '', [switch]$Quests, [string]$Dir = (Join-Path $PSScriptRoot '..\tests'))
$ErrorActionPreference = 'Stop'
$gm = Join-Path $PSScriptRoot 'gm.ps1'
$failedFiles = 0

# Progress in the worldserver console (owner 2026-11-26): ".arpg progress <text>" prints a line there. Never fails a test
# (an older server without the command just answers with an error).
function Show-Progress([string]$text) { try { & $gm ".arpg progress $text" | Out-Null } catch { } }

$files = @(Get-ChildItem $Dir -Filter '*.gmtest' | Where-Object { $_.Name -like "*$Filter*" })
# Quest tests only when named by -Filter or with -Quests (owner 2027-01-02: only when touched, or in a nightly run).
if (-not $Filter -and -not $Quests) {
  $skipped = @($files | Where-Object { $_.Name -like '84*' })
  $files = @($files | Where-Object { $_.Name -notlike '84*' })
  if ($skipped.Count) { Write-Host "SKIPPED $($skipped.Count) quest files (84*): -Quests runs them too" }
}
$index = 0
Show-Progress "tests start: $($files.Count) files"
foreach ($file in $files) {
  $index++
  Show-Progress "tests $index/$($files.Count) $($file.Name) ..."
  $last = ''; $fails = @(); $n = 0
  foreach ($line in Get-Content $file.FullName) {
    $n++
    $t = $line.Trim()
    if ($t -eq '' -or $t.StartsWith('#')) { continue }
    $op = $t.Substring(0, 1); $arg = $t.Substring(1).Trim()
    switch ($op) {
      '>' {
        # A command that throws (bad reply, SOAP down) is a failed check, not the end of the whole run.
        $lastCmd = $arg
        try { $last = (& $gm $arg 2>&1 | Out-String) } catch { $last = "EXCEPTION: $($_.Exception.Message)"; $fails += "line ${n}: $last" }
        # 2026-12-07: a continent change (the tests switch between Mulgore and Elwynn) leaves the test character on a loading
        # screen for a few seconds - "character not online" then is a wait, not a failure: retry up to 3 times, 3 s apart.
        for ($retry = 0; $retry -lt 3 -and $last -match 'character not online' -and $arg -notmatch 'not online'; $retry++) {
          Start-Sleep -Seconds 3
          try { $last = (& $gm $arg 2>&1 | Out-String) } catch { $last = "EXCEPTION: $($_.Exception.Message)" }
        }
      }
      '*' {
        # Like '?', but re-runs the last command every 2 s until it matches (up to 20 s, or "*<seconds> regex"): for events
        # that come on a timer.
        $secs = 20
        if ($arg -match '^(\d+)\s+(.+)$') { $secs = [int]$Matches[1]; $arg = $Matches[2] }
        $deadline = (Get-Date).AddSeconds($secs)
        while ($last -notmatch $arg -and (Get-Date) -lt $deadline) {
          Start-Sleep -Seconds 2
          try { $last = (& $gm $lastCmd 2>&1 | Out-String) } catch { $last = "EXCEPTION: $($_.Exception.Message)" }
        }
        if ($last -notmatch $arg) { $fails += "line ${n}: expected (within $secs s) /$arg/ in: $($last.Trim())" }
      }
      '?' { if ($last -notmatch $arg) { $fails += "line ${n}: expected /$arg/ in: $($last.Trim())" } }
      '!' { if ($last -match $arg) { $fails += "line ${n}: did not expect /$arg/ in: $($last.Trim())" } }
      '~' { Start-Sleep -Milliseconds ([int]$arg) }
      default { $fails += "line ${n}: unknown directive '$op'" }
    }
  }
  if ($fails.Count -eq 0) { Write-Host "PASS  $($file.Name)" -ForegroundColor Green; Show-Progress "tests $index/$($files.Count) $($file.Name) PASS" }
  else {
    $failedFiles++
    Write-Host "FAIL  $($file.Name)" -ForegroundColor Red
    $fails | ForEach-Object { Write-Host "      $_" }
    Show-Progress "tests $index/$($files.Count) $($file.Name) FAIL ($($fails.Count) checks)"
  }
}
Show-Progress "tests done: $($files.Count - $failedFiles) passed, $failedFiles failed"
exit $failedFiles
