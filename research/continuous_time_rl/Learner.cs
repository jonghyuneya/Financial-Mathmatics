using System;
using System.Globalization;
using System.IO;
using System.Linq;

namespace TreasuryRL
{
    public sealed class Experiment
    {
        public double BetaL, BetaH, Sigma, Gamma, Lambda, Eta, Kappa, Scale;
        public double ActorLR, CriticLR, TrainLow, TrainHigh;
        public int Steps, Seed, Updates, Batch, LogEvery, EvalEpisodes;
        public bool Antithetic;
        public double Horizon;
        public double[] Knots, Heldout;

        public double Center { get { return -BetaL / BetaH; } }
        public double Tau { get { return Math.Sqrt(Lambda / Gamma) / (Sigma * Math.Abs(BetaH)); } }
        public double Cost { get { return Lambda * Scale * Scale / Tau; } }
        public double Rate { get { return Scale / Tau; } }
        public double Entropy { get { return Kappa / 2 * Math.Log(Math.PI * Kappa / Lambda); } }
        public double Dt { get { return Horizon / Steps; } }
        public double H { get { return Dt / Tau; } }
        public double Sd { get { return Math.Sqrt(Kappa / (2 * Lambda)); } }
        double noise, terminal;
        int[] index;
        double[] w, taper, critic, actor;
        Random rng;

        static void Row(TextWriter output, params object[] fields)
        {
            output.WriteLine(string.Join(",", fields.Select(v => Convert.ToString(v, CultureInfo.InvariantCulture))));
        }

        double Normal()
        {
            return Math.Sqrt(-2 * Math.Log(1 - rng.NextDouble())) * Math.Cos(2 * Math.PI * rng.NextDouble());
        }

        double Interpolate(double[] coefficients, int stride, int k, int field)
        {
            int i = stride * index[k] + field;
            return coefficients[i] * (1 - w[k]) + coefficients[i + stride] * w[k];
        }

        void Deposit(double[] gradient, int stride, int k, int field, double value)
        {
            int i = stride * index[k] + field;
            gradient[i] += (1 - w[k]) * value;
            gradient[i + stride] += w[k] * value;
        }

        double Mean(int k, double y)
        {
            return Interpolate(actor, 2, k, 0) * y + Interpolate(actor, 2, k, 1);
        }

        double Terminal(double y)
        {
            double x = Center + Scale * y;
            return -terminal * x * x;
        }

        // Entropy-adjusted value in scaled units. The entropy shift is restored on output.
        double Value(int k, double y)
        {
            return Terminal(y) + taper[k] * (Interpolate(critic, 3, k, 0) * y * y
                + Interpolate(critic, 3, k, 1) * y + Interpolate(critic, 3, k, 2));
        }

        double Episode(int start, double initial, double[] y, double[] eps, double[] residual, bool reflect)
        {
            y[start] = initial;
            for (int k = start; k < Steps; ++k)
            {
                eps[k] = reflect ? -eps[k] : noise * Normal();
                double v = Mean(k, y[k]) + eps[k];
                y[k + 1] = y[k] + H * v;
                // Original reward minus q, with the deterministic entropy contribution removed.
                residual[k] = H * (-y[k] * y[k] - v * v + eps[k] * eps[k]);
            }
            double tail = Terminal(y[Steps]);
            double squares = 0;
            for (int k = Steps - 1; k >= start; --k)
            {
                tail += residual[k];
                residual[k] = tail - Value(k, y[k]);
                squares += residual[k] * residual[k];
            }
            return squares;
        }

        sealed class Adam
        {
            readonly double[] m, v;
            public Adam(int count) { m = new double[count]; v = new double[count]; }

            public void Step(double[] par, double[] gradient, int count, int update, double lr)
            {
                double correction1 = 1 - Math.Pow(0.9, update);
                double correction2 = 1 - Math.Pow(0.999, update);
                for (int j = 0; j < par.Length; ++j)
                {
                    double g = gradient[j] / count;
                    m[j] = 0.9 * m[j] + 0.1 * g;
                    v[j] = 0.999 * v[j] + 0.001 * g * g;
                    par[j] -= lr * (m[j] / correction1) / (Math.Sqrt(v[j] / correction2) + 1e-8);
                }
            }
        }

