<#
.SYNOPSIS
  Makes the current client patch, Arpg* addons and exe the version mates get (m8-friends). Their updater fetches the changes the
  next time they start the game with the "Play Pandaria ARPG" shortcut. No server restart.

.DESCRIPTION
  Run it after every release, once the change is live on the server (owner 2026-12-29); no script does it by itself. Files go into
  <Out>\files\<sha256>, then manifest.json is swapped in one step. Files of the previous version stay for mates who are mid-download.
  Optional addons: the packs in arpg\client-updater\addon-packs.json, taken from the owner's client folder, one zip each. Mates tick
  the ones they want. An installed addon that is in no pack is only mentioned.
  Served by arpg\signup\signup.py (/client/...). Also rebuilds the client kit.
.EXAMPLE
  pwsh -File arpg\scripts\publish-client.ps1
  pwsh -File arpg\scripts\publish-client.ps1 -DryRun      # only show what would change for mates
#>
[CmdletBinding()]
param(
  [string]$Client = 'D:\WoWMoPProject\MOP-5.4.8.18414-enUS-Repack',
  [string]$Addons = '',
  [string]$Packs = '',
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

# --- optional addon packs. Same rules as in play.ps1. A pack is zipped again only when a file in it changed.
if (-not $Packs) { $Packs = Join-Path $root 'arpg\client-updater\addon-packs.json' }
$packFolder = '^(?!Blizzard_|Arpg)[A-Za-z0-9_][A-Za-z0-9_-]*$'
$packFile = "^[A-Za-z0-9_-]+(/[A-Za-z0-9_!]([A-Za-z0-9_!' .-]*[A-Za-z0-9_!'-])?)*/(LICENSE|[A-Za-z0-9_!][A-Za-z0-9_!' .-]*(\.(lua|toc|xml|blp|tga|ttf|ogg|mp3|m2|txt|md)| LICENSE))$"
$theirs = Join-Path $Client 'Interface\AddOns'
$packSrc = [ordered]@{}; $skipped = @()
$packDefs = @(Get-Content $Packs -Raw | ConvertFrom-Json)
foreach ($p in $packDefs) {
  $list = [ordered]@{}
  if ($p.id -cnotmatch '^[a-z0-9]{1,40}$') { Write-Error "bad pack id '$($p.id)'"; exit 1 }
  foreach ($folder in $p.folders) {
    $dir = Join-Path $theirs $folder
    if ($folder -notmatch $packFolder -or -not (Test-Path (Join-Path $dir "$folder.toc"))) { Write-Error "pack $($p.id): '$folder' is not an addon folder in $theirs"; exit 1 }
    foreach ($f in Get-ChildItem $dir -Recurse -File | Sort-Object FullName) {
      $rel = $folder + ($f.FullName.Substring($dir.Length) -replace '\\', '/')
      if ($rel -match $packFile) { $list[$rel] = $f.FullName } else { $skipped += $rel }
    }
  }
  $packSrc[$p.id] = $list
}
if ($skipped) { Write-Host "  left out of the packs (not addon files): $($skipped -join ', ')" }
if (Test-Path $theirs) {
  $extra = @(Get-ChildItem $theirs -Directory | Where-Object { $_.Name -match $packFolder -and $_.Name -notin $packDefs.folders } | ForEach-Object Name)
  if ($extra) { Write-Host "  in your client but in no pack (add to addon-packs.json to offer): $($extra -join ', ')" -ForegroundColor Yellow }
}
function Get-TreeHash($list) {
  $text = ($list.Keys | ForEach-Object { "$_ $(Get-Sha256 $list[$_])" }) -join "`n"
  [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($text))).ToLowerInvariant()
}
function New-PackZip($list, [string]$Path) {
  Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
  if (Test-Path $Path) { Remove-Item $Path }
  $z = [IO.Compression.ZipFile]::Open($Path, 'Create')
  try { foreach ($rel in $list.Keys) { [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $list[$rel], $rel) } } finally { $z.Dispose() }
}

