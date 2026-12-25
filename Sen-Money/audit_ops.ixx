module;

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

export module SenMoney.auditOps;

import SenMoney.expense;
import SenMoney.analytics;
import SenMoney.riskGuard;
import SenMoney.forecast;

export enum class FilterPreset {
	None,
	Last7Days,
	OutliersOnly,
	OverBudget
};

export struct SnapshotDiff {
	std::size_t baseCount{};
	std::size_t currentCount{};
	std::int64_t deltaCents{};
	std::int64_t categoryDriftCents[7]{};
};

export struct WorkbenchSnapshot {
	std::vector<CategoryMetric> metrics{};
	std::vector<OutlierEntry> outliers{};
	std::vector<RecurringRule> recurring{};
	std::vector<TagDriftEntry> topTags{};
	DistributionStats dist{};
	RollingDriftSummary drift{};
	DowEffectSummary dow{};
	MonteCarloRunway mcRunway{};
	TailRiskSummary tailRisk{};
	TailRiskCf tailRiskCf{};
	ForecastResult forecast{};
	SeasonalIndices seasonal{};
	BootstrapCI savingsRateCi{};
	BootstrapCI meanSpendCi{};
	double hhi{};
};

export [[nodiscard]] SnapshotDiff diff_snapshots(std::span<const Expense> base, std::span<const Expense> current);
export [[nodiscard]] WorkbenchSnapshot build_workbench_snapshot(
	std::span<const Expense> scopeItems,
	std::span<const Expense> allItems,
	AnomalyMode mode,
	std::int64_t cashBufferCents);
export void append_audit_log(const std::filesystem::path& csvPath, std::string_view action, std::string_view detail);
export [[nodiscard]] bool restore_backup_csv(const std::filesystem::path& csvPath);
export [[nodiscard]] bool run_cents_self_check();