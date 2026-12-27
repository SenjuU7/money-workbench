module;

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

module SenMoney.auditOps;

import SenMoney.expense;
import SenMoney.analytics;
import SenMoney.riskGuard;
import SenMoney.forecast;

SnapshotDiff diff_snapshots(std::span<const Expense> base, std::span<const Expense> current) {
	SnapshotDiff diff{ .baseCount = base.size(), .currentCount = current.size(), .deltaCents = 0 };
	std::int64_t baseCat[7]{};
	std::int64_t curCat[7]{};

	for (const auto& e : base) {
		if (!is_expense(e)) continue;
		const auto idx = static_cast<std::size_t>(e.ec);
		if (idx < 7) baseCat[idx] += e.amountCents;
	}
	for (const auto& e : current) {
		if (!is_expense(e)) continue;
		const auto idx = static_cast<std::size_t>(e.ec);
		if (idx < 7) curCat[idx] += e.amountCents;
	}
	for (std::size_t i = 0; i < 7; ++i) {
		diff.categoryDriftCents[i] = curCat[i] - baseCat[i];
		diff.deltaCents += diff.categoryDriftCents[i];
	}
	return diff;
}

WorkbenchSnapshot build_workbench_snapshot(
	std::span<const Expense> scopeItems,
	std::span<const Expense> allItems,
	AnomalyMode mode,
	std::int64_t cashBufferCents) {
	WorkbenchSnapshot snap{};
	snap.metrics = compute_category_metrics(scopeItems);
	snap.outliers = detect_outliers(scopeItems, mode, 1.8);
	snap.recurring = detect_recurring(allItems);
	snap.topTags = compute_tag_merchant_drift(scopeItems, 6);
	snap.dist = compute_distribution_stats(scopeItems);
	snap.drift = compute_rolling_drift(scopeItems);
	snap.dow = compute_dow_effect(scopeItems);
	snap.mcRunway = simulate_runway_block_bootstrap(
		allItems, cashBufferCents, 600, 20261225ULL, 7,
		snap.drift.regimeShift ? 1.15 : 1.0);
	snap.tailRisk = compute_tail_risk(scopeItems);
	snap.tailRiskCf = compute_tail_risk_cf(scopeItems);
	snap.forecast = forecast_daily_spend(scopeItems, 30);
	snap.seasonal = compute_seasonal_indices(scopeItems);
	snap.savingsRateCi = bootstrap_savings_rate_ci(scopeItems, 0.95, 2000, 20261225ULL);

	// mean daily spend CI
	{
		std::map<std::chrono::sys_days, double> byDay;
		for (const auto& e : scopeItems) {
			if (!e.date.ok() || !is_expense(e)) continue;
			byDay[std::chrono::sys_days{ e.date }] += static_cast<double>(e.amountCents);
		}
		std::vector<double> daily;
		daily.reserve(byDay.size());
		for (const auto& [_, v] : byDay) daily.push_back(v);
		snap.meanSpendCi = bootstrap_mean_ci(daily, 0.95, 2000, 777001ULL);
	}

	snap.hhi = compute_hhi_concentration(snap.metrics);
	return snap;
}

void append_audit_log(const std::filesystem::path& csvPath, std::string_view action, std::string_view detail) {
	const auto logPath = csvPath.parent_path() / L"audit.log";
	std::ofstream out(logPath, std::ios::app);
	if (!out.is_open()) return;
	const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
	out << now << " | " << action << " | " << detail << '\n';
}

bool restore_backup_csv(const std::filesystem::path& csvPath) {
	auto bak = csvPath;
	bak += L".bak";
	std::error_code ec;
	if (!std::filesystem::exists(bak, ec)) return false;
	std::filesystem::copy_file(bak, csvPath, std::filesystem::copy_options::overwrite_existing, ec);
	return !ec;
}

bool run_cents_self_check() {
	if (double_to_cents(25.50) != 2550) return false;
	const FxRate usd{ .code = "USD", .microsPerIdr = 16'200'000'000LL };
	if (convert_to_base_cents(1000, usd) <= 0) return false;
	std::vector<Expense> empty{};
	if (!detect_outliers(empty).empty()) return false;
	if (!detect_duplicates(empty).empty()) return false;
	// compute_category_metrics selalu mengembalikan kCategoryCount entri
	// (satu per kategori); untuk input kosong semua count harus 0.
	const auto cmEmpty = compute_category_metrics(empty);
	for (const auto& m : cmEmpty) {
		if (m.count != 0 || m.sumCents != 0) return false;
	}

	// Determinism: same seed -> identical MC results
	std::vector<Expense> sample;
	const auto base = std::chrono::sys_days{ std::chrono::year_month_day{
		std::chrono::year{ 2026 }, std::chrono::month{ 1 }, std::chrono::day{ 1 } } };
	for (int i = 0; i < 60; ++i) {
		sample.push_back(Expense{
			.ec = ExpenseCategory::Food,
			.amountCents = 10000 + (i * 7919) % 50000,
			.date = std::chrono::year_month_day{ base + std::chrono::days{ i } },
			.description = "selfcheck",
			.kind = EntryKind::Expense
			});
	}
	const auto mc1 = simulate_runway_block_bootstrap(sample, 100000000, 200, 42, 7, 1.0);
	const auto mc2 = simulate_runway_block_bootstrap(sample, 100000000, 200, 42, 7, 1.0);
	if (mc1.p50Days != mc2.p50Days || mc1.paths != mc2.paths) return false;

	const auto fc = forecast_daily_spend(sample, 30);
	if (!fc.sufficientData || fc.pointCents < 0.0) return false;

	const auto cf = compute_tail_risk_cf(sample);
	if (cf.var95Cf < 0.0) return false;
	return true;
}