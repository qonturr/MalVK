param([string]$LogFile)
$ErrorActionPreference = 'Stop'
# Print only allowlisted diagnostic fields. No raw lines, paths or package names.
function Read-MalVKMarker {
 process {
  $line=[string]$_
  if ($line -match 'MalVK Auto (game=[a-z-]+ profile=[a-z-]+ ramMiB=\d+ reserveMiB=\d+ pressure=[01]|heapMiB=\d+ allocationMiB=\d+ budgetSeen=[01]|budget queried)\b') { $Matches[0] }
  elseif ($line -match 'MalVK M1 Mali arch=\d+ cores=\d+ model=[A-Za-z0-9 /-]{1,32} backend=(JM|CSF)') { $Matches[0] }
  elseif ($line -match 'GPU_SHAREABILITY_FAULT|VK_ERROR_DEVICE_LOST|VK_ERROR_OUT_OF_DEVICE_MEMORY|VK_ERROR_OUT_OF_HOST_MEMORY|DXGI_ERROR_DEVICE_RESET|887A0007|MalVK M1: (?:initial MEM_SYNC failed|deferred MEM_SYNC failed|blocked submit after error|blocked CSF job after error)') { $Matches[0] }
  elseif ($line -match '\blmkd\b.*\bkill(ing)?\b') { 'System lmkd kill marker (target unknown)' }
 }
}
if ($LogFile) { Get-Content -LiteralPath $LogFile | Read-MalVKMarker }
else {
 & adb logcat -d -v brief | Read-MalVKMarker
 if ($LASTEXITCODE) {throw 'adb logcat failed'}
}
