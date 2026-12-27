module;

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <random>
#include <span>
#include <vector>

module SenMoney.forecast;

import SenMoney.expense;
import SenMoney.riskGuard;

namespace {

	constexpr double kZ80 = 1.2815515655446004;
	constexpr double kZ95 = 1.6448536269514722;

	struct DailySeries {
		std::vector<std::chrono::sys_days> days{};
		std::vector<double> totals{};
	};

	DailySeries daily_totals(std::span<const Expense> items) {
		std::map<std::chrono::sys_days, double> byDay;
		for (const auto& e : items) {
			if (!e.date.ok() || !is_expense(e)) continue;
			byDay[std::chrono::sys_days{ e.date }] += static_cast<double>(e.amountCents);
		}
		DailySeries s;
		s.days.reserve(byDay.size());
		s.totals.reserve(byDay.size());
		for (const auto& [d, v] : byDay) {
			s.days.push_back(d);
			s.totals.push_back(v);
		}
		return s;
	}

	double percentile_sorted(const std::vector<double>& sorted, double q) noexcept {
		if (sorted.empty()) return 0.0;
		if (sorted.size() == 1) return sorted.front();
		const double pos = q * static_cast<double>(sorted.size() - 1);
		const std::size_t lo = static_cast<std::size_t>(std::floor(pos));
		const std::size_t hi = std::min(sorted.size() - 1, lo + 1);
		const double frac = pos - static_cast<double>(lo);
		return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
	}

	double normal_cdf(double x) noexcept {
		return 0.5 * (1.0 + std::erf(x / std::sqrt(2.0)));
	}

} // namespace

ForecastResult forecast_daily_spend(std::span<const Expense> items, int horizonDays) {
	ForecastResult r{};
	r.horizonDays = std::max(1, horizonDays);
	const auto s = daily_totals(items);
	r.daysOfData = static_cast<int>(s.totals.size());
	if (s.totals.size() < 30) return r;

	// Holt linear trend
	const double alpha = 0.5;
	const double beta = 0.1;
	double level = s.totals.front();
	double trend = 0.0;
	bool havePrev = false;
	double prevLevel = level;

	std::vector<double> errors;
	errors.reserve(s.totals.size());
	for (std::size_t i = 0; i < s.totals.size(); ++i) {
		const double y = s.totals[i];
		const double pred = havePrev ? (prevLevel + trend) : level;
		if (havePrev) errors.push_back(y - pred);
		const double newLevel = alpha * y + (1.0 - alpha) * (level + trend);
		const double newTrend = beta * (newLevel - level) + (1.0 - beta) * trend;
		prevLevel = level;
		level = newLevel;
		trend = newTrend;
		havePrev = true;
	}

	const double h = static_cast<double>(r.horizonDays);
	const double point = level + h * trend;
	r.pointCents = std::max(0.0, point);

	double meanErr = 0.0;
	for (double e : errors) meanErr += e;
	meanErr /= static_cast<double>(std::max<std::size_t>(1, errors.size()));
	double var = 0.0;
	for (double e : errors) {
		const double d = e - meanErr;
		var += d * d;
	}
	var /= static_cast<double>(std::max<std::size_t>(1, errors.size() - 1));
	r.rmseCents = std::sqrt(var);

	// Simple expanding CI: sigma * sqrt(h) scaled per horizon step
	const double sigma = r.rmseCents;
	r.lo80Cents = std::max(0.0, point - kZ80 * sigma * std::sqrt(h));
	r.hi80Cents = std::max(0.0, point + kZ80 * sigma * std::sqrt(h));
	r.lo95Cents = std::max(0.0, point - kZ95 * sigma * std::sqrt(h));
	r.hi95Cents = std::max(0.0, point + kZ95 * sigma * std::sqrt(h));
	r.sufficientData = true;
	return r;
}

