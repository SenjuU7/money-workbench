module;

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <vector>

module SenMoney.analytics;

import SenMoney.expense;

namespace {

	constexpr std::size_t kCategoryCount = 7;

	double compute_ema_alpha(std::size_t period) noexcept {
		return 2.0 / (static_cast<double>(period) + 1.0);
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

	int days_in_month_gregorian(int year, unsigned month) noexcept {
		const std::chrono::year_month_day_last ymdl{
			std::chrono::year{ year },
			std::chrono::month_day_last{ std::chrono::month{ month } }
		};
		const std::chrono::year_month_day ymd{ ymdl };
		return static_cast<int>(static_cast<unsigned>(ymd.day()));
	}

	double sample_stddev(std::span<const double> vals) noexcept {
		if (vals.size() < 2) return 0.0;
		double sum = 0.0;
		for (double v : vals) sum += v;
		const double mean = sum / static_cast<double>(vals.size());
		double sq = 0.0;
		for (double v : vals) {
			const double d = v - mean;
			sq += d * d;
		}
		return std::sqrt(sq / static_cast<double>(vals.size() - 1));
	}

} // namespace

std::vector<DayBucket> group_by_day(std::span<const Expense> items) {
	std::map<std::chrono::sys_days, DayBucket> map;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const auto sd = std::chrono::sys_days{ e.date };
		auto& b = map[sd];
		b.date = e.date;
		b.totalCents += e.amountCents;
		b.count += 1;
	}
	std::vector<DayBucket> out;
	out.reserve(map.size());
	for (const auto& [_, b] : map) out.push_back(b);
	return out;
}

std::vector<MonthBucket> group_by_month(std::span<const Expense> items) {
	std::map<int, MonthBucket> map;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const int y = static_cast<int>(e.date.year());
		const unsigned m = static_cast<unsigned>(e.date.month());
		const int key = y * 100 + static_cast<int>(m);
		auto& b = map[key];
		b.year = y;
		b.month = m;
		b.totalCents += e.amountCents;
		b.count += 1;
	}
	std::vector<MonthBucket> out;
	out.reserve(map.size());
	for (const auto& [_, b] : map) out.push_back(b);
	return out;
}

std::vector<EmaPoint> compute_daily_ema(std::span<const Expense> items) {
	const auto days = group_by_day(items);
	std::vector<EmaPoint> out;
	out.reserve(days.size());

	const double alpha10 = compute_ema_alpha(10);
	const double alpha20 = compute_ema_alpha(20);
	double ema10 = 0.0;
	double ema20 = 0.0;
	bool init = false;

	for (const auto& d : days) {
		const double actual = static_cast<double>(d.totalCents);
		if (!init) {
			ema10 = actual;
			ema20 = actual;
			init = true;
		}
		else {
			ema10 = alpha10 * actual + (1.0 - alpha10) * ema10;
			ema20 = alpha20 * actual + (1.0 - alpha20) * ema20;
		}
		out.push_back(EmaPoint{ d.date, actual, ema10, ema20 });
	}
	return out;
}

