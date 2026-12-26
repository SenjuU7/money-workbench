module;

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <map>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

module SenMoney.riskGuard;

import SenMoney.expense;

namespace {

	std::string to_lower_ascii(std::string_view sv) {
		std::string out(sv);
		for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return out;
	}

	std::string trim_copy(std::string_view sv) {
		while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) sv.remove_prefix(1);
		while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) sv.remove_suffix(1);
		return std::string(sv);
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

} // namespace

NormalizedMeta normalize_description(std::string_view description) {
	NormalizedMeta meta{};
	std::string clean;
	clean.reserve(description.size());

	std::size_t i = 0;
	while (i < description.size()) {
		if (description[i] == '#') {
			std::size_t j = i + 1;
			while (j < description.size() && !std::isspace(static_cast<unsigned char>(description[j]))) ++j;
			if (j > i + 1) meta.tags.push_back(to_lower_ascii(description.substr(i + 1, j - i - 1)));
			i = j;
		}
		else {
			clean.push_back(description[i]);
			++i;
		}
	}

	const std::string lower = to_lower_ascii(trim_copy(clean));
	const auto sep = lower.find_first_of(",-:/");
	meta.merchant = trim_copy((sep == std::string::npos) ? lower : lower.substr(0, sep));
	if (meta.merchant.empty()) meta.merchant = "general";
	return meta;
}

std::vector<RecurringRule> detect_recurring(std::span<const Expense> items) {
	struct Entry {
		std::chrono::sys_days day{};
		std::int64_t cents{};
		ExpenseCategory ec{};
	};

	std::map<std::string, std::vector<Entry>> grouped;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		const auto meta = normalize_description(e.description);
		const std::string key = std::to_string(static_cast<int>(e.ec)) + "|" + meta.merchant;
		grouped[key].push_back(Entry{ std::chrono::sys_days{ e.date }, e.amountCents, e.ec });
	}

	std::vector<RecurringRule> rules;
	for (auto& [key, list] : grouped) {
		if (list.size() < 2) continue;
		std::sort(list.begin(), list.end(), [](const Entry& a, const Entry& b) { return a.day < b.day; });

		double intervalSum = 0.0;
		std::size_t intervalCount = 0;
		std::int64_t amountSum = 0;
		for (std::size_t i = 0; i < list.size(); ++i) {
			amountSum += list[i].cents;
			if (i > 0) {
				const double days = static_cast<double>((list[i].day - list[i - 1].day).count());
				if (std::abs(days - 7.0) <= 2.0 || std::abs(days - 30.0) <= 4.0) {
					intervalSum += days;
					intervalCount += 1;
				}
			}
		}
		if (intervalCount == 0) continue;

		const double avgInterval = intervalSum / static_cast<double>(intervalCount);
		const std::int64_t avgAmt = amountSum / static_cast<std::int64_t>(list.size());
		bool consistent = true;
		for (const auto& e : list) {
			if (avgAmt > 0 && std::abs(static_cast<double>(e.cents - avgAmt)) / static_cast<double>(avgAmt) > 0.25) {
				consistent = false;
				break;
			}
		}
		if (!consistent) continue;

		const auto bar = key.find('|');
		rules.push_back(RecurringRule{
			.ec = list.front().ec,
			.merchant = (bar == std::string::npos) ? key : key.substr(bar + 1),
			.avgAmountCents = avgAmt,
			.avgIntervalDays = avgInterval,
			.occurrences = list.size(),
			.lastDay = list.back().day
			});
	}
	return rules;
}