SeasonalIndices compute_seasonal_indices(std::span<const Expense> items) {
	SeasonalIndices s{};
	double dowSum[7]{};
	std::size_t dowCnt[7]{};
	double domSum[31]{};
	std::size_t domCnt[31]{};
	double total = 0.0;
	std::size_t n = 0;

	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const std::chrono::sys_days sd{ e.date };
		// 1970-01-01 was Thursday; index 0 = Sunday
		const long long dcount = sd.time_since_epoch().count();
		const int di = static_cast<int>(((dcount % 7) + 7 + 4) % 7);
		const int dom = static_cast<int>(static_cast<unsigned>(e.date.day())) - 1;
		const double v = static_cast<double>(e.amountCents);
		dowSum[di] += v; dowCnt[di] += 1;
		if (dom >= 0 && dom < 31) { domSum[dom] += v; domCnt[dom] += 1; }
		total += v;
		++n;
	}
	if (n < 20) return s;

	s.grandMeanCents = total / static_cast<double>(n);
	if (s.grandMeanCents <= 0.0) return s;
	for (int i = 0; i < 7; ++i) {
		s.dowFactor[i] = (dowCnt[i] > 0) ? ((dowSum[i] / static_cast<double>(dowCnt[i])) / s.grandMeanCents) : 1.0;
	}
	for (int i = 0; i < 31; ++i) {
		s.domFactor[i] = (domCnt[i] > 0) ? ((domSum[i] / static_cast<double>(domCnt[i])) / s.grandMeanCents) : 1.0;
	}
	s.sufficient = true;
	return s;
}

TTestResult welch_t_test(std::span<const double> a, std::span<const double> b) {
	TTestResult r{};
	if (a.size() < 2 || b.size() < 2) return r;

	auto mean_var = [](std::span<const double> v, double& mean, double& var) {
		mean = 0.0;
		for (double x : v) mean += x;
		mean /= static_cast<double>(v.size());
		var = 0.0;
		for (double x : v) {
			const double d = x - mean;
			var += d * d;
		}
		var /= static_cast<double>(v.size() - 1);
	};

	double m1, v1, m2, v2;
	mean_var(a, m1, v1);
	mean_var(b, m2, v2);
	const double n1 = static_cast<double>(a.size());
	const double n2 = static_cast<double>(b.size());
	const double se2 = v1 / n1 + v2 / n2;
	if (se2 <= 0.0) return r;

	r.t = (m1 - m2) / std::sqrt(se2);
	const double s1 = v1 / n1, s2 = v2 / n2;
	const double num = (s1 + s2) * (s1 + s2);
	const double den = (s1 * s1) / (n1 - 1.0) + (s2 * s2) / (n2 - 1.0);
	r.df = (den > 0.0) ? (num / den) : 1.0;
	r.pValue = 2.0 * (1.0 - normal_cdf(std::abs(r.t)));
	return r;
}

BootstrapCI bootstrap_mean_ci(
	std::span<const double> vals,
	double level,
	std::size_t iters,
	std::uint64_t seed) {
	BootstrapCI r{};
	if (vals.empty()) return r;

	double sum = 0.0;
	for (double v : vals) sum += v;
	r.mean = sum / static_cast<double>(vals.size());

	const std::size_t nIter = std::max<std::size_t>(200, iters);
	std::mt19937_64 rng(seed);
	std::uniform_int_distribution<std::size_t> dist(0, vals.size() - 1);
	std::vector<double> means;
	means.reserve(nIter);
	for (std::size_t it = 0; it < nIter; ++it) {
		double s = 0.0;
		for (std::size_t k = 0; k < vals.size(); ++k) s += vals[dist(rng)];
		means.push_back(s / static_cast<double>(vals.size()));
	}
	std::sort(means.begin(), means.end());
	const double tail = (1.0 - level) / 2.0;
	r.lo = percentile_sorted(means, tail);
	r.hi = percentile_sorted(means, 1.0 - tail);
	return r;
}

BootstrapCI bootstrap_savings_rate_ci(
	std::span<const Expense> items,
	double level,
	std::size_t iters,
	std::uint64_t seed) {
	BootstrapCI r{};
	std::vector<double> expV, incV;
	for (const auto& e : items) {
		if (!e.date.ok()) continue;
		const double v = static_cast<double>(e.amountCents);
		if (is_income(e)) incV.push_back(v);
		else if (is_expense(e)) expV.push_back(v);
	}
	if (expV.empty() || incV.empty()) return r;

	const std::size_t nIter = std::max<std::size_t>(200, iters);
	std::mt19937_64 rng(seed);
	std::uniform_int_distribution<std::size_t> dExp(0, expV.size() - 1);
	std::uniform_int_distribution<std::size_t> dInc(0, incV.size() - 1);
	std::vector<double> rates;
	rates.reserve(nIter);

	for (std::size_t it = 0; it < nIter; ++it) {
		double eSum = 0.0, iSum = 0.0;
		for (std::size_t k = 0; k < expV.size(); ++k) eSum += expV[dExp(rng)];
		for (std::size_t k = 0; k < incV.size(); ++k) iSum += incV[dInc(rng)];
		if (iSum <= 0.0) continue;
		rates.push_back((iSum - eSum) / iSum);
	}
	if (rates.empty()) return r;
	double sum = 0.0;
	for (double v : rates) sum += v;
	r.mean = sum / static_cast<double>(rates.size());
	std::sort(rates.begin(), rates.end());
	const double tail = (1.0 - level) / 2.0;
	r.lo = percentile_sorted(rates, tail);
	r.hi = percentile_sorted(rates, 1.0 - tail);
	return r;
}