        public void Train(string folder)
        {
            noise = Sd / Rate;
            terminal = Eta / Cost;
            rng = new Random(Seed);
            double span = Horizon / Tau;
            Knots = Knots.Where(z => z < span).Concat(new[] { span }).ToArray();
            index = new int[Steps + 1];
            w = new double[Steps + 1];
            taper = new double[Steps + 1];
            for (int k = 0; k <= Steps; ++k)
            {
                double s = (Steps - k) * H;
                int i = 0;
                while (i + 2 < Knots.Length && s > Knots[i + 1]) ++i;
                index[k] = i;
                w[k] = (s - Knots[i]) / (Knots[i + 1] - Knots[i]);
                taper[k] = Math.Min(1, s);
            }
            critic = new double[3 * Knots.Length];
            actor = new double[2 * Knots.Length];
            var criticAdam = new Adam(critic.Length);
            var actorAdam = new Adam(actor.Length);
            var y = new double[Steps + 1];
            var eps = new double[Steps];
            var residual = new double[Steps];
            Directory.CreateDirectory(folder);
            using (var log = File.CreateText(Path.Combine(folder, "training.csv")))
            {
                Row(log, "update", "episodes", "sample_count", "loss", "residual_rmse",
                    "residual_mean", "actor_lr", "critic_lr");
                for (int update = 1; update <= Updates; ++update)
                {
                    var dc = new double[critic.Length];
                    var da = new double[actor.Length];
                    double squares = 0, sum = 0;
                    int count = 0;
                    int start = 0;
                    double initial = 0;
                    for (int episode = 0; episode < Batch; ++episode)
                    {
                        bool reflect = Antithetic && episode % 2 == 1;
                        if (!reflect)
                        {
                            int draw = Antithetic ? episode / 2 : episode;
                            start = draw % 4 == 0 ? 0 : rng.Next(Steps);
                            initial = TrainLow + (TrainHigh - TrainLow) * rng.NextDouble();
                        }
                        squares += Episode(start, initial, y, eps, residual, reflect);
                        count += Steps - start;
                        double prefix = 0;
                        for (int k = start; k < Steps; ++k)
                        {
                            double g = residual[k];
                            sum += g;
                            prefix += g;
                            double a = -2 * H * eps[k] * prefix;
                            double c = -taper[k] * g;
                            Deposit(da, 2, k, 0, a * y[k]);
                            Deposit(da, 2, k, 1, a);
                            Deposit(dc, 3, k, 0, c * y[k] * y[k]);
                            Deposit(dc, 3, k, 1, c * y[k]);
                            Deposit(dc, 3, k, 2, c);
                        }
                    }
                    if (double.IsNaN(squares) || double.IsInfinity(squares))
                        throw new InvalidOperationException("Nonfinite training loss at update " + update);
                    double decay = 0.12 + 0.88 * (1 + Math.Cos(Math.PI * (update - 1) / Updates)) / 2;
                    if (update == 1 || update == Updates || update % LogEvery == 0)
                        Row(log, update, update * Batch, count, Cost * Cost * squares / (2 * count),
                            Cost * Math.Sqrt(squares / count), Cost * sum / count,
                            decay * ActorLR, decay * CriticLR);
                    criticAdam.Step(critic, dc, count, update, decay * CriticLR);
                    actorAdam.Step(actor, da, count, update, decay * ActorLR);
                }
            }
            using (var weights = File.CreateText(Path.Combine(folder, "weights.csv")))
            {
                Row(weights, "remaining_scaled_time", "critic_y2", "critic_y", "critic_constant",
                    "actor_y", "actor_constant");
                for (int i = 0; i < Knots.Length; ++i)
                    Row(weights, Knots[i], critic[3*i], critic[3*i+1], critic[3*i+2], actor[2*i], actor[2*i+1]);
            }
        }

        // Same cost Riccati system as legacy run.py, in original coordinates and backward time.
        double[] Derivative(double[] z)
        {
            double risk = Gamma * Sigma * Sigma;
            return new[] { risk * BetaH * BetaH - z[0] * z[0] / Lambda,
                2 * risk * BetaL * BetaH - z[0] * z[1] / Lambda,
                risk * BetaL * BetaL - z[1] * z[1] / (4 * Lambda) };
        }

        static double[] Shift(double[] z, double[] increment, double step)
        {
            return new[] { z[0] + step * increment[0], z[1] + step * increment[1],
                z[2] + step * increment[2] };
        }

        double[][] Benchmark(int subdivisions)
        {
            var result = new double[Steps + 1][];
            result[Steps] = new[] { Eta, 0.0, 0.0 };
            double step = Dt / subdivisions;
            for (int k = Steps - 1; k >= 0; --k)
            {
                var z = (double[])result[k+1].Clone();
                for (int j = 0; j < subdivisions; ++j)
                {
                    var a = Derivative(z);
                    var b = Derivative(Shift(z, a, step/2));
                    var c = Derivative(Shift(z, b, step/2));
                    var d = Derivative(Shift(z, c, step));
                    for (int l = 0; l < 3; ++l)
                        z[l] += step * (a[l] + 2*b[l] + 2*c[l] + d[l]) / 6;
                }
                result[k] = z;
            }
            return result;
        }