std::vector<DuplicateAlert> detect_duplicates(std::span<const Expense> items) {
	std::vector<DuplicateAlert> alerts;

	struct Node {
		std::size_t idx{};
		std::chrono::sys_days day{};
		int catKey{};
	};

	std::vector<Node> nodes;
	nodes.reserve(items.size());
	for (std::size_t i = 0; i < items.size(); ++i) {
		if (!items[i].date.ok()) continue;
		const int catKey = (items[i].kind == EntryKind::Income)
			? (1000 + static_cast<int>(items[i].ic))
			: (items[i].kind == EntryKind::Transfer ? 2000 : static_cast<int>(items[i].ec));
		nodes.push_back(Node{ i, std::chrono::sys_days{ items[i].date }, catKey });
	}

	std::sort(nodes.begin(), nodes.end(), [](const Node& a, const Node& b) {
		if (a.catKey != b.catKey) return a.catKey < b.catKey;
		return a.day < b.day;
		});

	for (std::size_t i = 0; i < nodes.size(); ++i) {
		for (std::size_t j = i + 1; j < nodes.size(); ++j) {
			if (nodes[j].catKey != nodes[i].catKey) break;
			const auto diffDays = (nodes[j].day - nodes[i].day).count();
			if (diffDays > 1) break;

			const auto& a = items[nodes[i].idx];
			const auto& b = items[nodes[j].idx];
			if (diffDays == 0 && a.amountCents == b.amountCents) {
				alerts.push_back(DuplicateAlert{ nodes[i].idx, nodes[j].idx, true, a.amountCents + b.amountCents, "Exact duplicate" });
			}
			else if (a.description == b.description) {
				alerts.push_back(DuplicateAlert{ nodes[i].idx, nodes[j].idx, false, a.amountCents + b.amountCents, "Near duplicate / split" });
			}
		}
	}
	return alerts;
}

RunwaySummary compute_runway(
	std::int64_t cashBufferCents,
	std::span<const RecurringRule> recurring,
	double dailyBurnCents) {
	std::int64_t monthlyFixed = 0;
	for (const auto& r : recurring) {
		const double factor = (r.avgIntervalDays > 0.0) ? (30.0 / r.avgIntervalDays) : 1.0;
		monthlyFixed += static_cast<std::int64_t>(std::llround(static_cast<double>(r.avgAmountCents) * factor));
	}
	const double fixedDaily = static_cast<double>(monthlyFixed) / 30.0;
	const double effectiveBurn = std::max(1.0, (dailyBurnCents > 0.0) ? dailyBurnCents : fixedDaily);
	return RunwaySummary{
		.cashBufferCents = cashBufferCents,
		.monthlyFixedCents = monthlyFixed,
		.dailyBurnCents = effectiveBurn,
		.safeDays = static_cast<double>(cashBufferCents) / effectiveBurn,
		.stressedDays = static_cast<double>(cashBufferCents) / (effectiveBurn * 1.25)
	};
}

MonteCarloRunway simulate_monte_carlo_runway(
	std::span<const Expense> items,
	std::int64_t cashBufferCents,
	std::size_t paths,
	std::uint64_t seed) {
	std::map<std::chrono::sys_days, double> byDay;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		byDay[std::chrono::sys_days{ e.date }] += static_cast<double>(e.amountCents);
	}
	std::vector<double> dailyPool;
	dailyPool.reserve(byDay.size());
	for (const auto& [_, v] : byDay) dailyPool.push_back(std::max(0.0, v));
	if (dailyPool.empty()) dailyPool.push_back(1.0);

	std::mt19937_64 rng(seed);
	std::uniform_int_distribution<std::size_t> dist(0, dailyPool.size() - 1);

	const std::size_t nPaths = std::max<std::size_t>(100, paths);
	std::vector<double> horizons;
	horizons.reserve(nPaths);

	const double buffer = static_cast<double>(std::max<std::int64_t>(0, cashBufferCents));
	std::size_t breaches30 = 0;

	for (std::size_t p = 0; p < nPaths; ++p) {
		double rem = buffer;
		double days = 0.0;
		while (rem > 0.0 && days < 365.0) {
			const double burn = std::max(1.0, dailyPool[dist(rng)]);
			rem -= burn;
			days += 1.0;
		}
		if (days <= 30.0) breaches30 += 1;
		horizons.push_back(days);
	}

	std::sort(horizons.begin(), horizons.end());
	return MonteCarloRunway{
		.paths = nPaths,
		.p10Days = percentile_sorted(horizons, 0.10),
		.p50Days = percentile_sorted(horizons, 0.50),
		.p90Days = percentile_sorted(horizons, 0.90),
		.breachProbPct = static_cast<double>(breaches30) / static_cast<double>(nPaths) * 100.0
	};
}

