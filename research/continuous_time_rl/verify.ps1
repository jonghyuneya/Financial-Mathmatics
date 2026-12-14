$ErrorActionPreference = 'Stop'
[System.Threading.Thread]::CurrentThread.CurrentCulture = [cultureinfo]::InvariantCulture
$root = Join-Path $PSScriptRoot 'results'
$cfg = Get-Content (Join-Path $root 'config_used.json') -Raw | ConvertFrom-Json
$metrics = @(Import-Csv (Join-Path $root 'metrics.csv'))
$counts = $cfg.execution_dates.Count * $cfg.kappas.Count * $cfg.seeds.Count
if ($metrics.Count -ne $counts -or @($metrics.run | Sort-Object -Unique).Count -ne $counts) {
    throw 'Unexpected design cells'
}
$parameters = @{}
Import-Csv (Join-Path $root 'parameters.csv') | ForEach-Object { $parameters[$_.execution_date] = $_ }
foreach ($row in $metrics) {
    $folder = Join-Path $root $row.run
    $p = $parameters[$row.execution_date]
    $t = [double]$p.horizon_sessions / 252
    $d = [double]$row.kappa / 2 * [math]::Log([math]::PI * [double]$row.kappa / [double]$p.lambda)
    $sd = [math]::Sqrt([double]$row.kappa / (2 * [double]$p.lambda))
    $grid = @(Import-Csv (Join-Path $folder 'grid.csv'))
    $steps = [int]$p.horizon_sessions * $cfg.substeps_per_session
    if ($grid.Count -ne ($steps + 1) * $cfg.heldout_centered_inventory.Count) { throw 'Incomplete evaluation grid' }
    foreach ($point in $grid) {
        $shift = ($t - [double]$point.t_years) * $d
        if ([math]::Abs([double]$point.rl_value - [double]$point.rl_adjusted_value - $shift) -gt 1e-14 -or
            [math]::Abs([double]$point.rl_sd - $sd) -gt 1e-12) { throw "Entropy check failed in $($row.run)" }
        if ([math]::Abs($t - [double]$point.t_years) -lt 1e-12) {
            $g = -[double]$p.eta * [math]::Pow([double]$point.inventory, 2)
            if ([math]::Abs([double]$point.rl_value - $g) -gt 1e-14 -or
                [math]::Abs([double]$point.hjb_value - $g) -gt 1e-14) { throw 'Terminal value mismatch' }
        }
    }
    $tail = Import-Csv (Join-Path $folder 'training.csv') | Select-Object -Last 1
    if ([int]$tail.episodes -ne $cfg.updates * $cfg.batch_episodes -or
        [math]::Abs(2 * [double]$tail.loss - [math]::Pow([double]$tail.residual_rmse, 2)) -gt 1e-22) {
        throw 'Training log mismatch'
    }
    foreach ($point in (Import-Csv (Join-Path $folder 'objective.csv'))) {
        $sum = [double]$point.risk_cost + [double]$point.trading_cost + [double]$point.terminal_cost
        if ([math]::Abs($sum - [double]$point.total_cost) -gt 1e-14) { throw 'Objective decomposition mismatch' }
    }
}
$replayDirectory = Join-Path $PSScriptRoot 'backtest'
$replay = @(Import-Csv (Join-Path $replayDirectory 'ledger.csv'))
$execution = Get-Content (Join-Path $replayDirectory 'execution_config.json') -Raw | ConvertFrom-Json
if ($replay.Count -ne 5 * (2 + $execution.path_count)) { throw 'Incomplete historical path ledger' }
foreach ($line in $replay) {
    $cost = $execution.fee * [double]$line.turnover
    if ([math]::Abs($cost - [double]$line.cost) -gt 1e-14 -or
        [math]::Abs([double]$line.gross - $cost - [double]$line.net) -gt 1e-14) { throw 'Bad replay accounting' }
}
Write-Host "Verified $counts numerical runs and $($replay.Count) historical ledger rows."
