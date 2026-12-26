param(
    [ValidateRange(1,3600)][int]$Seconds=20,
    [string]$Name='CatCursorLite.exe'
)
$ErrorActionPreference='Stop'
function Get-CatSample {
    $rows = Get-CimInstance Win32_Process | Select-Object Name, ProcessId, ParentProcessId
    $ids = @($rows | Where-Object Name -eq $Name | Select-Object -ExpandProperty ProcessId)
    if (!$ids.Count) { throw "找不到正在运行的 $Name" }
    do {
        $children = @($rows | Where-Object {
            $_.Name -eq 'msedgewebview2.exe' -and $_.ParentProcessId -in $ids -and $_.ProcessId -notin $ids
        } | Select-Object -ExpandProperty ProcessId)
        $ids += $children
    } while ($children.Count)
    $items = Get-Process -Id $ids
    [pscustomobject]@{
        ids = ($ids | Sort-Object) -join ','
        count = $items.Count
        time = Get-Date
        cpu = ($items | Measure-Object CPU -Sum).Sum
        privateMiB = [math]::Round(($items | Measure-Object PrivateMemorySize64 -Sum).Sum/1MB,1)
    }
}
$first=Get-CatSample
Start-Sleep -Seconds $Seconds
$last=Get-CatSample
if($first.ids -ne $last.ids){throw '采样期间进程发生变化，请等待状态稳定后重试。'}
$duration=($last.time-$first.time).TotalSeconds
[pscustomobject]@{
    seconds=[math]::Round($duration,2)
    processes=$last.count
    privateMiB=$last.privateMiB
    cpuPercent=[math]::Round(100*($last.cpu-$first.cpu)/$duration/[Environment]::ProcessorCount,3)
    logical=[Environment]::ProcessorCount
} | ConvertTo-Json
