module;

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

export module SenMoney.forecast;

import SenMoney.expense;
import SenMoney.riskGuard;

export struct ForecastResult {
	bool sufficientData{};
	int daysOfData{};
	int horizonDays{};
	double pointCents{};
	double lo80Cents{};
	double hi80Cents{};
	double lo95Cents{};
	double hi95Cents{};
	double rmseCents{};
};

export struct SeasonalIndices {
	bool sufficient{};
	double dowFactor[7]{};  // index = std::chrono::weekday (0=Sunday..6=Saturday)
	double domFactor[31]{}; // index = day-of-month - 1
	double grandMeanCents{};
};

export struct TTestResult {
	double t{};
	double df{};
	double pValue{}; // two-sided, normal approximation
};

export struct BootstrapCI {
	double mean{};
	double lo{};
	double hi{};
};

export struct TailRiskCf {
	double var95Cf{};
	double var99Cf{};
};

// Holt linear trend on daily expense totals -> horizon-day projection with CI bands.
export [[nodiscard]] ForecastResult forecast_daily_spend(
	std::span<const Expense> items,
	int horizonDays = 30);

// Day-of-week (7) and day-of-month (31) seasonal factors vs grand mean per entry.
export [[nodiscard]] SeasonalIndices compute_seasonal_indices(std::span<const Expense> items);

// Welch two-sample t-test; p-value via normal approximation.
export [[nodiscard]] TTestResult welch_t_test(std::span<const double> a, std::span<const double> b);

// Percentile bootstrap CI for the mean of a sample.
export [[nodiscard]] BootstrapCI bootstrap_mean_ci(
	std::span<const double> vals,
	double level = 0.95,
	std::size_t iters = 2000,
	std::uint64_t seed = 20261225ULL);

// Bootstrap CI for savings rate = (income - expense) / income, resampling each group.
// Returns fractions (0.15 = 15%).
export [[nodiscard]] BootstrapCI bootstrap_savings_rate_ci(
	std::span<const Expense> items,
	double level = 0.95,
	std::size_t iters = 2000,
	std::uint64_t seed = 20261225ULL);

// Cornish-Fisher adjusted VaR on daily totals using skewness & excess kurtosis.
export [[nodiscard]] TailRiskCf compute_tail_risk_cf(std::span<const Expense> items);

export struct MonthlyCashFlow {
	int year{};
	unsigned month{};
	double incomeCents{};
	double incomeLo80{};
	double incomeHi80{};
	double expenseCents{};
	double expenseLo80{};
	double expenseHi80{};
	double netCents{}; // point income - expense
};

// Holt trend pada total bulanan income & expense (items sudah IDR).
// Return vektor horizonMonths; kosong jika data < 3 bulan.
// Scope: seluruh items (all-time), bukan filtered — untuk planning horizon.
export [[nodiscard]] std::vector<MonthlyCashFlow> forecast_cashflow_monthly(
	std::span<const Expense> items,
	int horizonMonths = 6);

// Block-bootstrap Monte Carlo runway: preserves short-range autocorrelation
// by resampling contiguous blocks of the observed daily spend series.
// stressFactor > 1.0 inflates burns (e.g. regime-shift stress).
export [[nodiscard]] MonteCarloRunway simulate_runway_block_bootstrap(
	std::span<const Expense> items,
	std::int64_t cashBufferCents,
	std::size_t paths = 1000,
	std::uint64_t seed = 20261225ULL,
	std::size_t blockSize = 7,
	double stressFactor = 1.0);