std::vector<CategoryMetric> compute_category_metrics(std::span<const Expense> items) {
	std::vector<std::vector<double>> buckets(kCategoryCount);
	std::vector<CategoryMetric> metrics(kCategoryCount);
	for (std::size_t i = 0; i < kCategoryCount; ++i) {
		metrics[i].ec = static_cast<ExpenseCategory>(i);
	}

	double totalAbs = 0.0;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		const std::size_t idx = static_cast<std::size_t>(e.ec);
		if (idx >= kCategoryCount) continue;
		auto& m = metrics[idx];
		if (m.count == 0) {
			m.minCents = e.amountCents;
			m.maxCents = e.amountCents;
		}
		else {
			m.minCents = std::min(m.minCents, e.amountCents);
			m.maxCents = std::max(m.maxCents, e.amountCents);
		}
		m.count += 1;
		m.sumCents += e.amountCents;
		buckets[idx].push_back(static_cast<double>(e.amountCents));
		totalAbs += std::abs(static_cast<double>(e.amountCents));
	}

	for (std::size_t i = 0; i < kCategoryCount; ++i) {
		auto& m = metrics[i];
		const auto& vals = buckets[i];
		if (vals.empty()) continue;

		double sum = 0.0;
		for (double v : vals) sum += v;
		m.meanCents = sum / static_cast<double>(vals.size());
		m.stdDevCents = sample_stddev(vals);
		m.cvPct = (std::abs(m.meanCents) > 0.0) ? (m.stdDevCents / std::abs(m.meanCents) * 100.0) : 0.0;

		if (vals.size() >= 3 && m.stdDevCents > 0.0) {
			double m3 = 0.0;
			for (double v : vals) {
				const double z = (v - m.meanCents) / m.stdDevCents;
				m3 += z * z * z;
			}
			const double n = static_cast<double>(vals.size());
			m.skewness = (n / ((n - 1.0) * (n - 2.0))) * m3;
		}
	}

	std::sort(metrics.begin(), metrics.end(), [](const CategoryMetric& a, const CategoryMetric& b) {
		return std::abs(static_cast<double>(a.sumCents)) > std::abs(static_cast<double>(b.sumCents));
		});

	double cum = 0.0;
	for (auto& m : metrics) {
		const double absVal = std::abs(static_cast<double>(m.sumCents));
		m.sharePct = (totalAbs > 0.0) ? (absVal / totalAbs * 100.0) : 0.0;
		cum += m.sharePct;
		m.cumulativePct = std::min(100.0, cum);
	}
	return metrics;
}

DistributionStats compute_distribution_stats(std::span<const Expense> items) {
	DistributionStats stats{};
	if (items.empty()) return stats;

	std::vector<double> vals;
	vals.reserve(items.size());
	double sum = 0.0;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		const double v = static_cast<double>(e.amountCents);
		vals.push_back(v);
		sum += v;
	}

	stats.count = vals.size();
	stats.meanCents = sum / static_cast<double>(stats.count);
	stats.stdDevCents = sample_stddev(vals);

	std::sort(vals.begin(), vals.end());
	stats.q1Cents = percentile_sorted(vals, 0.25);
	stats.medianCents = percentile_sorted(vals, 0.5);
	stats.q3Cents = percentile_sorted(vals, 0.75);
	stats.iqrCents = stats.q3Cents - stats.q1Cents;
	return stats;
}

std::vector<OutlierEntry> detect_outliers(
	std::span<const Expense> items,
	AnomalyMode mode,
	double threshold) {
	std::vector<OutlierEntry> out;

	const auto stats = compute_distribution_stats(items);
	if (stats.count < 3) return out;

	if (mode == AnomalyMode::IqrFence) {
		if (stats.iqrCents <= 0.0) return out;
		const double low = stats.q1Cents - 1.5 * stats.iqrCents;
		const double high = stats.q3Cents + 1.5 * stats.iqrCents;
		for (std::size_t i = 0; i < items.size(); ++i) {
			if (!is_expense(items[i])) continue;
			const double v = static_cast<double>(items[i].amountCents);
			if (v < low || v > high) {
				const double ratio = (v > high) ? ((v - high) / stats.iqrCents + threshold)
					: -((low - v) / stats.iqrCents + threshold);
				out.push_back(OutlierEntry{ i, items[i], ratio });
			}
		}
	}
	else if (mode == AnomalyMode::ModifiedZ) {
		std::vector<double> absDevs;
		absDevs.reserve(items.size());
		for (const auto& e : items) {
			if (!is_expense(e)) continue;
			absDevs.push_back(std::abs(static_cast<double>(e.amountCents) - stats.medianCents));
		}
		std::sort(absDevs.begin(), absDevs.end());
		const double mad = percentile_sorted(absDevs, 0.5);
		if (mad <= 0.0) return out;
		for (std::size_t i = 0; i < items.size(); ++i) {
			if (!is_expense(items[i])) continue;
			const double mz = 0.6745 * (static_cast<double>(items[i].amountCents) - stats.medianCents) / mad;
			if (std::abs(mz) >= threshold) {
				out.push_back(OutlierEntry{ i, items[i], mz });
			}
		}
	}
	else {
		if (stats.stdDevCents <= 0.0) return out;
		for (std::size_t i = 0; i < items.size(); ++i) {
			if (!is_expense(items[i])) continue;
			const double z = (static_cast<double>(items[i].amountCents) - stats.meanCents) / stats.stdDevCents;
			if (std::abs(z) >= threshold) {
				out.push_back(OutlierEntry{ i, items[i], z });
			}
		}
	}

	std::sort(out.begin(), out.end(), [](const OutlierEntry& a, const OutlierEntry& b) {
		return std::abs(a.score) > std::abs(b.score);
		});
	return out;
}

