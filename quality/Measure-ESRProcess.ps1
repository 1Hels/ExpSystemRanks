<#
Read-only Windows performance capture for T10. Explicit PID; no process
modification, game memory inspection, injection, network or save access.
CPU percentages describe the whole selected process, not ESR alone.
#>
[CmdletBinding()]
param(
    [int]$GameProcessId,
    [ValidateRange(1,86400)][int]$DurationSeconds = 7200,
    [ValidateRange(1,300)][int]$IntervalSeconds = 5,
    [string]$OutputCsv,
    [switch]$SelfTest
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Measure-ProcessSeries {
    param([int]$TargetId, [int]$Duration, [int]$Interval, [string]$Destination)
    if ($TargetId -le 0) { throw 'Specify a positive process ID.' }
    if ([string]::IsNullOrWhiteSpace($Destination)) { throw 'Specify a new CSV destination.' }
    if ($Interval -gt $Duration) { throw 'Interval cannot exceed duration.' }
    $target = Get-Process -Id $TargetId -ErrorAction Stop
    $identity = $target.StartTime.ToUniversalTime().Ticks
    $processors = [Environment]::ProcessorCount
    $culture = [Globalization.CultureInfo]::InvariantCulture
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $previousTime = $null
    $previousCpu = $null
    $count = 0
    $reason = 'duration_complete'
    # CreateNew refuses to overwrite an existing capture.
    $stream = [IO.File]::Open($Destination, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::Read)
    try {
        $writer = [IO.StreamWriter]::new($stream, [Text.UTF8Encoding]::new($false))
        try {
            $writer.WriteLine('elapsed_s,utc,cpu_seconds,process_cpu_one_core_pct,process_cpu_machine_pct,private_bytes,working_set_bytes,logical_processors')
            $writer.Flush()
            while ($true) {
                try {
                    $p = Get-Process -Id $TargetId -ErrorAction Stop
                    if ($p.StartTime.ToUniversalTime().Ticks -ne $identity) {
                        $reason = 'process_identity_changed'
                        break
                    }
                    $cpu = $p.TotalProcessorTime.TotalSeconds
                    $private = $p.PrivateMemorySize64
                    $working = $p.WorkingSet64
                    $elapsed = $clock.Elapsed.TotalSeconds
                    if ($p.HasExited) { $reason = 'process_exited'; break }
                } catch {
                    $reason = 'process_unavailable'
                    break
                }
                $oneCore = ''
                $machine = ''
                if ($null -ne $previousTime) {
                    $dt = $elapsed - $previousTime
                    $dc = $cpu - $previousCpu
                    if ($dt -le 0 -or $dc -lt 0) { $reason = 'invalid_counter_sequence'; break }
                    $oneCore = (100.0 * $dc / $dt).ToString('F6', $culture)
                    $machine = (100.0 * $dc / $dt / $processors).ToString('F6', $culture)
                }
                $values = @($elapsed.ToString('F6', $culture), [DateTime]::UtcNow.ToString('o', $culture),
                    $cpu.ToString('F6', $culture), $oneCore, $machine,
                    $private.ToString($culture), $working.ToString($culture), $processors.ToString($culture))
                $writer.WriteLine(($values -join ','))
                $writer.Flush()
                $count++
                $previousTime = $elapsed
                $previousCpu = $cpu
                if ($elapsed -ge $Duration) { break }
                $remaining = $Duration - $clock.Elapsed.TotalSeconds
                if ($remaining -gt 0) {
                    $delay = [Math]::Min([double]$Interval, $remaining)
                    Start-Sleep -Milliseconds ([int][Math]::Max(1, [Math]::Ceiling($delay * 1000)))
                }
            }
        } finally { $writer.Dispose() }
    } finally { $stream.Dispose() }
    [pscustomobject]@{
        samples = $count
        end_reason = $reason
        requested_duration_s = $Duration
        elapsed_s = [Math]::Round($clock.Elapsed.TotalSeconds, 3)
    }
}

if ($SelfTest) {
    $file = Join-Path ([IO.Path]::GetTempPath()) ('esr-perf-' + [Guid]::NewGuid().ToString('N') + '.csv')
    try {
        $r = Measure-ProcessSeries -TargetId $PID -Duration 2 -Interval 1 -Destination $file
        $rows = @(Import-Csv -LiteralPath $file)
        if ($r.end_reason -ne 'duration_complete' -or $rows.Count -lt 2 -or $r.samples -ne $rows.Count) { throw 'Capture did not complete.' }
        if ($rows[0].process_cpu_one_core_pct -ne '' -or $rows[0].process_cpu_machine_pct -ne '') { throw 'Initial CPU delta must be missing.' }
        $culture = [Globalization.CultureInfo]::InvariantCulture
        for ($i=0; $i -lt $rows.Count; $i++) {
            if ([long]$rows[$i].private_bytes -le 0 -or [long]$rows[$i].working_set_bytes -le 0) { throw 'Missing process measurements.' }
            if ($i -gt 0) {
                if ([double]::Parse($rows[$i].elapsed_s,$culture) -le [double]::Parse($rows[$i-1].elapsed_s,$culture)) { throw 'Non-monotonic elapsed time.' }
                if ([double]::Parse($rows[$i].process_cpu_one_core_pct,$culture) -lt 0) { throw 'Negative CPU delta.' }
            }
        }
        $original = [IO.File]::ReadAllText($file)
        $rejected = $false
        try { $null = Measure-ProcessSeries -TargetId $PID -Duration 1 -Interval 1 -Destination $file } catch { $rejected = $true }
        if (!$rejected -or [IO.File]::ReadAllText($file) -ne $original) { throw 'Existing capture must be preserved.' }
        Write-Output 'PASS Windows process capture: actual self process counters, monotonic sampling, initial missing CPU delta, existing file protection'
    } finally { if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file } }
    exit 0
}
Measure-ProcessSeries -TargetId $GameProcessId -Duration $DurationSeconds -Interval $IntervalSeconds -Destination $OutputCsv | ConvertTo-Json -Compress