TailRiskCf compute_tail_risk_cf(std::span<const Expense> items) {
	TailRiskCf r{};
	const auto s = daily_totals(items);
	const std::size_t n = s.totals.size();
	if (n < 10) return r;

	double mean = 0.0;
	for (double v : s.totals) mean += v;
	mean /= static_cast<double>(n);

	double m2 = 0.0, m3 = 0.0, m4 = 0.0;
	for (double v : s.totals) {
		const double d = v - mean;
		const double d2 = d * d;
		m2 += d2;
		m3 += d2 * d;
		m4 += d2 * d2;
	}
	m2 /= static_cast<double>(n);
	m3 /= static_cast<double>(n);
	m4 /= static_cast<double>(n);
	if (m2 <= 0.0) return r;

	const double sd = std::sqrt(m2);
	const double skew = m3 / std::pow(m2, 1.5);
	const double exKurt = (m4 / (m2 * m2)) - 3.0;

	auto cf_quantile = [&](double z) {
		const double w = z
			+ (z * z - 1.0) * skew / 6.0
			+ (z * z * z - 3.0 * z) * exKurt / 24.0
			- (2.0 * z * z * z - 5.0 * z) * skew * skew / 36.0;
		return mean + sd * w;
	};

	r.var95Cf = std::max(0.0, cf_quantile(kZ95));
	r.var99Cf = std::max(0.0, cf_quantile(2.3263478740408408));
	return r;
}

namespace {

	// Holt linear smoothing -> (level, trend, sigma residual)
	struct HoltFit {
		double level{};
		double trend{};
		double sigma{};
		bool ok{};
	};

	HoltFit holt_fit(const std::vector<double>& y, double alpha = 0.5, double beta = 0.1) {
		HoltFit f{};
		if (y.size() < 3) return f;
		double level = y.front();
		double trend = 0.0;
		bool havePrev = false;
		double prevLevel = level;
		std::vector<double> errors;
		errors.reserve(y.size());
		for (std::size_t i = 0; i < y.size(); ++i) {
			const double v = y[i];
			const double pred = havePrev ? (prevLevel + trend) : level;
			if (havePrev) errors.push_back(v - pred);
			const double newLevel = alpha * v + (1.0 - alpha) * (level + trend);
			const double newTrend = beta * (newLevel - level) + (1.0 - beta) * trend;
			prevLevel = level;
			level = newLevel;
			trend = newTrend;
			havePrev = true;
		}
		double meanErr = 0.0;
		for (double e : errors) meanErr += e;
		meanErr /= static_cast<double>(std::max<std::size_t>(1, errors.size()));
		double var = 0.0;
		for (double e : errors) {
			const double d = e - meanErr;
			var += d * d;
		}
		var /= static_cast<double>(std::max<std::size_t>(1, errors.size() - 1));
		f.level = level;
		f.trend = trend;
		f.sigma = std::sqrt(var);
		f.ok = true;
		return f;
	}

} // namespace