MomComparison compute_mom_comparison(std::span<const Expense> items, int year, unsigned month) {
	const auto months = group_by_month(items);
	MomComparison cmp{};

	int prevY = year;
	unsigned prevM = (month > 1) ? (month - 1) : 12;
	if (month == 1) prevY -= 1;

	for (const auto& m : months) {
		if (m.year == year && m.month == month) {
			cmp.hasCurrent = true;
			cmp.currentCents = m.totalCents;
		}
		else if (m.year == prevY && m.month == prevM) {
			cmp.hasPrevious = true;
			cmp.previousCents = m.totalCents;
		}
	}

	cmp.deltaCents = cmp.currentCents - cmp.previousCents;
	if (cmp.hasPrevious && cmp.previousCents != 0) {
		cmp.deltaPct = static_cast<double>(cmp.deltaCents) /
			std::abs(static_cast<double>(cmp.previousCents)) * 100.0;
	}
	return cmp;
}

WeekdayWeekendSplit compute_weekday_weekend_split(std::span<const Expense> items) {
	WeekdayWeekendSplit s{};
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const std::chrono::weekday wd{ std::chrono::sys_days{ e.date } };
		const bool isWeekend = (wd == std::chrono::Saturday || wd == std::chrono::Sunday);
		if (isWeekend) {
			s.weekendCents += e.amountCents;
			s.weekendCount += 1;
		}
		else {
			s.weekdayCents += e.amountCents;
			s.weekdayCount += 1;
		}
	}
	s.weekdayAvgCents = (s.weekdayCount > 0) ? (static_cast<double>(s.weekdayCents) / static_cast<double>(s.weekdayCount)) : 0.0;
	s.weekendAvgCents = (s.weekendCount > 0) ? (static_cast<double>(s.weekendCents) / static_cast<double>(s.weekendCount)) : 0.0;
	return s;
}

BurnRateSummary compute_burn_rate(
	std::span<const Expense> items,
	int year,
	unsigned month,
	std::int64_t budgetCents) {
	BurnRateSummary br{};
	br.budgetCents = budgetCents;
	br.daysInMonth = days_in_month_gregorian(year, month);

	int maxDay = 0;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		if (static_cast<int>(e.date.year()) == year && static_cast<unsigned>(e.date.month()) == month) {
			br.actualCents += e.amountCents;
			const int d = static_cast<int>(static_cast<unsigned>(e.date.day()));
			maxDay = std::max(maxDay, d);
		}
	}

	br.elapsedDays = std::max(1, maxDay);
	br.dailyBurnCents = static_cast<double>(br.actualCents) / static_cast<double>(br.elapsedDays);
	br.projectedMonthCents = br.dailyBurnCents * static_cast<double>(br.daysInMonth);
	br.remainingCents = br.budgetCents - br.actualCents;
	return br;
}

PacingSummary compute_pacing_summary(const BurnRateSummary& br) {
	PacingSummary p{};
	const double denomDays = (br.daysInMonth > 0) ? static_cast<double>(br.daysInMonth) : 30.0;
	p.expectedBudgetSharePct = (static_cast<double>(br.elapsedDays) / denomDays) * 100.0;
	p.actualBudgetSharePct = (br.budgetCents > 0)
		? (static_cast<double>(br.actualCents) / static_cast<double>(br.budgetCents) * 100.0)
		: 0.0;
	p.spi = (p.actualBudgetSharePct > 0.0) ? (p.expectedBudgetSharePct / p.actualBudgetSharePct) : 1.0;
	p.regimeShift = p.spi < 0.85;
	return p;
}

