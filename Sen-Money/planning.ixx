module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

export module SenMoney.planning;

import SenMoney.expense;

export struct NetWorthPoint {
	std::chrono::sys_days day{};
	std::int64_t totalCents{};
	std::int64_t assignedCents{}; // porsi yang cocok ke akun bernama
};

export struct AccountBalance {
	std::string name;
	std::string currency;
	std::int64_t openingCents{}; // sudah dalam IDR
	std::int64_t balanceCents{}; // IDR
	std::size_t txnCount{};
};

export struct NetWorthResult {
	std::vector<NetWorthPoint> series{};
	std::vector<AccountBalance> accounts{};
	std::int64_t unassignedCents{}; // saldo kumulatif transaksi tanpa akun dikenal
};

export struct GoalEvaluation {
	bool valid{};
	double progressPct{};
	double monthlyNetCents{};
	int monthsNeeded{}; // -1 = mustahil (net <= 0)
	std::optional<std::chrono::year_month_day> projectedDate{};
	bool onTrack{};
};

// items & accounts harus sudah dalam IDR (caller konversi via fx).
// Matching e.account vs Account::name: case-insensitive + trim.
// Transaksi tanpa akun / tak dikenal masuk bucket "Unassigned" (opening 0).
// Opening diasumsikan saldo pada hari sebelum transaksi pertama.
export [[nodiscard]] NetWorthResult compute_net_worth(
	std::span<const Expense> items,
	std::span<const Account> accounts,
	std::chrono::sys_days today);

// items harus sudah dalam IDR. monthlyNet = rata-rata net (income-expense)
// per bulan kalender sepanjang history.
export [[nodiscard]] GoalEvaluation evaluate_goal(
	const SavingsGoal& goal,
	std::span<const Expense> items,
	std::chrono::sys_days today);