$manifest = Join-Path $Out 'manifest.json'
$oldRaw = if (Test-Path $manifest) { [IO.File]::ReadAllText($manifest) } else { '' }
$old = @{}; if ($oldRaw) { foreach ($f in ($oldRaw | ConvertFrom-Json).files) { $old[$f.path] = $f.sha256 } }
$changed = @($files | Where-Object { $old[$_.path] -ne $_.sha256 })
$removed = @($old.Keys | Where-Object { $_ -notin $files.path })
$changed | ForEach-Object { Write-Host ("  {0} {1} ({2:N0} KB)" -f $(if ($old.ContainsKey($_.path)) { 'changed' } else { 'new    ' }), $_.path, [math]::Ceiling($_.size / 1KB)) }
$removed | ForEach-Object { Write-Host "  removed $_" }
$store = Join-Path $Out 'files'
$oldPacks = @{}; if ($oldRaw) { foreach ($p in @(($oldRaw | ConvertFrom-Json).packs | Where-Object { $_ })) { $oldPacks[$p.id] = $p } }
$tree = @{}; foreach ($p in $packDefs) { $tree[$p.id] = Get-TreeHash $packSrc[$p.id] }
$packZip = @($packDefs | Where-Object { -not $oldPacks[$_.id] -or $oldPacks[$_.id].tree -ne $tree[$_.id] -or -not (Test-Path (Join-Path $store $oldPacks[$_.id].sha256)) })
$packText = @($packDefs | Where-Object { $o = $oldPacks[$_.id]; $o -and ($o.title -ne $_.title -or $o.about -ne $_.about -or ($o.folders -join '|') -ne ($_.folders -join '|')) })
$packGone = @($oldPacks.Keys | Where-Object { $_ -notin $packDefs.id })
$packZip | ForEach-Object { Write-Host "  addon pack $($_.title): $(if ($oldPacks[$_.id]) { 'changed' } else { 'new' })" }
$packGone | ForEach-Object { Write-Host "  addon pack ${_}: no longer offered (mates who have it keep it)" }
if ($DryRun) { Write-Host "dry run: $($changed.Count) new or changed, $($removed.Count) removed, $($packZip.Count) addon pack(s) new or changed; nothing published"; exit 0 }

if ($changed.Count -or $removed.Count -or $packZip.Count -or $packText.Count -or $packGone.Count) {
  New-Item -ItemType Directory -Force $store | Out-Null
  $packsOut = foreach ($p in $packDefs) {
    if ($p.id -in $packZip.id) {
      $tmpZip = Join-Path $store "$($p.id).tmp"
      New-PackZip $packSrc[$p.id] $tmpZip
      $hash = Get-Sha256 $tmpZip; $size = (Get-Item $tmpZip).Length
      Move-Item $tmpZip (Join-Path $store $hash) -Force
    } else { $hash = $oldPacks[$p.id].sha256; $size = $oldPacks[$p.id].size }
    [pscustomobject]@{ id = $p.id; title = $p.title; about = $p.about; folders = @($p.folders); size = $size; sha256 = $hash; tree = $tree[$p.id] }
  }
  foreach ($f in $files) {
    $blob = Join-Path $store $f.sha256
    if (Test-Path $blob) { continue }
    $in = [IO.File]::Open($src[$f.path], 'Open', 'Read', 'ReadWrite')
    try { $o = [IO.File]::Create("$blob.tmp"); try { $in.CopyTo($o) } finally { $o.Dispose() } } finally { $in.Dispose() }
    if ((Get-Sha256 "$blob.tmp") -ne $f.sha256) { Remove-Item "$blob.tmp"; Write-Error "$($f.path) changed while it was being published: run this again"; exit 1 }
    Move-Item "$blob.tmp" $blob -Force
  }
  $version = Get-Date -Format 'yyyy-MM-dd HH:mm'
  $json = [ordered]@{ version = $version; files = @($files); packs = @($packsOut) } | ConvertTo-Json -Depth 5
  [IO.File]::WriteAllText("$manifest.tmp", $json, (New-Object Text.UTF8Encoding($false)))
  Move-Item "$manifest.tmp" $manifest -Force
  $keep = @($files.sha256) + @($old.Values) + @($packsOut.sha256) + @($oldPacks.Values | ForEach-Object { $_.sha256 })
  Get-ChildItem $store -File | Where-Object Name -notin $keep | Remove-Item -Force -Confirm:$false
  Write-Host "published version ${version}: $($changed.Count) new or changed, $($removed.Count) removed, $($files.Count) files in all, $(@($packsOut).Count) addon packs ($($packZip.Count) new or changed)"
} else { Write-Host 'nothing changed since the last publish' }

if (-not $NoKit) {
  & (Join-Path $PSScriptRoot 'make-client-kit.ps1') -Out (Join-Path $Out 'kit.zip')
  if ($LASTEXITCODE -ne 0) { exit 1 }
}
exit 0
