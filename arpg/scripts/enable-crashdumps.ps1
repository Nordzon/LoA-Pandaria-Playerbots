#Requires -RunAsAdministrator
<#
  Owner 2026-12-02: when the game client (Wow-64-all.exe) crashes, Windows saves a minidump (small, ~1 MB) to
  D:\WoWMoPProject\ServerData\crashdumps (keeps the last 10). Needed for crashes that kill the client before WoW's own
  crash reporter runs (heap corruption 0xc0000374: no file in the client's Errors folder).
  Run once from an admin PowerShell:   pwsh -File arpg\scripts\enable-crashdumps.ps1
  Undo:                                pwsh -File arpg\scripts\enable-crashdumps.ps1 -Remove
#>
param([switch]$Remove)
$key = 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting\LocalDumps\Wow-64-all.exe'
if ($Remove) {
  Remove-Item $key -Recurse -ErrorAction SilentlyContinue
  Write-Host 'Crash dumps for Wow-64-all.exe switched off.'
  return
}
$dir = 'D:\WoWMoPProject\ServerData\crashdumps'
New-Item -ItemType Directory -Force $dir | Out-Null
New-Item -Path $key -Force | Out-Null
New-ItemProperty -Path $key -Name DumpFolder -PropertyType ExpandString -Value $dir -Force | Out-Null
New-ItemProperty -Path $key -Name DumpType -PropertyType DWord -Value 1 -Force | Out-Null    # 1 = minidump
New-ItemProperty -Path $key -Name DumpCount -PropertyType DWord -Value 10 -Force | Out-Null
Get-ItemProperty $key | Select-Object DumpFolder, DumpType, DumpCount | Format-List
Write-Host "Crash dumps for Wow-64-all.exe go to $dir"
