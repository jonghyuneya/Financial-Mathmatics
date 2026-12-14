param([string]$Results = (Join-Path $PSScriptRoot 'results'))
$ErrorActionPreference = 'Stop'
[System.Threading.Thread]::CurrentThread.CurrentCulture = [cultureinfo]::InvariantCulture
Add-Type -AssemblyName System.Drawing,System.Windows.Forms.DataVisualization
$metrics = @(Import-Csv (Join-Path $Results 'metrics.csv'))
$figures = Join-Path $Results 'figures'
New-Item -ItemType Directory -Force $figures | Out-Null
$aggregate = foreach ($group in ($metrics | Group-Object execution_date,kappa)) {
    $rows = $group.Group
    $objectives = foreach ($row in $rows) { Import-Csv (Join-Path (Join-Path $Results $row.run) 'objective.csv') }
    $rel = $rows.relative_policy_rmse | Measure-Object -Average -Minimum -Maximum
    $logs = foreach ($row in $rows) {
        Import-Csv (Join-Path (Join-Path $Results $row.run) 'training.csv') | Select-Object -Last 1
    }
    $item = [ordered]@{execution_date=$rows[0].execution_date; kappa=[double]$rows[0].kappa;
        seeds=$rows.Count; gaussian_sd=[double]$rows[0].gaussian_sd;
        relative_policy_rmse=$rel.Average; relative_min=$rel.Minimum; relative_max=$rel.Maximum}
    foreach ($field in @('policy_rmse','policy_mae','value_rmse','value_mae','heldout_residual_rmse','heldout_residual_mean')) {
        $item[$field] = ($rows.$field | Measure-Object -Average).Average
    }
    $item['final_batch_loss'] = ($logs.loss | Measure-Object -Average).Average
    foreach ($mode in @('hjb_euler','rl_mean','rl_gaussian')) {
        $subset = @($objectives | Where-Object execution -eq $mode)
        $item["cost_$mode"] = ($subset.total_cost | Measure-Object -Average).Average
    }
    $item['continuous_hjb_cost'] = ($objectives.continuous_hjb_cost | Measure-Object -Average).Average
    $item['gaussian_regularized_reward'] = ($objectives | Where-Object execution -eq 'rl_gaussian' |
        Select-Object -ExpandProperty regularized_reward | Measure-Object -Average).Average
    [pscustomobject]$item
}
$aggregate | Export-Csv (Join-Path $Results 'aggregate.csv') -NoTypeInformation
$table = foreach ($row in $aggregate) {
    '{0} & {1:0.0} & {2:0.00} & {3:0.00} & {4:0.00} & {5:0.0}--{6:0.0} & {7:0.000} \\' -f
        $row.execution_date, (1e6*$row.kappa), $row.gaussian_sd, $row.policy_rmse, $row.policy_mae,
        (100*$row.relative_min), (100*$row.relative_max), (1e6*$row.value_rmse)
}
$table | Set-Content (Join-Path $Results 'metrics_rows.tex') -Encoding ASCII
$costTable = foreach ($row in $aggregate) {
    '{0} & {1:0.0} & {2:0.00} & {3:0.00} & {4:0.00} & {5:0.00} & {6:0.00} \\' -f
        $row.execution_date, (1e6*$row.kappa), (1e6*$row.continuous_hjb_cost), (1e6*$row.cost_hjb_euler),
        (1e6*$row.cost_rl_mean), (1e6*$row.cost_rl_gaussian), (1e6*$row.gaussian_regularized_reward)
}
$costTable | Set-Content (Join-Path $Results 'cost_rows.tex') -Encoding ASCII

