<#
.SYNOPSIS
  Builds the small zip a mate installs once (m8-friends): the installer + updater from arpg\client-updater and this server's address.

.DESCRIPTION
  The kit holds no game files: the updater downloads the patch, the Arpg* addons and the exe that publish-client.ps1 published,
  so the kit only changes when the server address or the installer does. publish-client.ps1 calls this script; the sign-up page
  offers the result as "Download the client kit" (/client/kit.zip).
.EXAMPLE
  pwsh -File arpg\scripts\make-client-kit.ps1
#>
[CmdletBinding()]
param(
  [string]$Realm = '',                 # the owner's Tailscale address; default: $RealmAddress in network.local.ps1
  [int]$Port = 0,                      # web server port; default: signup.local.json, else 8090
  [string]$Out = 'D:\WoWMoPProject\ServerData\client-publish\kit.zip'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $Realm) {
  $netConf = Join-Path $PSScriptRoot 'network.local.ps1'
  if (Test-Path $netConf) { . $netConf; $Realm = $RealmAddress }
}
if (-not $Realm) { Write-Error 'pass -Realm <your Tailscale address> (or set $RealmAddress in network.local.ps1)'; exit 2 }
if ($Realm -notmatch '^[A-Za-z0-9.-]{1,253}$') { Write-Error "bad realm address '$Realm'"; exit 2 }
if (-not $Port) {
  $Port = 8090
  $web = Join-Path $root 'arpg\signup\signup.local.json'
  if (Test-Path $web) { $c = Get-Content $web -Raw | ConvertFrom-Json; if ($c.port) { $Port = [int]$c.port } }
}
$stage = Join-Path $env:TEMP ('arpg-kit-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $stage, (Split-Path -Parent $Out) | Out-Null
try {
  foreach ($f in 'Install.cmd', 'install.ps1', 'play.ps1', 'README.txt') { Copy-Item (Join-Path $root "arpg\client-updater\$f") $stage }
  $json = [ordered]@{ server = "http://${Realm}:$Port"; realm = $Realm } | ConvertTo-Json
  [IO.File]::WriteAllText((Join-Path $stage 'config.json'), $json, (New-Object Text.UTF8Encoding($false)))
  $new = "$Out.new.zip"
  Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $new -Force
  Move-Item $new $Out -Force
} finally { Remove-Item $stage -Recurse -Force }
Write-Host "client kit: $Out (server http://${Realm}:$Port)"
exit 0
