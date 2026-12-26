module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

export module SenMoney.riskGuard;

import SenMoney.expense;

export struct RecurringRule {
	ExpenseCategory ec{};
	std::string merchant{};
	std::int64_t avgAmountCents{};
	double avgIntervalDays{};
	std::size_t occurrences{};
	std::chrono::sys_days lastDay{};
};

export struct DuplicateAlert {
	std::size_t indexA{};
	std::size_t indexB{};
	bool exactDuplicate{};
	std::int64_t combinedCents{};
	std::string reason{};
};

export struct RunwaySummary {
	std::int64_t cashBufferCents{};
	std::int64_t monthlyFixedCents{};
	double dailyBurnCents{};
	double safeDays{};
	double stressedDays{};
};

export struct MonteCarloRunway {
	std::size_t paths{};
	double p10Days{};
	double p50Days{};
	double p90Days{};
	double breachProbPct{}; // peluang buffer habis <= 30 hari
};

export struct TailRiskSummary {
	double var95Cents{};
	double var99Cents{};
	double cvar95Cents{};
};

export enum class OutlierKind {
	RecurringLumpSum,
	TrueAnomaly
};

export struct DecomposedOutlier {
	std::size_t sourceIndex{};
	Expense expense{};
	OutlierKind kind{};
	double score{};
};

export struct TagDriftEntry {
	std::string label{}; // "#tag" atau "merchant:..."
	std::int64_t totalCents{};
	std::size_t count{};
};

export struct NormalizedMeta {
	std::string merchant{};
	std::vector<std::string> tags{};
};

export struct FxRate {
	std::string code{};
	std::int64_t microsPerIdr{};
};

export [[nodiscard]] NormalizedMeta normalize_description(std::string_view description);
export [[nodiscard]] std::vector<RecurringRule> detect_recurring(std::span<const Expense> items);
export [[nodiscard]] std::vector<DuplicateAlert> detect_duplicates(std::span<const Expense> items);
export [[nodiscard]] RunwaySummary compute_runway(
	std::int64_t cashBufferCents,
	std::span<const RecurringRule> recurring,
	double dailyBurnCents);
export [[nodiscard]] MonteCarloRunway simulate_monte_carlo_runway(
	std::span<const Expense> items,
	std::int64_t cashBufferCents,
	std::size_t paths = 1000,
	std::uint64_t seed = 20261225ULL);
export [[nodiscard]] TailRiskSummary compute_tail_risk(std::span<const Expense> items);
export [[nodiscard]] std::vector<DecomposedOutlier> decompose_outliers(
	std::span<const Expense> items,
	std::span<const RecurringRule> recurring,
	double zThreshold = 1.8);
export [[nodiscard]] std::vector<TagDriftEntry> compute_tag_merchant_drift(
	std::span<const Expense> items,
	std::size_t topN = 8);
export [[nodiscard]] std::int64_t convert_to_base_cents(std::int64_t foreignCents, const FxRate& rate);