module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

export module SenMoney.analytics;

import SenMoney.expense;

export enum class AnomalyMode {
	ZScore,
	IqrFence,
	ModifiedZ
};

export struct DayBucket {
	std::chrono::year_month_day date{};
	std::int64_t totalCents{};
	std::size_t count{};
};

export struct MonthBucket {
	int year{};
	unsigned month{};
	std::int64_t totalCents{};
	std::size_t count{};
};

export struct EmaPoint {
	std::chrono::year_month_day date{};
	double actualCents{};
	double ema10{};
	double ema20{};
};

export struct CategoryMetric {
	ExpenseCategory ec{};
	std::size_t count{};
	std::int64_t sumCents{};
	std::int64_t minCents{};
	std::int64_t maxCents{};
	double meanCents{};
	double stdDevCents{};
	double cvPct{};
	double skewness{};
	double sharePct{};
	double cumulativePct{};
};

export struct OutlierEntry {
	std::size_t sourceIndex{};
	Expense expense{};
	double score{};
};

export struct DistributionStats {
	std::size_t count{};
	double meanCents{};
	double stdDevCents{};
	double medianCents{};
	double q1Cents{};
	double q3Cents{};
	double iqrCents{};
};

export struct MomComparison {
	bool hasCurrent{};
	bool hasPrevious{};
	std::int64_t currentCents{};
	std::int64_t previousCents{};
	std::int64_t deltaCents{};
	double deltaPct{};
};

export struct WeekdayWeekendSplit {
	std::int64_t weekdayCents{};
	std::int64_t weekendCents{};
	std::size_t weekdayCount{};
	std::size_t weekendCount{};
	double weekdayAvgCents{};
	double weekendAvgCents{};
};

export struct BurnRateSummary {
	std::int64_t actualCents{};
	std::int64_t budgetCents{};
	std::int64_t remainingCents{};
	double dailyBurnCents{};
	double projectedMonthCents{};
	int elapsedDays{};
	int daysInMonth{};
};

export struct PacingSummary {
	double expectedBudgetSharePct{};
	double actualBudgetSharePct{};
	double spi{}; // Earned-value style pacing ratio: expected / actual (atau actual / expected)
	bool regimeShift{};
};

export struct RollingDriftSummary {
	double ema7{};
	double ema30{};
	double vol7Cents{};
	double vol30Cents{};
	double volRatio{};
	bool regimeShift{};
};

export struct DowEffectSummary {
	double weekdayMeanCents{};
	double weekendMeanCents{};
	double diffCents{};
	double cohensD{};
	double tStat{};
	double pValue{}; // two-sided Welch t-test, normal approx
	bool significantShift{};
};

export struct WhatIfResult {
	std::int64_t baseCents{};
	std::int64_t simulatedCents{};
	std::int64_t deltaCents{};
	double ema10Delta{};
};

export [[nodiscard]] std::vector<DayBucket> group_by_day(std::span<const Expense> items);
export [[nodiscard]] std::vector<MonthBucket> group_by_month(std::span<const Expense> items);
export [[nodiscard]] std::vector<EmaPoint> compute_daily_ema(std::span<const Expense> items);
export [[nodiscard]] std::vector<CategoryMetric> compute_category_metrics(std::span<const Expense> items);
export [[nodiscard]] DistributionStats compute_distribution_stats(std::span<const Expense> items);
export [[nodiscard]] std::vector<OutlierEntry> detect_outliers(
	std::span<const Expense> items,
	AnomalyMode mode = AnomalyMode::ZScore,
	double threshold = 1.8);
export [[nodiscard]] MomComparison compute_mom_comparison(std::span<const Expense> items, int year, unsigned month);
export [[nodiscard]] WeekdayWeekendSplit compute_weekday_weekend_split(std::span<const Expense> items);
export [[nodiscard]] BurnRateSummary compute_burn_rate(
	std::span<const Expense> items,
	int year,
	unsigned month,
	std::int64_t budgetCents);
export [[nodiscard]] PacingSummary compute_pacing_summary(const BurnRateSummary& br);
export [[nodiscard]] RollingDriftSummary compute_rolling_drift(std::span<const Expense> items);
export [[nodiscard]] DowEffectSummary compute_dow_effect(std::span<const Expense> items);
export [[nodiscard]] double compute_hhi_concentration(std::span<const CategoryMetric> metrics);
export [[nodiscard]] WhatIfResult simulate_what_if(
	std::span<const Expense> items,
	ExpenseCategory targetCategory,
	double cutPct,
	std::int64_t recurringMonthlyCents);