std::vector<MonthlyCashFlow> forecast_cashflow_monthly(
	std::span<const Expense> items,
	int horizonMonths) {
	std::vector<MonthlyCashFlow> out;
	const int H = std::max(1, horizonMonths);

	// agregasi per bulan kalender, hanya rentang bulan yang punya data
	std::map<int, std::pair<double, double>> monthly; // key -> (income, expense)
	int minKey = 0, maxKey = 0;
	bool have = false;
	for (const auto& e : items) {
		if (!e.date.ok()) continue;
		const int key = static_cast<int>(e.date.year()) * 12 + static_cast<unsigned>(e.date.month()) - 1;
		auto& slot = monthly[key];
		if (is_income(e)) slot.first += static_cast<double>(e.amountCents);
		else if (is_expense(e)) slot.second += static_cast<double>(e.amountCents);
		if (!have || key < minKey) minKey = key;
		if (!have || key > maxKey) maxKey = key;
		have = true;
	}
	if (!have) return out;

	// deret kontinu minKey..maxKey (bulan kosong = 0)
	std::vector<double> incSeries, expSeries;
	for (int k = minKey; k <= maxKey; ++k) {
		const auto it = monthly.find(k);
		incSeries.push_back(it == monthly.end() ? 0.0 : it->second.first);
		expSeries.push_back(it == monthly.end() ? 0.0 : it->second.second);
	}
	// Holt butuh >=3 titik; di bawah itu fallback proyeksi flat = rata-rata
	// seri (level), trend 0, sigma = deviasi seri — tetap menghasilkan
	// tabel forecast daripada kosong untuk user dengan histori pendek.
	auto naive_fit = [](const std::vector<double>& y) {
		HoltFit f{};
		f.ok = true;
		double s = 0.0;
		for (double v : y) s += v;
		f.level = s / static_cast<double>(y.size());
		if (y.size() > 1) {
			double var = 0.0;
			for (double v : y) {
				const double d = v - f.level;
				var += d * d;
			}
			f.sigma = std::sqrt(var / static_cast<double>(y.size() - 1));
		}
		return f;
	};

	HoltFit inc{}, exp{};
	if (incSeries.size() >= 3) {
		inc = holt_fit(incSeries);
		exp = holt_fit(expSeries);
	}
	if (!inc.ok) inc = naive_fit(incSeries);
	if (!exp.ok) exp = naive_fit(expSeries);

	out.reserve(static_cast<std::size_t>(H));
	for (int h = 1; h <= H; ++h) {
		const int key = maxKey + h;
		const int ny = key / 12;
		const unsigned nm = static_cast<unsigned>(key % 12 + 1);
		const double incPt = std::max(0.0, inc.level + h * inc.trend);
		const double expPt = std::max(0.0, exp.level + h * exp.trend);
		const double half = kZ80 * std::sqrt(static_cast<double>(h));
		MonthlyCashFlow m{};
		m.year = ny;
		m.month = nm;
		m.incomeCents = incPt;
		m.incomeLo80 = std::max(0.0, incPt - half * inc.sigma);
		m.incomeHi80 = incPt + half * inc.sigma;
		m.expenseCents = expPt;
		m.expenseLo80 = std::max(0.0, expPt - half * exp.sigma);
		m.expenseHi80 = expPt + half * exp.sigma;
		m.netCents = incPt - expPt;
		out.push_back(m);
	}
	return out;
}

MonteCarloRunway simulate_runway_block_bootstrap(
	std::span<const Expense> items,
	std::int64_t cashBufferCents,
	std::size_t paths,
	std::uint64_t seed,
	std::size_t blockSize,
	double stressFactor) {
	MonteCarloRunway r{};
	const auto s = daily_totals(items);
	if (s.totals.empty()) return r;

	const std::size_t L = std::max<std::size_t>(1, blockSize);
	const std::size_t nPaths = std::max<std::size_t>(100, paths);
	std::mt19937_64 rng(seed);
	std::uniform_int_distribution<std::size_t> startDist(0, s.totals.size() - 1);

	const double sf = (stressFactor > 0.0 && std::isfinite(stressFactor)) ? stressFactor : 1.0;
	const double buffer = static_cast<double>(std::max<std::int64_t>(0, cashBufferCents));
	std::vector<double> horizons;
	horizons.reserve(nPaths);
	std::size_t breaches30 = 0;

	for (std::size_t p = 0; p < nPaths; ++p) {
		double rem = buffer;
		double days = 0.0;
		while (rem > 0.0 && days < 365.0) {
			std::size_t pos = startDist(rng);
			for (std::size_t b = 0; b < L && days < 365.0; ++b, ++pos) {
				if (pos >= s.totals.size()) break;
				const double burn = std::max(1.0, s.totals[pos] * sf);
				rem -= burn;
				days += 1.0;
				if (rem <= 0.0) break;
			}
		}
		if (days <= 30.0) breaches30 += 1;
		horizons.push_back(days);
	}

	std::sort(horizons.begin(), horizons.end());
	r.paths = nPaths;
	r.p10Days = percentile_sorted(horizons, 0.10);
	r.p50Days = percentile_sorted(horizons, 0.50);
	r.p90Days = percentile_sorted(horizons, 0.90);
	r.breachProbPct = static_cast<double>(breaches30) / static_cast<double>(nPaths) * 100.0;
	return r;
}
