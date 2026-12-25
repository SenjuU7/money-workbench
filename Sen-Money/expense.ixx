module;

#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>

export module SenMoney.expense;

export enum class ExpenseCategory {
	Food,
	Transportation,
	Entertainment,
	Utilities,
	Healthcare,
	Education,
	Miscellaneous
};

export enum class IncomeCategory {
	Salary,
	Business,
	Investment,
	Gift,
	Other
};

export enum class EntryKind {
	Expense,
	Income
};

export struct Expense {
	ExpenseCategory ec{};
	std::int64_t amountCents{}; // fixed-point (e.g. 25000.50 -> 2500050)
	std::chrono::year_month_day date{};
	std::string description{};
	EntryKind kind{ EntryKind::Expense };
	IncomeCategory ic{ IncomeCategory::Other };
	std::string currency{ "IDR" };
	std::string account{};
};

export struct Account {
	std::string name;
	std::string currency{ "IDR" };
	std::int64_t openingCents{}; // saldo awal dalam currency akun
};

export struct SavingsGoal {
	std::string name;
	std::int64_t targetCents{};
	std::int64_t savedCents{};
	std::chrono::year_month_day deadline{}; // ok()==false berarti tanpa deadline
};

export [[nodiscard]] constexpr bool is_expense(const Expense& e) noexcept {
	return e.kind == EntryKind::Expense;
}

export [[nodiscard]] constexpr bool is_income(const Expense& e) noexcept {
	return e.kind == EntryKind::Income;
}

export inline constexpr std::int64_t kCentsPerUnit = 100;

export [[nodiscard]] constexpr double cents_to_double(std::int64_t cents) noexcept {
	return static_cast<double>(cents) / static_cast<double>(kCentsPerUnit);
}

export [[nodiscard]] inline std::int64_t double_to_cents(double value) noexcept {
	const double scaled = value * static_cast<double>(kCentsPerUnit);
	return static_cast<std::int64_t>(std::llround(scaled));
}