        double HjbValue(double[] z, double x) { return -(z[0]*x*x + z[1]*x + z[2]); }

        public double[] Evaluate(string folder)
        {
            var benchmark = Benchmark(16);
            var check = Benchmark(8);
            if (benchmark.SelectMany(z => z).Zip(check.SelectMany(z => z),
                (a,b) => Math.Abs(a-b)).Max() > 1e-10)
                throw new InvalidOperationException("Benchmark RK4 refinement check failed");
            double p2 = 0, p1 = 0, j2 = 0, j1 = 0, hjb2 = 0, count = 0;
            using (var output = File.CreateText(Path.Combine(folder, "grid.csv")))
            {
                Row(output, "t_years", "inventory", "hjb_rate", "rl_mean", "rl_sd",
                    "hjb_value", "rl_value", "entropy_shift", "rl_adjusted_value");
                foreach (double y in Heldout)
                    for (int k = 0; k <= Steps; ++k)
                    {
                        double x = Center + Scale*y;
                        var z = benchmark[k];
                        double u = -(2*z[0]*x + z[1]) / (2*Lambda);
                        double learned = Rate * Mean(k, y);
                        double hjb = HjbValue(z, x);
                        double adjusted = Cost * Value(k, y);
                        double shift = Entropy * (Horizon - k*Dt);
                        if (k == Steps && Math.Abs(adjusted + Eta*x*x) > 1e-14)
                            throw new InvalidOperationException("Terminal condition violated");
                        Row(output, k*Dt, x, u, learned, Sd, hjb, adjusted + shift, shift, adjusted);
                        if (k == Steps) continue;
                        p2 += (learned-u)*(learned-u);
                        p1 += Math.Abs(learned-u);
                        hjb2 += u*u;
                        j2 += (adjusted-hjb)*(adjusted-hjb);
                        j1 += Math.Abs(adjusted-hjb);
                        ++count;
                    }
            }
            rng = new Random(Seed + 100000);
            double residualSquares = 0, residualSum = 0;
            var states = new double[Steps+1];
            var eps = new double[Steps];
            var residual = new double[Steps];
            using (var output = File.CreateText(Path.Combine(folder, "objective.csv")))
            {
                Row(output, "initial_inventory", "execution", "risk_cost", "trading_cost",
                    "terminal_cost", "total_cost", "regularized_reward", "continuous_hjb_cost",
                    "martingale_residual_rmse", "martingale_residual_mean");
                foreach (double y in Heldout)
                {
                    double squares = 0, sum = 0;
                    for (int j = 0; j < EvalEpisodes; ++j)
                    {
                        squares += Episode(0, y, states, eps, residual, false);
                        sum += residual.Sum();
                    }
                    residualSquares += squares;
                    residualSum += sum;
                    double rmse = Cost * Math.Sqrt(squares / (EvalEpisodes * Steps));
                    double bias = Cost * sum / (EvalEpisodes * Steps);
                    double x = Center + Scale * y;
                    double hjb = -HjbValue(benchmark[0], x);
                    foreach (string mode in new[] { "hjb_euler", "rl_mean", "rl_gaussian" })
                    {
                        double mu = y, variance = 0, risk = 0, trade = 0;
                        double v = mode == "rl_gaussian" ? noise*noise : 0;
                        for (int k = 0; k < Steps; ++k)
                        {
                            double slope = mode == "hjb_euler" ? -benchmark[k][0]*Tau/Lambda
                                : Interpolate(actor, 2, k, 0);
                            double intercept = mode == "hjb_euler" ?
                                -(2*benchmark[k][0]*Center + benchmark[k][1])/(2*Lambda*Rate)
                                : Interpolate(actor, 2, k, 1);
                            double mean = slope*mu + intercept;
                            risk += Cost * H * (mu*mu + variance);
                            trade += Cost * H * (mean*mean + slope*slope*variance + v);
                            mu += H*mean;
                            variance = (1+H*slope)*(1+H*slope)*variance + H*H*v;
                        }
                        double end = Eta * (Math.Pow(Center + Scale*mu, 2) + Scale*Scale*variance);
                        double total = risk + trade + end;
                        object regularized = mode == "rl_gaussian" ?
                            (object)(-total + Kappa * Horizon * 0.5 * Math.Log(2*Math.PI*Math.E*Sd*Sd)) : "";
                        Row(output, x, mode, risk, trade, end, total, regularized, hjb, rmse, bias);
                    }
                }
            }
            double heldoutCount = Steps * EvalEpisodes * Heldout.Length;
            return new[] { Math.Sqrt(p2/count), p1/count, Math.Sqrt(p2/hjb2), Math.Sqrt(j2/count),
                j1/count, Cost*Math.Sqrt(residualSquares/heldoutCount), Cost*residualSum/heldoutCount };
        }
    }
}
