<#
.SYNOPSIS
  m15-death-knight-level-one check: for each start (Undead -> Deathknell, Dwarf -> Coldridge Valley, Pandaren -> Wandering
  Isle) creates a Death Knight "Arpgdk" on the headless test account, checks the database (level 1, no Acherus gear, warrior
  outfit equipped), holds it online with the headless client, runs arpg\tests\dk\<file> over SOAP, then erases it.
  Not part of rebuild-and-test (that run holds Arpgtest on the same account); run it after a build. Exit 0 = all OK.
.EXAMPLE
  pwsh -File arpg\scripts\test-dk.ps1
  pwsh -File arpg\scripts\test-dk.ps1 -Only undead
#>
[CmdletBinding()]
param([string]$Only = '', [string]$Name = 'Arpgdk')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$headless = Join-Path $root 'contrib\headless-client'
$mysql = 'C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe'
$cnf = Join-Path $PSScriptRoot 'mysql.local.cnf'
$gm = Join-Path $PSScriptRoot 'gm.ps1'
$work = 'D:\WoWMoPProject\ServerData\pipeline'
function Q([string]$sql) { (& $mysql "--defaults-extra-file=$cnf" -N -e $sql 2>$null | Out-String).Trim() }

# The test account can hold one character: stop a running Arpgtest hold (rebuild-and-test leaves one for 20 min).
Get-CimInstance Win32_Process -Filter "Name like 'py%'" | Where-Object { $_.CommandLine -match 'headless\.py --cmd play' } |
  ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
Start-Sleep 3

$cases = @(
  @{ key = 'undead';   race = 5;  file = '75a-dk-undead.gmtest' },
  @{ key = 'dwarf';    race = 3;  file = '75b-dk-dwarf.gmtest' },
  @{ key = 'pandaren'; race = 24; file = '75c-dk-pandaren.gmtest' }
)
$failed = 0
foreach ($c in $cases) {
  if ($Only -and $c.key -ne $Only) { continue }
  if (Q "SELECT guid FROM characters.characters WHERE name = '$Name'") { & $gm ".character erase $Name" | Out-Null; Start-Sleep 2 }
  Push-Location $headless
  try { $out = & py headless.py --cmd create --create-name $Name --create-race $c.race --create-class 6 2>&1 | Out-String } finally { Pop-Location }
  $row = ''
  for ($i = 0; $i -lt 15 -and -not $row; $i++) {   # the new row is saved asynchronously
    $row = Q "SELECT guid, race, class, level, map FROM characters.characters WHERE name = '$Name'"
    if (-not $row) { Start-Sleep 1 }
  }
  if (-not $row) { Write-Host "FAIL $($c.key): not created"; Write-Host ($out -split "`n" | Select-String 'char_create|ERROR' | Select-Object -Last 5 | Out-String); $failed++; continue }
  $f = $row -split "`t"
  Write-Host "created $($c.key): race=$($f[1]) class=$($f[2]) level=$($f[3]) map=$($f[4])"
  if ([int]$f[2] -ne 6 -or [int]$f[3] -ne 1) { Write-Host "FAIL $($c.key): class / level"; $failed++ }
  # Hold it online, run the GM file, log out.
  $holdOut = Join-Path $work "dk-hold-$($c.key).out"
  $hold = Start-Process -FilePath 'py' -ArgumentList "headless.py --cmd play --char $($f[0]) --hold 300" -WorkingDirectory $headless `
            -NoNewWindow -PassThru -RedirectStandardOutput $holdOut -RedirectStandardError "$holdOut.err"
  $deadline = (Get-Date).AddSeconds(90)
  while ((Get-Date) -lt $deadline -and -not (Select-String -Path $holdOut -Pattern 'LOGIN-OK' -Quiet -ErrorAction SilentlyContinue)) {
    if ($hold.HasExited) { break }; Start-Sleep 2
  }
  if (-not (Select-String -Path $holdOut -Pattern 'LOGIN-OK' -Quiet -ErrorAction SilentlyContinue)) {
    Write-Host "FAIL $($c.key): could not log in (see $holdOut)"; $failed++
  } else {
    Start-Sleep 3
    & (Join-Path $PSScriptRoot 'run-gmtests.ps1') -Dir (Join-Path $root 'arpg\tests\dk') -Filter $c.file
    if ($LASTEXITCODE -ne 0) { $failed++ }
  }
  if (-not $hold.HasExited) { $hold.Kill() }
  Start-Sleep 5
  # Gear after the first login (the Acherus outfit is swapped for the race's Warrior outfit there; logout saved it).
  $equipped = Q "SELECT COUNT(*) FROM characters.character_inventory ci JOIN characters.characters c ON c.guid = ci.guid WHERE c.name = '$Name' AND ci.bag = 0 AND ci.slot < 19"
  $acherus = Q "SELECT COUNT(*) FROM characters.character_inventory ci JOIN characters.characters c ON c.guid = ci.guid JOIN characters.item_instance ii ON ii.guid = ci.item JOIN world.item_template it ON it.entry = ii.itemEntry WHERE c.name = '$Name' AND it.RequiredLevel >= 50"
  Write-Host "gear $($c.key): equipped=$equipped acherus_items=$acherus"
  if ([int]$equipped -lt 1 -or [int]$acherus -ne 0) { Write-Host "FAIL $($c.key): gear"; $failed++ }
  if ($c.key -eq 'pandaren') {   # m15b: the Warrior's Wandering Isle start - "Much to Learn" in the log, the sword taken away
    $quest = Q "SELECT COUNT(*) FROM characters.character_queststatus q JOIN characters.characters c ON c.guid = q.guid WHERE c.name = '$Name' AND q.quest = 30045"
    $sword = Q "SELECT COUNT(*) FROM characters.character_inventory ci JOIN characters.characters c ON c.guid = ci.guid JOIN characters.item_instance ii ON ii.guid = ci.item WHERE c.name = '$Name' AND ii.itemEntry = 73210"
    Write-Host "start pandaren: much_to_learn=$quest trainee_sword=$sword"
    if ([int]$quest -ne 1 -or [int]$sword -ne 0) { Write-Host "FAIL pandaren: start quest"; $failed++ }
  }
  & $gm ".character erase $Name" | Out-Null
  Start-Sleep 2
}
& $gm ".arpg config reset" | Out-Null
if ($failed) { Write-Host "test-dk: $failed failure(s)"; exit 1 }
Write-Host 'test-dk: ALL OK'
exit 0
