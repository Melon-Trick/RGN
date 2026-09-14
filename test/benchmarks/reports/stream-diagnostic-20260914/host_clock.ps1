param([Parameter(Mandatory=$true)][string]$OutputPath,
      [ValidateSet('openssl','sleep')][string]$Mode = 'openssl')
$ErrorActionPreference = 'Stop'
$startInfo = [System.Diagnostics.ProcessStartInfo]::new()
$startInfo.FileName = 'wsl.exe'
$startInfo.UseShellExecute = $false
$startInfo.CreateNoWindow = $true
$startInfo.RedirectStandardOutput = $true
$startInfo.RedirectStandardError = $true
$linuxScript = '/mnt/' + $PSScriptRoot.Substring(0,1).ToLowerInvariant() + $PSScriptRoot.Substring(2).Replace('\','/') + '/host_clock.py'
foreach ($argument in @('-d','Ubuntu','--','python3',$linuxScript,'--mode',$Mode)) { $startInfo.ArgumentList.Add($argument) }
$process = [System.Diagnostics.Process]::new()
$process.StartInfo = $startInfo
[void]$process.Start()
$clock = [System.Diagnostics.Stopwatch]::new()
$record = $null
$begun = $false
$ended = $false
while (-not $process.StandardOutput.EndOfStream) {
    $line = $process.StandardOutput.ReadLine()
    if ($line -eq 'BTS_CLOCK_BEGIN') { $clock.Start(); $begun = $true }
    elseif ($line -eq 'BTS_CLOCK_END') { $clock.Stop(); $ended = $true }
    else { $record = $line | ConvertFrom-Json }
}
$diagnostics = $process.StandardError.ReadToEnd()
$process.WaitForExit()
if ($process.ExitCode -ne 0 -or -not $begun -or -not $ended -or $null -eq $record) { throw "Clock probe failed: $diagnostics" }
$record | Add-Member -NotePropertyName windows_elapsed_ms -NotePropertyValue $clock.Elapsed.TotalMilliseconds
$record | Add-Member -NotePropertyName windows_stopwatch_frequency -NotePropertyValue ([System.Diagnostics.Stopwatch]::Frequency)
$record | Add-Member -NotePropertyName scope -NotePropertyValue 'One marker-delimited run, excluding WSL startup; includes pipe delivery uncertainty.'
$record | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $OutputPath -Encoding utf8
$process.Dispose()
