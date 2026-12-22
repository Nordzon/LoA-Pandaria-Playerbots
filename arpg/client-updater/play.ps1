<#
  Pandaria ARPG updater + launcher (m8-friends). Lives in <WoW folder>\ArpgUpdater\ and is started by the desktop shortcut.
  Asks the owner's PC which client files are current, downloads the ones that differ, checks them, installs them, starts WoW.
  It only ever writes or deletes: our client patch, Wow-64-all.exe, this script, and files in Interface\AddOns\Arpg*.
  Must run on Windows PowerShell 5.1. Exit codes: 0 ok, 2 server not reachable, 3 WoW is running, 4 bad list or download.
#>
param(
  [switch]$NoStart,      # update only
  [switch]$Unattended    # never ask anything (tests)
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'   # the progress bar makes downloads very slow in PowerShell 5.1
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$client = Split-Path -Parent $here
$exe = Join-Path $client 'Wow-64-all.exe'

# The only places this script may write to. Fixed here on purpose: the server's list cannot add others.
$allowed = @(
  '^Data/enUS/wow-update-enUS-20000\.MPQ$',
  '^Wow-64-all\.exe$',
  '^ArpgUpdater/play\.ps1$',
  '^Interface/AddOns/Arpg[A-Za-z0-9]*(/[A-Za-z0-9_-][A-Za-z0-9_-]*)*/[A-Za-z0-9_-]+\.(lua|toc|xml|blp|tga|ttf|ogg|mp3)$'
)

function Say($text, $color = 'Gray') { Write-Host $text -ForegroundColor $color }

function Get-Sha256([string]$Path) {
  $sha = [Security.Cryptography.SHA256]::Create()
  $s = [IO.File]::Open($Path, 'Open', 'Read', 'ReadWrite')
  try { return ([BitConverter]::ToString($sha.ComputeHash($s)) -replace '-', '').ToLowerInvariant() } finally { $s.Dispose(); $sha.Dispose() }
}

function Local-Path([string]$Rel) { Join-Path $client ($Rel -replace '/', '\') }

function Stop-With([int]$Code, [string]$Text) { $e = New-Object Exception $Text; $e.Data['code'] = $Code; throw $e }

function Test-WowRunning {
  $root = $client.TrimEnd('\') + '\'
  foreach ($p in Get-Process -Name 'Wow*' -ErrorAction SilentlyContinue) {
    if ($p.Path -and $p.Path.StartsWith($root, [StringComparison]::OrdinalIgnoreCase)) { return $true }
  }
  return $false
}

function Update-Client {
  $server = ([IO.File]::ReadAllText((Join-Path $here 'config.json')) | ConvertFrom-Json).server.TrimEnd('/')
  Say "Checking for updates on $server ..."
  try { $answer = Invoke-WebRequest "$server/client/manifest.json" -UseBasicParsing -TimeoutSec 10 }
  catch { Stop-With 2 "Can't reach the server. Is Tailscale connected, and is the owner's PC on?`n($($_.Exception.Message))" }

  try { $manifest = $answer.Content | ConvertFrom-Json } catch { Stop-With 4 'The update list is not readable.' }
  $files = @($manifest.files)
  if (-not $files.Count) { Stop-With 4 'The update list is empty.' }
  $listed = @{}
  foreach ($f in $files) {
    $ok = $false
    foreach ($rule in $allowed) { if ([string]$f.path -match $rule) { $ok = $true } }
    if (-not $ok) { Stop-With 4 "The update list names a file this updater may not touch: $($f.path)" }
    if ([string]$f.sha256 -cnotmatch '^[0-9a-f]{64}$') { Stop-With 4 "Bad checksum in the update list: $($f.path)" }
    $listed[[string]$f.path] = $true
  }

  $need = @($files | Where-Object {
    $p = Local-Path $_.path
    -not (Test-Path -LiteralPath $p -PathType Leaf) -or (Get-Item -LiteralPath $p).Length -ne $_.size -or (Get-Sha256 $p) -ne $_.sha256
  })
  # Files we no longer ship, in our own addon folders only.
  $stale = @()
  $addons = Join-Path $client 'Interface\AddOns'
  if (Test-Path -LiteralPath $addons) {
    foreach ($dir in Get-ChildItem -LiteralPath $addons -Directory -Filter 'Arpg*') {
      if ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
      foreach ($f in Get-ChildItem -LiteralPath $dir.FullName -Recurse -File) {
        $rel = 'Interface/AddOns/' + $dir.Name + ($f.FullName.Substring($dir.FullName.Length) -replace '\\', '/')
        if (-not $listed.ContainsKey($rel)) { $stale += $f.FullName }
      }
    }
  }
  if (-not $need.Count -and -not $stale.Count) { Say "Up to date (version $($manifest.version))." 'Green'; return }

  while (Test-WowRunning) {
    if ($Unattended) { Stop-With 3 'WoW is running.' }
    Say 'An update is ready, but WoW is still running.' 'Yellow'
    Read-Host 'Close the game, then press Enter' | Out-Null
  }

  # Download and check everything first; the client is touched only when all of it is good.
  $tmp = Join-Path $here 'download'
  if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force }
  New-Item -ItemType Directory -Force $tmp | Out-Null
  try {
    foreach ($f in $need) {
      Say ("  downloading {0} ({1:N0} KB)" -f $f.path, [math]::Ceiling($f.size / 1KB))
      $part = Join-Path $tmp $f.sha256
      # .NET calls, not cmdlets, for paths: PowerShell 5.1 trips over a client folder with [ ] in its name.
      $web = New-Object Net.WebClient
      try { $web.DownloadFile("$server/client/files/$($f.sha256)", $part) }
      catch { Stop-With 4 "Download failed: $($f.path)`n($($_.Exception.Message))" }
      finally { $web.Dispose() }
      if ((Get-Item -LiteralPath $part).Length -ne $f.size -or (Get-Sha256 $part) -ne $f.sha256) {
        Stop-With 4 "Damaged download: $($f.path). Nothing was changed; try again."
      }
    }
    foreach ($f in $need) {
      $dst = Local-Path $f.path
      [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
      [IO.File]::Copy((Join-Path $tmp $f.sha256), $dst, $true)
    }
    foreach ($p in $stale) { Remove-Item -LiteralPath $p -Force }
  } finally { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
  Say "Updated to version $($manifest.version): $($need.Count) file(s) new or changed, $($stale.Count) removed." 'Green'
}

while ($true) {
  try { Update-Client; break }
  catch {
    $code = $_.Exception.Data['code']; if (-not $code) { $code = 4 }
    Say $_.Exception.Message 'Red'
    if ($Unattended) { exit $code }
    if ($NoStart) { $q = Read-Host '[R]etry or [Q]uit' } else { $q = Read-Host '[R]etry, [S]tart the game anyway, or [Q]uit' }
    if ($q -match '^[sS]' -and -not $NoStart) { break }
    if ($q -match '^[qQ]') { exit $code }
  }
}
if (-not $NoStart) {
  if (-not (Test-Path -LiteralPath $exe)) { Say "Not found: $exe" 'Red'; if (-not $Unattended) { Read-Host 'Press Enter to close' | Out-Null }; exit 4 }
  $start = New-Object Diagnostics.ProcessStartInfo $exe
  $start.WorkingDirectory = $client
  [void][Diagnostics.Process]::Start($start)
}
exit 0
