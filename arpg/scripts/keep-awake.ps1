<#
.SYNOPSIS
  Keeps the PC awake until a given time (owner 2026-12-16: "the machine may fall asleep, I'll be away").
.DESCRIPTION
  Same method as overnight.ps1: SetThreadExecutionState (ES_CONTINUOUS | ES_SYSTEM_REQUIRED) held by this process, no
  power-setting change. The display may still turn off. Writes a heartbeat line every 10 min to
  D:\WoWMoPProject\ServerData\pipeline\keep-awake.log so check-ins can see it is alive. Ends at -Until (or when killed);
  Windows then applies the normal sleep timer again.
  Start detached:
    Start-Process pwsh -ArgumentList '-NoProfile','-File','arpg\scripts\keep-awake.ps1','-Until','18:30' -WindowStyle Minimized
#>
param([string]$Until = '18:30')

$end = [datetime]::ParseExact($Until, 'HH:mm', $null)
if ($end -lt (Get-Date)) { $end = $end.AddDays(1) }
$log = 'D:\WoWMoPProject\ServerData\pipeline\keep-awake.log'
Add-Type -Namespace Arpg -Name Power -MemberDefinition '[DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint f);'
[void][Arpg.Power]::SetThreadExecutionState([uint32]'0x80000001')   # ES_CONTINUOUS | ES_SYSTEM_REQUIRED
Add-Content $log "[$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')] keep-awake start (pid $PID), until $($end.ToString('yyyy-MM-dd HH:mm'))"
while ((Get-Date) -lt $end) {
  Start-Sleep -Seconds 600
  [void][Arpg.Power]::SetThreadExecutionState([uint32]'0x80000001')
  Add-Content $log "[$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')] alive"
}
[void][Arpg.Power]::SetThreadExecutionState([uint32]'0x80000000')   # ES_CONTINUOUS only: normal sleep again
Add-Content $log "[$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')] keep-awake end"
