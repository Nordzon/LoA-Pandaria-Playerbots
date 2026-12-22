<#
  Pandaria ARPG updater + launcher (m8-friends). Lives in <WoW folder>\ArpgUpdater\ and is started by the desktop shortcut.
  Asks the owner's PC which client files are current, downloads the ones that differ, checks them, installs them, starts WoW.
  It only ever writes or deletes: our client patch, Wow-64-all.exe, its own ArpgUpdater folder, Interface\AddOns\Arpg*, and the
  addon folders of optional packs the player ticked in the checklist (-PickAddons, shortcut "Pandaria ARPG Addons").
  Must run on Windows PowerShell 5.1. Exit codes: 0 ok, 2 server not reachable, 3 WoW is running, 4 bad list or download.
#>
param(
  [switch]$NoStart,      # update only
  [switch]$PickAddons,   # show the checklist of optional addons first
  [string]$Pick = '',    # instead of the checklist: pack ids with commas between, or "none"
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

# Optional packs: whole addon folders, never Blizzard's or ours; plain addon file types only.
$packFolder = '^(?!Blizzard_|Arpg)[A-Za-z0-9_][A-Za-z0-9_-]*$'
$packFile = "^[A-Za-z0-9_-]+(/[A-Za-z0-9_!]([A-Za-z0-9_!' .-]*[A-Za-z0-9_!'-])?)*/(LICENSE|[A-Za-z0-9_!][A-Za-z0-9_!' .-]*(\.(lua|toc|xml|blp|tga|ttf|ogg|mp3|m2|txt|md)| LICENSE))$"
$stateFile = Join-Path $here 'addons.json'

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

# Packs this updater installed: id -> { sha256, folders }.
function Read-Packs {
  $h = @{}
  if (Test-Path -LiteralPath $stateFile) {
    try {
      foreach ($p in @(([IO.File]::ReadAllText($stateFile) | ConvertFrom-Json).packs)) {
        if ($p.id -and -not @($p.folders | Where-Object { $_ -notmatch $packFolder }).Count) { $h[[string]$p.id] = $p }
      }
    } catch { Say 'The list of installed addons was unreadable; pick them again in the checklist.' 'Yellow' }
  }
  return $h
}
function Save-Packs($h) {
  [IO.File]::WriteAllText($stateFile, (@{ packs = @($h.Values) } | ConvertTo-Json -Depth 4), (New-Object Text.UTF8Encoding($false)))
}
function Addon-Path([string]$Folder) { [IO.Path]::Combine($client, 'Interface\AddOns', $Folder) }

# The checklist window. Returns the ticked ids, or $null when it was cancelled.
function New-Checklist($Packs, $Installed) {
  Add-Type -AssemblyName System.Windows.Forms, System.Drawing
  [Windows.Forms.Application]::EnableVisualStyles()
  $form = New-Object Windows.Forms.Form
  $form.Text = 'Pandaria ARPG - optional addons'; $form.Font = New-Object Drawing.Font 'Segoe UI', 10
  $form.AutoScaleDimensions = New-Object Drawing.SizeF 96, 96; $form.AutoScaleMode = 'Dpi'
  $form.ClientSize = New-Object Drawing.Size 640, 600; $form.StartPosition = 'CenterScreen'
  $form.FormBorderStyle = 'FixedDialog'; $form.MaximizeBox = $false; $form.MinimizeBox = $false; $form.TopMost = $true
  $top = New-Object Windows.Forms.Label
  $top.Text = "Tick the addons you want. They are kept up to date with the server owner's.`nUnticking one removes it; its settings are kept."
  $top.SetBounds(16, 12, 608, 44); $form.Controls.Add($top)
  $list = New-Object Windows.Forms.Panel
  $list.SetBounds(16, 62, 608, 470); $list.AutoScroll = $true; $list.BorderStyle = 'FixedSingle'; $list.BackColor = [Drawing.SystemColors]::Window
  $form.Controls.Add($list)
  $y = 8
  foreach ($p in $Packs) {
    $box = New-Object Windows.Forms.CheckBox
    $box.Name = $p.id; $box.Tag = 'pack'; $box.Checked = $Installed.ContainsKey([string]$p.id)
    $own = -not $box.Checked -and @($p.folders | Where-Object { [IO.Directory]::Exists((Addon-Path $_)) }).Count
    $box.Text = '{0}  ({1:N1} MB{2})' -f $p.title, ($p.size / 1MB), $(if ($own) { '; you have your own copy' } else { '' })
    $box.Font = New-Object Drawing.Font 'Segoe UI', 10, ([Drawing.FontStyle]::Bold); $box.UseMnemonic = $false
    $box.SetBounds(10, $y, 570, 24); $list.Controls.Add($box)
    $about = New-Object Windows.Forms.Label
    $about.Text = $p.about; $about.UseMnemonic = $false; $about.ForeColor = [Drawing.SystemColors]::ControlText
    $about.SetBounds(30, ($y + 24), 550, 38); $list.Controls.Add($about)
    $y += 64
  }
  $all = New-Object Windows.Forms.Button; $all.Text = 'Tick all'; $all.SetBounds(16, 548, 100, 36)
  $all.Add_Click({ foreach ($c in $list.Controls) { if ($c.Tag -eq 'pack') { $c.Checked = $true } } }.GetNewClosure())
  $ok = New-Object Windows.Forms.Button; $ok.Text = 'OK'; $ok.DialogResult = 'OK'; $ok.SetBounds(408, 548, 100, 36)
  $no = New-Object Windows.Forms.Button; $no.Text = 'Cancel'; $no.DialogResult = 'Cancel'; $no.SetBounds(524, 548, 100, 36)
  $form.Controls.AddRange(@($all, $ok, $no)); $form.AcceptButton = $ok; $form.CancelButton = $no
  return $form
}
function Show-Checklist($Packs, $Installed) {
  $form = New-Checklist $Packs $Installed
  try {
    if ($form.ShowDialog() -ne 'OK') { return $null }
    $ids = @($form.Controls | ForEach-Object { $_.Controls } | Where-Object { $_.Tag -eq 'pack' -and $_.Checked } | ForEach-Object { $_.Name })
    return , $ids
  } finally { $form.Dispose() }
}

# Checks every name in a downloaded pack, then unpacks it into $To. Nothing outside the pack's own folders gets through.
function Expand-Pack([string]$Zip, $Pack, [string]$To) {
  Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
  $z = [IO.Compression.ZipFile]::OpenRead($Zip)
  try {
    foreach ($e in $z.Entries) {
      if ($e.FullName -notmatch $packFile -or ($e.FullName -split '/')[0] -notin $Pack.folders) { Stop-With 4 "Addon pack '$($Pack.title)' holds a file that may not be installed: $($e.FullName)" }
    }
    foreach ($e in $z.Entries) {
      $dst = [IO.Path]::Combine($To, ($e.FullName -replace '/', '\'))
      [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
      [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $dst, $true)
    }
  } finally { $z.Dispose() }
  foreach ($f in $Pack.folders) { if (-not [IO.Directory]::Exists([IO.Path]::Combine($To, $f))) { Stop-With 4 "Addon pack '$($Pack.title)' has no folder $f" } }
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

  $packs = @($manifest.packs | Where-Object { $_ })
  foreach ($p in $packs) {
    if ([string]$p.id -cnotmatch '^[a-z0-9]{1,40}$' -or [string]$p.sha256 -cnotmatch '^[0-9a-f]{64}$' -or -not @($p.folders).Count -or
        @($p.folders | Where-Object { [string]$_ -notmatch $packFolder }).Count) { Stop-With 4 "The addon list names a folder this updater may not touch: $($p.id) $($p.folders -join ', ')" }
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
  # Optional packs: what is installed, what the player wants, what has to change.
  $have = Read-Packs
  $want = @($have.Keys)
  if ($script:PickAddons -and $packs.Count) {
    if ($script:Pick) { $want = @($script:Pick -split ',' | Where-Object { $_ -ne 'none' }) }
    elseif (-not $Unattended) { $picked = Show-Checklist $packs $have; if ($null -ne $picked) { $want = @($picked) } }
    $script:PickAddons = $false; $script:Pick = ''; $script:wanted = $want     # a retry does not ask again
  } elseif ($null -ne $script:wanted) { $want = @($script:wanted) }
  $packNeed = @($packs | Where-Object {
    $p = $_
    $p.id -in $want -and (-not $have.ContainsKey([string]$p.id) -or $have[[string]$p.id].sha256 -ne $p.sha256 -or
      @($p.folders | Where-Object { -not [IO.Directory]::Exists((Addon-Path $_)) }).Count)
  })
  $packGone = @($packs | Where-Object { $_.id -notin $want -and $have.ContainsKey([string]$_.id) } | ForEach-Object { $have[[string]$_.id] })

  if (-not $need.Count -and -not $stale.Count -and -not $packNeed.Count -and -not $packGone.Count) { Say "Up to date (version $($manifest.version))." 'Green'; return }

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
    foreach ($f in @($need) + @($packNeed | ForEach-Object { [pscustomobject]@{ path = "addon $($_.title)"; size = $_.size; sha256 = $_.sha256 } })) {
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
    $n = 0; $unpacked = @{}
    foreach ($p in $packNeed) { $n++; $to = [IO.Path]::Combine($tmp, "p$n"); Expand-Pack (Join-Path $tmp $p.sha256) $p $to; $unpacked[[string]$p.id] = $to }

    foreach ($f in $need) {
      $dst = Local-Path $f.path
      [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
      [IO.File]::Copy((Join-Path $tmp $f.sha256), $dst, $true)
    }
    foreach ($p in $stale) { Remove-Item -LiteralPath $p -Force }
    foreach ($p in $packGone) {
      foreach ($f in $p.folders) { $d = Addon-Path $f; if ([IO.Directory]::Exists($d)) { [IO.Directory]::Delete($d, $true) } }
      $have.Remove([string]$p.id); Save-Packs $have
    }
    [void][IO.Directory]::CreateDirectory((Join-Path $client 'Interface\AddOns'))
    foreach ($p in $packNeed) {
      $ours = @(); if ($have.ContainsKey([string]$p.id)) { $ours = @($have[[string]$p.id].folders) }
      foreach ($f in $p.folders) {
        $d = Addon-Path $f
        if ([IO.Directory]::Exists($d)) {
          if ($f -in $ours) { [IO.Directory]::Delete($d, $true) }
          else {   # the player's own copy: put aside, never deleted
            $keep = [IO.Path]::Combine($here, 'your-old-addons', (Get-Date -Format 'yyyyMMdd-HHmmss'))
            [void][IO.Directory]::CreateDirectory($keep); [IO.Directory]::Move($d, [IO.Path]::Combine($keep, $f))
            Say "  your own copy of $f was moved to $keep" 'Yellow'
          }
        }
        [IO.Directory]::Move([IO.Path]::Combine($unpacked[[string]$p.id], $f), $d)
      }
      foreach ($f in $ours) { if ($f -notin $p.folders) { $d = Addon-Path $f; if ([IO.Directory]::Exists($d)) { [IO.Directory]::Delete($d, $true) } } }
      $have[[string]$p.id] = [pscustomobject]@{ id = $p.id; sha256 = $p.sha256; folders = @($p.folders) }
      Save-Packs $have
    }
  } finally { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
  Say "Updated to version $($manifest.version): $($need.Count) file(s) new or changed, $($stale.Count) removed." 'Green'
  if ($packNeed.Count) { Say "Addons installed or updated: $(($packNeed | ForEach-Object { $_.title }) -join ', ')" 'Green' }
  if ($packGone.Count) { Say "Addons removed: $(($packGone | ForEach-Object { $_.id }) -join ', ')" 'Green' }
}

$script:wanted = $null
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
