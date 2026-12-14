param(
    [string]$Config = (Join-Path $PSScriptRoot 'config.json'),
    [string]$Output = (Join-Path $PSScriptRoot 'results')
)
$ErrorActionPreference = 'Stop'
[System.Threading.Thread]::CurrentThread.CurrentCulture = [cultureinfo]::InvariantCulture
$cfg = Get-Content -LiteralPath $Config -Raw | ConvertFrom-Json
$legacy = Join-Path (Split-Path $PSScriptRoot) 'treasury_etf_hedging/results'
$daily = @(Import-Csv (Join-Path $legacy 'daily.csv') | Where-Object strategy -eq 'HJB 5d')
$objective = Import-Csv (Join-Path $legacy 'objective_comparison.csv') | Where-Object strategy -eq 'Original HJB'
$summary = Import-Csv (Join-Path $legacy 'summary.csv') | Where-Object strategy -eq 'HJB 5d'
$curves = @{}
Import-Csv (Join-Path $legacy 'curve_diagnostics.csv') | ForEach-Object { $curves[$_.date] = $_ }
$market = @{}
Get-Content (Join-Path $legacy 'market.csv') | Select-Object -Skip 2 | ForEach-Object {
    $columns = $_.Split(',')
    $market[$columns[0]] = [double[]]@($columns[3], $columns[9])
}
$reference = $market[$daily[0].signal_date][0]
$lambda = [double]$summary.lambda
$gamma = [double]$objective.gamma
$initialHedgeLoading = -$market[$daily[0].signal_date][1] * [double]$curves[$daily[0].treasury_date].TLT_hw / $reference
$expectedLambda = [math]::Pow([double]$daily[0].sigma * $initialHedgeLoading * 5 / 252, 2)
if ([math]::Abs($lambda - $expectedLambda) -gt 1e-15) { throw 'Legacy lambda mismatch' }

Add-Type -Path (Join-Path $PSScriptRoot 'Learner.cs')
New-Item -ItemType Directory -Force $Output | Out-Null
$cfg | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $Output 'config_used.json') -Encoding UTF8
Get-ChildItem $legacy -File | Where-Object Name -in @(
    'market.csv', 'daily.csv', 'summary.csv', 'curve_diagnostics.csv', 'objective_comparison.csv'
) | Get-FileHash | Select-Object @{n='file';e={Split-Path $_.Path -Leaf}}, Hash |
    Export-Csv (Join-Path $Output 'source_hashes.csv') -NoTypeInformation
$cases = foreach ($date in $cfg.execution_dates) {
    $row = $daily | Where-Object execution_date -eq $date
    if (@($row).Count -ne 1) { throw "Expected one legacy execution row for $date" }
    $prices = $market[$row.signal_date]
    $curve = $curves[$row.treasury_date]
    $betaL = -$prices[0] * [double]$curve.IEF_hw / $reference
    $betaH = -$prices[1] * [double]$curve.TLT_hw / $reference
    $remaining = @($daily | Where-Object execution_date -ge $date).Count
    $days = [math]::Min(63, $remaining)
    $eta = if ($days -eq $remaining) { [math]::Sqrt($lambda) * [double]$row.sigma * [math]::Abs($betaH) } else { 0.0 }
    if ($remaining -eq 1 -and [math]::Abs($eta - [double]$objective.eta) -gt 1e-15) { throw 'Legacy eta mismatch' }
    [pscustomobject]@{execution_date=$date; signal_date=$row.signal_date; treasury_date=$row.treasury_date;
        beta_l=$betaL; beta_h=$betaH; sigma=[double]$row.sigma; gamma=$gamma; lambda=$lambda; eta=$eta;
        horizon_sessions=$days; reference_ief_close=$reference;
        dt_years=1.0/(252*$cfg.substeps_per_session); hw_mean_reversion=0.05}
}
$cases | Export-Csv (Join-Path $Output 'parameters.csv') -NoTypeInformation
$metricsPath = Join-Path $Output 'metrics.csv'
$append = $false
foreach ($case in $cases) {
    foreach ($kappa in $cfg.kappas) {
        foreach ($seed in $cfg.seeds) {
            $experiment = New-Object TreasuryRL.Experiment
            $experiment.BetaL = $case.beta_l
            $experiment.BetaH = $case.beta_h
            $experiment.Sigma = $case.sigma
            $experiment.Gamma = $gamma
            $experiment.Lambda = $lambda
            $experiment.Eta = $case.eta
            $experiment.Horizon = $case.horizon_sessions / 252.0
            $experiment.Steps = $case.horizon_sessions * $cfg.substeps_per_session
            $experiment.Kappa = $kappa
            $experiment.Seed = $seed
            $experiment.Scale = $cfg.inventory_scale
            $experiment.TrainLow, $experiment.TrainHigh = $cfg.train_centered_inventory_bounds
            $experiment.Knots = [double[]]$cfg.remaining_time_knots
            $experiment.Heldout = [double[]]$cfg.heldout_centered_inventory
            $experiment.Updates = $cfg.updates
            $experiment.Batch = $cfg.batch_episodes
            $experiment.LogEvery = $cfg.log_every
            $experiment.EvalEpisodes = $cfg.evaluation_episodes_per_inventory
            $experiment.ActorLR = $cfg.actor_lr
            $experiment.Antithetic = [bool]$cfg.antithetic
            $experiment.CriticLR = $cfg.critic_lr
            $key = "$($case.execution_date)_k$kappa`_s$seed"
            $folder = Join-Path $Output $key
            Write-Host "Running $key"
            $experiment.Train($folder)
            $scores = $experiment.Evaluate($folder)
            [pscustomobject]@{run=$key; execution_date=$case.execution_date; kappa=$kappa; seed=$seed;
                policy_rmse=$scores[0]; policy_mae=$scores[1]; relative_policy_rmse=$scores[2];
                value_rmse=$scores[3]; value_mae=$scores[4]; heldout_residual_rmse=$scores[5];
                heldout_residual_mean=$scores[6]; gaussian_sd=$experiment.Sd; scale_tau=$experiment.Tau;
                scale_cost=$experiment.Cost; center_inventory=$experiment.Center} |
                Export-Csv $metricsPath -NoTypeInformation -Append:$append
            $append = $true
            Write-Host ('  policy relative RMSE {0:P2}, value RMSE {1:E2}' -f $scores[2], $scores[3])
        }
    }
}