RollingDriftSummary compute_rolling_drift(std::span<const Expense> items) {
	const auto days = group_by_day(items);
	RollingDriftSummary r{};
	if (days.empty()) return r;

	const double a7 = compute_ema_alpha(7);
	const double a30 = compute_ema_alpha(30);
	r.ema7 = static_cast<double>(days.front().totalCents);
	r.ema30 = r.ema7;

	std::vector<double> series;
	series.reserve(days.size());
	for (const auto& d : days) {
		const double v = static_cast<double>(d.totalCents);
		series.push_back(v);
		r.ema7 = a7 * v + (1.0 - a7) * r.ema7;
		r.ema30 = a30 * v + (1.0 - a30) * r.ema30;
	}

	const std::size_t n = series.size();
	const std::span<const double> w7(series.data() + (n > 7 ? n - 7 : 0), std::min<std::size_t>(7, n));
	const std::span<const double> w30(series.data() + (n > 30 ? n - 30 : 0), std::min<std::size_t>(30, n));
	r.vol7Cents = sample_stddev(w7);
	r.vol30Cents = sample_stddev(w30);
	r.volRatio = (r.vol30Cents > 0.0) ? (r.vol7Cents / r.vol30Cents) : 1.0;
	r.regimeShift = (r.volRatio > 1.45) || (r.ema30 > 0.0 && r.ema7 > r.ema30 * 1.35);
	return r;
}

DowEffectSummary compute_dow_effect(std::span<const Expense> items) {
	std::vector<double> wdVals;
	std::vector<double> weVals;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const std::chrono::weekday wd{ std::chrono::sys_days{ e.date } };
		const double v = static_cast<double>(e.amountCents);
		if (wd == std::chrono::Saturday || wd == std::chrono::Sunday) weVals.push_back(v);
		else wdVals.push_back(v);
	}

	DowEffectSummary d{};
	if (!wdVals.empty()) {
		double s = 0.0; for (double v : wdVals) s += v;
		d.weekdayMeanCents = s / static_cast<double>(wdVals.size());
	}
	if (!weVals.empty()) {
		double s = 0.0; for (double v : weVals) s += v;
		d.weekendMeanCents = s / static_cast<double>(weVals.size());
	}
	d.diffCents = d.weekendMeanCents - d.weekdayMeanCents;

	if (wdVals.size() >= 2 && weVals.size() >= 2) {
		const double s1 = sample_stddev(wdVals);
		const double s2 = sample_stddev(weVals);
		const double n1 = static_cast<double>(wdVals.size());
		const double n2 = static_cast<double>(weVals.size());
		const double pooled = std::sqrt(((n1 - 1.0) * s1 * s1 + (n2 - 1.0) * s2 * s2) / (n1 + n2 - 2.0));
		if (pooled > 0.0) {
			d.cohensD = d.diffCents / pooled;
			d.significantShift = std::abs(d.cohensD) >= 0.5;
		}

		// Welch t-test for significance
		const double se2 = (s1 * s1) / n1 + (s2 * s2) / n2;
		if (se2 > 0.0) {
			d.tStat = d.diffCents / std::sqrt(se2);
			d.pValue = std::erfc(std::abs(d.tStat) / std::sqrt(2.0)); // two-sided normal approx
		}
	}
	return d;
}

double compute_hhi_concentration(std::span<const CategoryMetric> metrics) {
	double hhi = 0.0;
	for (const auto& m : metrics) {
		const double s = m.sharePct; // 0..100
		hhi += s * s;
	}
	return hhi; // 0..10000 (>2500 = highly concentrated)
}

WhatIfResult simulate_what_if(
	std::span<const Expense> items,
	ExpenseCategory targetCategory,
	double cutPct,
	std::int64_t recurringMonthlyCents) {
	const double factor = std::clamp(1.0 - (cutPct / 100.0), 0.0, 2.0);
	std::vector<Expense> sim;
	sim.reserve(items.size());

	std::int64_t baseSum = 0;
	std::int64_t simSum = 0;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		baseSum += e.amountCents;
		Expense copy = e;
		if (copy.ec == targetCategory) {
			copy.amountCents = static_cast<std::int64_t>(std::llround(static_cast<double>(copy.amountCents) * factor));
		}
		simSum += copy.amountCents;
		sim.push_back(std::move(copy));
	}

	simSum += recurringMonthlyCents;

	const auto baseEma = compute_daily_ema(items);
	const auto simEma = compute_daily_ema(sim);
	const double baseLast = baseEma.empty() ? 0.0 : baseEma.back().ema10;
	const double simLast = simEma.empty() ? 0.0 : simEma.back().ema10;

	return WhatIfResult{
		.baseCents = baseSum,
		.simulatedCents = simSum,
		.deltaCents = simSum - baseSum,
		.ema10Delta = simLast - baseLast
	};
}