TailRiskSummary compute_tail_risk(std::span<const Expense> items) {
	std::map<std::chrono::sys_days, double> byDay;
	for (const auto& e : items) {
		if (!e.date.ok() || !is_expense(e)) continue;
		byDay[std::chrono::sys_days{ e.date }] += static_cast<double>(e.amountCents);
	}
	std::vector<double> vals;
	vals.reserve(byDay.size());
	for (const auto& [_, v] : byDay) vals.push_back(v);
	if (vals.empty()) return {};

	std::sort(vals.begin(), vals.end());
	const double var95 = percentile_sorted(vals, 0.95);
	const double var99 = percentile_sorted(vals, 0.99);

	double tailSum = 0.0;
	std::size_t tailCnt = 0;
	for (double v : vals) {
		if (v >= var95) { tailSum += v; tailCnt += 1; }
	}
	const double cvar95 = (tailCnt > 0) ? (tailSum / static_cast<double>(tailCnt)) : var95;
	return TailRiskSummary{ var95, var99, cvar95 };
}

std::vector<DecomposedOutlier> decompose_outliers(
	std::span<const Expense> items,
	std::span<const RecurringRule> recurring,
	double zThreshold) {
	std::vector<DecomposedOutlier> out;
	if (items.size() < 3) return out;

	double mean = 0.0;
	std::size_t nExp = 0;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		mean += static_cast<double>(e.amountCents);
		++nExp;
	}
	if (nExp < 3) return out;
	mean /= static_cast<double>(nExp);

	double sq = 0.0;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		const double d = static_cast<double>(e.amountCents) - mean;
		sq += d * d;
	}
	const double sd = std::sqrt(sq / static_cast<double>(nExp - 1));
	if (sd <= 0.0) return out;

	for (std::size_t i = 0; i < items.size(); ++i) {
		if (!is_expense(items[i])) continue;
		const double z = (static_cast<double>(items[i].amountCents) - mean) / sd;
		if (std::abs(z) < zThreshold) continue;

		const auto meta = normalize_description(items[i].description);
		bool isRecurring = false;
		for (const auto& r : recurring) {
			if (r.ec == items[i].ec && r.merchant == meta.merchant) {
				isRecurring = true;
				break;
			}
		}
		out.push_back(DecomposedOutlier{
			i, items[i], isRecurring ? OutlierKind::RecurringLumpSum : OutlierKind::TrueAnomaly, z
			});
	}
	return out;
}

std::vector<TagDriftEntry> compute_tag_merchant_drift(std::span<const Expense> items, std::size_t topN) {
	std::map<std::string, std::pair<std::int64_t, std::size_t>> agg;
	for (const auto& e : items) {
		if (!is_expense(e)) continue;
		const auto meta = normalize_description(e.description);
		if (!meta.tags.empty()) {
			for (const auto& t : meta.tags) {
				auto& entry = agg["#" + t];
				entry.first += e.amountCents;
				entry.second += 1;
			}
		}
		else {
			auto& entry = agg["m:" + meta.merchant];
			entry.first += e.amountCents;
			entry.second += 1;
		}
	}

	std::vector<TagDriftEntry> list;
	list.reserve(agg.size());
	for (const auto& [k, v] : agg) list.push_back(TagDriftEntry{ k, v.first, v.second });
	std::sort(list.begin(), list.end(), [](const TagDriftEntry& a, const TagDriftEntry& b) {
		return a.totalCents > b.totalCents;
		});
	if (list.size() > topN) list.resize(topN);
	return list;
}

std::int64_t convert_to_base_cents(std::int64_t foreignCents, const FxRate& rate) {
	if (rate.microsPerIdr <= 0) return foreignCents;
	const long double scaled =
		(static_cast<long double>(foreignCents) * static_cast<long double>(rate.microsPerIdr)) / 1'000'000.0L;
	return static_cast<std::int64_t>(std::llround(scaled));
}