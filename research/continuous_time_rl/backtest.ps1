param(
    [string]$Output = (Join-Path $PSScriptRoot 'backtest'),
    [int]$PathCount = 250,
    [int]$ExecutionSeed = 8162
)
$ErrorActionPreference = 'Stop'
[System.Threading.Thread]::CurrentThread.CurrentCulture = [cultureinfo]::InvariantCulture
$legacy = Join-Path (Split-Path $PSScriptRoot) 'treasury_etf_hedging/results'
$daily = @(Import-Csv (Join-Path $legacy 'daily.csv') | Where-Object strategy -eq 'HJB 5d')
$dates = @($daily | Select-Object -Last 5)
$cfg = Get-Content (Join-Path $PSScriptRoot 'config.json') -Raw | ConvertFrom-Json
$cfg.execution_dates = @($dates.execution_date)
$cfg.kappas = @($cfg.kappas[1])
$cfg.seeds = @($cfg.seeds[0])
New-Item -ItemType Directory -Force $Output | Out-Null
$configPath = Join-Path $Output 'backtest_training.json'
$cfg | ConvertTo-Json -Depth 4 | Set-Content $configPath -Encoding UTF8
& (Join-Path $PSScriptRoot 'run.ps1') -Config $configPath -Output $Output
$metrics = @(Import-Csv (Join-Path $Output 'metrics.csv'))
$parameters = @(Import-Csv (Join-Path $Output 'parameters.csv'))
$market = @{}
Get-Content (Join-Path $legacy 'market.csv') | Select-Object -Skip 2 | ForEach-Object {
    $c = $_.Split(',')
    $market[$c[0]] = [pscustomobject]@{tlt=[double]$c[9]; iefPnl=[double]$c[5]; tltPnl=[double]$c[11]}
}
$initial = [double]$daily[$daily.Count - 6].position
$reference = [double]$parameters[0].reference_ief_close
$rng = New-Object Random($ExecutionSeed)
$dt = 1.0 / 252
$fee = 0.0002
$positions = @{}
$positions['rl_mean'] = $initial
for ($path = 1; $path -le $PathCount; $path++) { $positions["rl_gaussian_$path"] = $initial }
$ledger = for ($i = 0; $i -lt $dates.Count; $i++) {
    $baseline = $dates[$i]
    $m = $metrics[$i]
    $weights = Import-Csv (Join-Path (Join-Path $Output $m.run) 'weights.csv') | Select-Object -Last 1
    $slope = [double]$weights.actor_y / [double]$m.scale_tau
    $intercept = ([double]$weights.actor_constant * $cfg.inventory_scale -
        [double]$weights.actor_y * [double]$m.center_inventory) / [double]$m.scale_tau
    $shockSd = [double]$m.gaussian_sd
    $execution = $market[$baseline.execution_date]
    $pnl = $market[$baseline.date]
    $closing = [int]($i -eq ($dates.Count - 1))
    $initialHjb = if ($i -eq 0) { $initial } else { [double]$dates[$i-1].position }
    $qHjb = [double]$baseline.position
    $hjbGross = ($pnl.iefPnl + $qHjb * $pnl.tltPnl) / $reference
    $hjbTurnover = ([math]::Abs($qHjb - $initialHjb)*$execution.tlt + $closing*[math]::Abs($qHjb)*$pnl.tlt) / $reference
    if ([math]::Abs($hjbGross - [double]$baseline.gross) -gt 1e-12 -or
        [math]::Abs($hjbTurnover - [double]$baseline.turnover) -gt 1e-12 -or
        [math]::Abs($hjbGross - $fee*$hjbTurnover - [double]$baseline.net) -gt 1e-12) {
        throw "Legacy P&L/turnover mismatch for $($baseline.date)"
    }
    [pscustomobject]@{date=$baseline.date; execution_date=$baseline.execution_date; signal_date=$baseline.signal_date;
        strategy='original_hjb'; path=0; start_position=$initialHjb; position=$qHjb; gross=$hjbGross;
        turnover=$hjbTurnover; cost=$fee*$hjbTurnover; net=$hjbGross-$fee*$hjbTurnover}
    for ($path = 0; $path -le $PathCount; $path++) {
        $key = if ($path -eq 0) { 'rl_mean' } else { "rl_gaussian_$path" }
        $shock = if ($path -eq 0) { 0.0 } else {
            $shockSd * [math]::Sqrt(-2*[math]::Log(1-$rng.NextDouble())) * [math]::Cos(2*[math]::PI*$rng.NextDouble())
        }
        $old = $positions[$key]
        $u = $slope * $old + $intercept + $shock
        $q = if ([math]::Abs($slope*$dt) -lt 1e-8) { $old + $u*$dt } else {
            $old + $u*([math]::Exp($slope*$dt)-1)/$slope
        }
        $positions[$key] = $q
        $turnover = ([math]::Abs($q-$old)*$execution.tlt + $closing*[math]::Abs($q)*$pnl.tlt) / $reference
        $gross = ($pnl.iefPnl + $q*$pnl.tltPnl) / $reference
        [pscustomobject]@{date=$baseline.date; execution_date=$baseline.execution_date; signal_date=$baseline.signal_date;
            strategy=$(if ($path -eq 0) {'rl_mean'} else {'rl_gaussian'}); path=$path; start_position=$old;
            position=$q; gross=$gross; turnover=$turnover; cost=$fee*$turnover; net=$gross-$fee*$turnover}
    }
}
$ledger | Export-Csv (Join-Path $Output 'ledger.csv') -NoTypeInformation
$ledger | Group-Object strategy,path | ForEach-Object {
    $g = $_.Group
    [pscustomobject]@{strategy=$g[0].strategy; path=$g[0].path; gross=($g.gross | Measure-Object -Sum).Sum;
        net=($g.net | Measure-Object -Sum).Sum; turnover=($g.turnover | Measure-Object -Sum).Sum;
        cost=($g.cost | Measure-Object -Sum).Sum}
} | Export-Csv (Join-Path $Output 'path_summary.csv') -NoTypeInformation
[pscustomobject]@{path_count=$PathCount; execution_seed=$ExecutionSeed; fee=$fee; initial_inventory=$initial} |
    ConvertTo-Json | Set-Content (Join-Path $Output 'execution_config.json')
