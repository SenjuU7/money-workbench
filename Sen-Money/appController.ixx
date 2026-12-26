module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

export module SenMoney.appController;

import SenMoney.expense;

export class AppController {
public:
	explicit AppController(std::filesystem::path csv_path);

	bool addExpense(Expense expense);

	bool updateAt(std::size_t index, Expense updated);
	bool removeAt(std::size_t index) noexcept;
	bool replaceAt(std::size_t index, std::vector<Expense> replacements);
	void clearItems() noexcept;

	[[nodiscard]] std::span<const Expense> items() const noexcept {
		return items_;
	}

	[[nodiscard]] std::int64_t totalExpenseCents() const noexcept;
	[[nodiscard]] std::int64_t totalIncomeCents() const noexcept;
	[[nodiscard]] std::int64_t totalNetCents() const noexcept;
	[[nodiscard]] std::int64_t totalByCategoryCents(ExpenseCategory ec) const noexcept;

	[[nodiscard]] const std::filesystem::path& csvPath() const noexcept {
		return csvPath_;
	}

	[[nodiscard]] std::size_t revision() const noexcept {
		return revision_;
	}

	bool loadExpenses();
	bool saveExpenses() const; // atomic write (.tmp -> flush -> replace)

	// Append rows from an external CSV (flexible column mapping via header names).
	// Returns number of rows imported, or -1 on open failure.
	[[nodiscard]] int importExpenses(const std::filesystem::path& csv_path);

private:
	std::filesystem::path csvPath_;
	std::vector<Expense> items_;
	std::size_t revision_{};
};