function New-Plot($title, $xlabel, $ylabel) {
    $chart = New-Object System.Windows.Forms.DataVisualization.Charting.Chart
    $chart.Width = 1000
    $chart.Height = 550
    $font = New-Object Drawing.Font('Segoe UI', 11)
    $area = $chart.ChartAreas.Add('main')
    $area.AxisX.Title = $xlabel
    $area.AxisY.Title = $ylabel
    $area.AxisX.TitleFont = $area.AxisY.TitleFont = $font
    $area.AxisX.LabelStyle.Font = $area.AxisY.LabelStyle.Font = $font
    $area.AxisX.MajorGrid.LineColor = $area.AxisY.MajorGrid.LineColor = [Drawing.Color]::Gainsboro
    $area.AxisY.IsStartedFromZero = $false
    $legend = $chart.Legends.Add('legend')
    $legend.Font = $font
    $legend.Docking = 'Bottom'
    $chart.Titles.Add($title).Font = New-Object Drawing.Font('Segoe UI', 16)
    $chart
}

function Add-Line($chart, $label, $color, $x, $y) {
    $series = $chart.Series.Add($label)
    $series.ChartType = 'Line'
    $series.Color = [Drawing.Color]::FromName($color)
    $series.BorderWidth = 3
    for ($i=0; $i -lt $x.Count; $i++) { [void]$series.Points.AddXY([double]$x[$i], [double]$y[$i]) }
}

function Save-Plot($chart, $name) {
    $chart.SaveImage((Join-Path $figures "$name.png"), 'Png')
    $chart.Dispose()
}

$date = $metrics[0].execution_date
$seed = $metrics[0].seed
$selection = @($metrics | Where-Object { $_.execution_date -eq $date -and $_.seed -eq $seed })
$colors = @('SteelBlue','DarkOrange','SeaGreen')
$policy = New-Plot "Policy error on $date (seed $seed)" 'Elapsed trading sessions' 'RL mean minus HJB (shares/year)'
$density = New-Plot "Gaussian policies on $date at t = 0" 'Trading rate minus HJB rate (shares/year)' 'Density'
$density.ChartAreas[0].AxisY.Minimum = 0
$density.ChartAreas[0].AxisX.Minimum = -8
$density.ChartAreas[0].AxisX.Maximum = 8
$density.ChartAreas[0].AxisX.Interval = 2
$loss = New-Plot "Martingale loss on $date (seed $seed)" 'Episodes' 'log10(half mean squared residual)'
$value = New-Plot "Entropy-adjusted value errors on $date" 'Elapsed trading sessions' 'RL minus HJB (cost units x 10^6)'
for ($i = 0; $i -lt $selection.Count; $i++) {
    $row = $selection[$i]
    $color = $colors[$i % $colors.Count]
    $label = ('kappa = {0:g}' -f [double]$row.kappa)
    $folder = Join-Path $Results $row.run
    $grid = Import-Csv (Join-Path $folder 'grid.csv')
    $inventory = $grid[0].inventory
    $path = @($grid | Where-Object inventory -eq $inventory)
    $p = $path[0]
    $delta = [double]$p.rl_mean - [double]$p.hjb_rate
    $sd = [double]$row.gaussian_sd
    $x = @(0..320 | ForEach-Object { -8 + $_ * 0.05 })
    Add-Line $density $label $color $x @($x | ForEach-Object {
        [math]::Exp(-0.5*[math]::Pow(($_-$delta)/$sd,2)) / ($sd*[math]::Sqrt(2*[math]::PI))
    })
    $sessions = @($path | ForEach-Object { 252*[double]$_.t_years })
    Add-Line $policy $label $color $sessions @($path | ForEach-Object { [double]$_.rl_mean-[double]$_.hjb_rate })
    Add-Line $value $label $color $sessions @($path | ForEach-Object { 1e6*([double]$_.rl_adjusted_value-[double]$_.hjb_value) })
    $training = @(Import-Csv (Join-Path $folder 'training.csv'))
    Add-Line $loss $label $color $training.episodes @($training | ForEach-Object { [math]::Log10([double]$_.loss) })
}
Add-Line $density 'HJB rate' 'Gray' @(0,0) @(0,1.15)
Save-Plot $density 'policy_distribution'
Save-Plot $policy 'policy_error'
Save-Plot $loss 'training_loss'
Save-Plot $value 'value_error'
