<#
.SYNOPSIS
  Makes the current client patch, Arpg* addons and exe the version mates get (m8-friends). Their updater fetches the changes the
  next time they start the game with the "Play Pandaria ARPG" shortcut. No server restart.

.DESCRIPTION
  Run it by hand when a client change is live on the server; nothing is published automatically. Files go into
  <Out>\files\<sha256>, then manifest.json is swapped in one step. Files of the previous version stay for mates who are mid-download.
  Served by arpg\signup\signup.py (/client/...). Also rebuilds the client kit.
.EXAMPLE
  pwsh -File arpg\scripts\publish-client.ps1
  pwsh -File arpg\scripts\publish-client.ps1 -DryRun      # only show what would change for mates
#>
[CmdletBinding()]
param(
  [string]$Client = 'D:\WoWMoPProject\MOP-5.4.8.18414-enUS-Repack',
  [string]$Addons = '',
  [string]$Out = 'D:\WoWMoPProject\ServerData\client-publish',
  [switch]$DryRun,
  [switch]$NoKit
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $Addons) { $Addons = Join-Path $root 'arpg\addons' }
$Addons = (Resolve-Path $Addons).Path.TrimEnd('\')

function Get-Sha256([string]$Path) {
  $sha = [Security.Cryptography.SHA256]::Create()
  $s = [IO.File]::Open($Path, 'Open', 'Read', 'ReadWrite')     # readable while the owner's game runs
  try { return ([BitConverter]::ToString($sha.ComputeHash($s)) -replace '-', '').ToLowerInvariant() } finally { $s.Dispose(); $sha.Dispose() }
}

$src = [ordered]@{
  'Data/enUS/wow-update-enUS-20000.MPQ' = Join-Path $Client 'Data\enUS\wow-update-enUS-20000.MPQ'
  'Wow-64-all.exe'                      = Join-Path $Client 'Wow-64-all.exe'
  'ArpgUpdater/play.ps1'                = Join-Path $root 'arpg\client-updater\play.ps1'
}
# Same rule as in play.ps1: a name it would refuse must fail here, not on every mate's PC.
$addonRule = '^Interface/AddOns/Arpg[A-Za-z0-9]*(/[A-Za-z0-9_-][A-Za-z0-9_-]*)*/[A-Za-z0-9_-]+\.(lua|toc|xml|blp|tga|ttf|ogg|mp3)$'
foreach ($f in Get-ChildItem $Addons -Recurse -File | Sort-Object FullName) {
  $rel = 'Interface/AddOns' + ($f.FullName.Substring($Addons.Length) -replace '\\', '/')
  if ($rel -notmatch $addonRule) { Write-Error "the updater would refuse this addon file: $rel"; exit 1 }
  $src[$rel] = $f.FullName
}

$files = foreach ($rel in $src.Keys) {
  if (-not (Test-Path $src[$rel])) { Write-Error "missing: $($src[$rel])"; exit 1 }
  [pscustomobject]@{ path = $rel; size = (Get-Item $src[$rel]).Length; sha256 = (Get-Sha256 $src[$rel]) }
}

$manifest = Join-Path $Out 'manifest.json'
$oldRaw = if (Test-Path $manifest) { [IO.File]::ReadAllText($manifest) } else { '' }
$old = @{}; if ($oldRaw) { foreach ($f in ($oldRaw | ConvertFrom-Json).files) { $old[$f.path] = $f.sha256 } }
$changed = @($files | Where-Object { $old[$_.path] -ne $_.sha256 })
$removed = @($old.Keys | Where-Object { $_ -notin $files.path })
$changed | ForEach-Object { Write-Host ("  {0} {1} ({2:N0} KB)" -f $(if ($old.ContainsKey($_.path)) { 'changed' } else { 'new    ' }), $_.path, [math]::Ceiling($_.size / 1KB)) }
$removed | ForEach-Object { Write-Host "  removed $_" }
if ($DryRun) { Write-Host "dry run: $($changed.Count) new or changed, $($removed.Count) removed; nothing published"; exit 0 }

if ($changed.Count -or $removed.Count) {
  $store = Join-Path $Out 'files'
  New-Item -ItemType Directory -Force $store | Out-Null
  foreach ($f in $files) {
    $blob = Join-Path $store $f.sha256
    if (Test-Path $blob) { continue }
    $in = [IO.File]::Open($src[$f.path], 'Open', 'Read', 'ReadWrite')
    try { $o = [IO.File]::Create("$blob.tmp"); try { $in.CopyTo($o) } finally { $o.Dispose() } } finally { $in.Dispose() }
    if ((Get-Sha256 "$blob.tmp") -ne $f.sha256) { Remove-Item "$blob.tmp"; Write-Error "$($f.path) changed while it was being published: run this again"; exit 1 }
    Move-Item "$blob.tmp" $blob -Force
  }
  $version = Get-Date -Format 'yyyy-MM-dd HH:mm'
  $json = [ordered]@{ version = $version; files = @($files) } | ConvertTo-Json -Depth 4
  [IO.File]::WriteAllText("$manifest.tmp", $json, (New-Object Text.UTF8Encoding($false)))
  Move-Item "$manifest.tmp" $manifest -Force
  $keep = @($files.sha256) + @($old.Values)
  Get-ChildItem $store -File | Where-Object Name -notin $keep | Remove-Item -Force -Confirm:$false
  Write-Host "published version ${version}: $($changed.Count) new or changed, $($removed.Count) removed, $($files.Count) files in all"
} else { Write-Host 'nothing changed since the last publish' }

if (-not $NoKit) {
  & (Join-Path $PSScriptRoot 'make-client-kit.ps1') -Out (Join-Path $Out 'kit.zip')
  if ($LASTEXITCODE -ne 0) { exit 1 }
}
exit 0
