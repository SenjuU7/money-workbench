module;

#include <charconv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

module SenMoney.appController;

import SenMoney.expense;

namespace {

	std::string_view trim_ws(std::string_view sv) noexcept {
		while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r' || sv.front() == '\n')) {
			sv.remove_prefix(1);
		}
		while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r' || sv.back() == '\n')) {
			sv.remove_suffix(1);
		}
		return sv;
	}

	std::string_view category_to_sv(ExpenseCategory ec) noexcept {
		switch (ec) {
		case ExpenseCategory::Food:           return "Food";
		case ExpenseCategory::Transportation: return "Transportation";
		case ExpenseCategory::Entertainment:  return "Entertainment";
		case ExpenseCategory::Utilities:      return "Utilities";
		case ExpenseCategory::Healthcare:     return "Healthcare";
		case ExpenseCategory::Education:      return "Education";
		case ExpenseCategory::Miscellaneous:  return "Miscellaneous";
		}
		return "Miscellaneous";
	}

	std::optional<ExpenseCategory> parse_category(std::string_view sv) noexcept {
		sv = trim_ws(sv);
		if (sv == "Food")           return ExpenseCategory::Food;
		if (sv == "Transportation") return ExpenseCategory::Transportation;
		if (sv == "Entertainment")  return ExpenseCategory::Entertainment;
		if (sv == "Utilities")      return ExpenseCategory::Utilities;
		if (sv == "Healthcare")     return ExpenseCategory::Healthcare;
		if (sv == "Education")      return ExpenseCategory::Education;
		if (sv == "Miscellaneous")  return ExpenseCategory::Miscellaneous;
		return std::nullopt;
	}

	std::string_view income_category_to_sv(IncomeCategory ic) noexcept {
		switch (ic) {
		case IncomeCategory::Salary:     return "Salary";
		case IncomeCategory::Business:   return "Business";
		case IncomeCategory::Investment: return "Investment";
		case IncomeCategory::Gift:       return "Gift";
		case IncomeCategory::Other:      return "Other";
		}
		return "Other";
	}

	std::optional<IncomeCategory> parse_income_category(std::string_view sv) noexcept {
		sv = trim_ws(sv);
		if (sv == "Salary")     return IncomeCategory::Salary;
		if (sv == "Business")   return IncomeCategory::Business;
		if (sv == "Investment") return IncomeCategory::Investment;
		if (sv == "Gift")       return IncomeCategory::Gift;
		if (sv == "Other")      return IncomeCategory::Other;
		return std::nullopt;
	}

	std::string_view kind_to_sv(EntryKind k) noexcept {
		if (k == EntryKind::Income) return "income";
		if (k == EntryKind::Transfer) return "transfer";
		return "expense";
	}

	EntryKind parse_kind(std::string_view sv) noexcept {
		sv = trim_ws(sv);
		if (sv == "income" || sv == "Income") return EntryKind::Income;
		if (sv == "transfer" || sv == "Transfer") return EntryKind::Transfer;
		return EntryKind::Expense;
	}

	std::string format_date_iso(std::chrono::year_month_day ymd) {
		const int y = static_cast<int>(ymd.year());
		const unsigned m = static_cast<unsigned>(ymd.month());
		const unsigned d = static_cast<unsigned>(ymd.day());

		char buf[16]{};
		const int n = std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u", y, m, d);
		return (n > 0) ? std::string(buf, static_cast<std::size_t>(n)) : std::string{};
	}

	std::optional<std::chrono::year_month_day> parse_date_iso(std::string_view sv) noexcept {
		sv = trim_ws(sv);
		if (sv.size() != 10 || sv[4] != '-' || sv[7] != '-') {
			return std::nullopt;
		}

		int year = 0;
		unsigned month = 0;
		unsigned day = 0;

		auto [p1, ec1] = std::from_chars(sv.data(), sv.data() + 4, year);
		auto [p2, ec2] = std::from_chars(sv.data() + 5, sv.data() + 7, month);
		auto [p3, ec3] = std::from_chars(sv.data() + 8, sv.data() + 10, day);
		if (ec1 != std::errc{} || ec2 != std::errc{} || ec3 != std::errc{} ||
			p1 != sv.data() + 4 || p2 != sv.data() + 7 || p3 != sv.data() + 10) {
			return std::nullopt;
		}

		std::chrono::year_month_day ymd{
			std::chrono::year{ year },
			std::chrono::month{ month },
			std::chrono::day{ day }
		};
		return ymd.ok() ? std::optional{ ymd } : std::nullopt;
	}

	std::optional<std::int64_t> parse_amount_cents(std::string_view sv) noexcept {
		sv = trim_ws(sv);
		if (sv.empty()) {
			return std::nullopt;
		}

		bool neg = false;
		std::size_t pos = 0;
		if (sv[pos] == '-') {
			neg = true;
			++pos;
		}
		else if (sv[pos] == '+') {
			++pos;
		}
		if (pos >= sv.size()) {
			return std::nullopt;
		}

		std::int64_t whole = 0;
		bool saw_digit = false;
		while (pos < sv.size() && sv[pos] >= '0' && sv[pos] <= '9') {
			saw_digit = true;
			whole = whole * 10 + static_cast<std::int64_t>(sv[pos] - '0');
			++pos;
		}

		std::int64_t frac_cents = 0;
		if (pos < sv.size() && sv[pos] == '.') {
			++pos;
			int scale = 10; // tenths -> hundredths
			int round_digit = 0;
			for (int d = 0; d < 3 && pos < sv.size(); ++d, ++pos) {
				if (sv[pos] < '0' || sv[pos] > '9') {
					return std::nullopt;
				}
				const int dig = static_cast<int>(sv[pos] - '0');
				if (d < 2) {
					frac_cents += static_cast<std::int64_t>(dig) * scale;
					scale /= 10;
				}
				else {
					round_digit = dig;
				}
			}
			while (pos < sv.size()) {
				if (sv[pos] < '0' || sv[pos] > '9') {
					return std::nullopt;
				}
				++pos;
			}
			if (round_digit >= 5) {
				frac_cents += 1;
				if (frac_cents >= 100) {
					frac_cents -= 100;
					whole += 1;
				}
			}
		}

		if (pos != sv.size() || !saw_digit) {
			return std::nullopt;
		}

		const std::int64_t total = whole * kCentsPerUnit + frac_cents;
		return neg ? -total : total;
	}

	std::string format_cents_csv(std::int64_t cents) {
		const bool neg = cents < 0;
		const std::uint64_t abs_c = neg ? static_cast<std::uint64_t>(-cents) : static_cast<std::uint64_t>(cents);
		const std::uint64_t whole = abs_c / 100;
		const std::uint64_t rem = abs_c % 100;

		char buf[48]{};
		const int n = std::snprintf(
			buf, sizeof(buf), "%s%llu.%02llu",
			neg ? "-" : "",
			static_cast<unsigned long long>(whole),
			static_cast<unsigned long long>(rem));
		return (n > 0) ? std::string(buf, static_cast<std::size_t>(n)) : std::string{ "0.00" };
	}

	std::vector<std::string> split_csv_simple(std::string_view line) {
		std::vector<std::string> cols;
		std::string cur;
		bool in_quotes = false;

		for (std::size_t i = 0; i < line.size(); ++i) {
			const char ch = line[i];
			if (ch == '"') {
				if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
					cur.push_back('"');
					++i;
				}
				else {
					in_quotes = !in_quotes;
				}
			}
			else if (ch == ',' && !in_quotes) {
				cols.push_back(std::move(cur));
				cur.clear();
			}
			else {
				cur.push_back(ch);
			}
		}
		cols.push_back(std::move(cur));
		return cols;
	}

	constexpr std::size_t kCategoryCount = 7;

	bool category_is_valid(ExpenseCategory ec) noexcept {
		const auto idx = static_cast<std::size_t>(ec);
		return idx < kCategoryCount;
	}

	std::string escape_csv(std::string_view s) {
		const bool need_quotes = s.find_first_of(",\"\r\n") != std::string_view::npos;
		if (!need_quotes) {
			return std::string(s);
		}
		std::string out;
		out.reserve(s.size() + 2);
		out.push_back('"');
		for (char ch : s) {
			if (ch == '"') {
				out.push_back('"');
			}
			out.push_back(ch);
		}
		out.push_back('"');
		return out;
	}

} // namespace

AppController::AppController(std::filesystem::path csv_path)
	: csvPath_(std::move(csv_path)) {
}

bool AppController::addExpense(Expense expense) {
	if (!expense.date.ok() || expense.amountCents <= 0) {
		return false;
	}
	if (expense.kind == EntryKind::Expense && !category_is_valid(expense.ec)) {
		return false;
	}
	if (expense.kind != EntryKind::Expense && expense.currency.empty()) {
		expense.currency = "IDR";
	}
	items_.push_back(std::move(expense));
	++revision_;
	return true;
}

bool AppController::updateAt(std::size_t index, Expense updated) {
	if (index >= items_.size() || !updated.date.ok() || updated.amountCents <= 0) {
		return false;
	}
	items_[index] = std::move(updated);
	++revision_;
	return true;
}

bool AppController::removeAt(std::size_t index) noexcept {
	if (index >= items_.size()) {
		return false;
	}
	items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
	++revision_;
	return true;
}

bool AppController::replaceAt(std::size_t index, std::vector<Expense> replacements) {
	if (index >= items_.size() || replacements.empty()) {
		return false;
	}
	for (const auto& e : replacements) {
		if (!e.date.ok() || e.amountCents <= 0) return false;
		if (e.kind == EntryKind::Expense && !category_is_valid(e.ec)) return false;
	}
	auto it = items_.begin() + static_cast<std::ptrdiff_t>(index);
	items_.erase(it);
	items_.insert(it, std::make_move_iterator(replacements.begin()), std::make_move_iterator(replacements.end()));
	++revision_;
	return true;
}

void AppController::clearItems() noexcept {
	items_.clear();
	++revision_;
}

std::int64_t AppController::totalExpenseCents() const noexcept {
	std::int64_t sum = 0;
	for (const auto& e : items_) {
		if (is_expense(e)) sum += e.amountCents;
	}
	return sum;
}

std::int64_t AppController::totalIncomeCents() const noexcept {
	std::int64_t sum = 0;
	for (const auto& e : items_) {
		if (is_income(e)) sum += e.amountCents;
	}
	return sum;
}

std::int64_t AppController::totalNetCents() const noexcept {
	return totalIncomeCents() - totalExpenseCents();
}

std::int64_t AppController::totalByCategoryCents(ExpenseCategory ec) const noexcept {
	std::int64_t sum = 0;
	for (const auto& e : items_) {
		if (is_expense(e) && e.ec == ec) {
			sum += e.amountCents;
		}
	}
	return sum;
}

bool AppController::loadExpenses() {
	items_.clear();
	++revision_;

	std::error_code ec;
	if (!std::filesystem::exists(csvPath_, ec)) {
		return true;
	}

	std::ifstream in(csvPath_);
	if (!in.is_open()) {
		return false;
	}

	std::string line;
	bool first_line = true;
	bool newSchema = false; // header punya kolom to_account
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (first_line) {
			first_line = false;
			if (line.starts_with("date,")) {
				newSchema = line.find("to_account") != std::string::npos;
				continue;
			}
		}
		if (trim_ws(line).empty()) {
			continue;
		}

		auto cols = split_csv_simple(line);
		Expense e{};
		if (cols.size() >= 7) {
			// Schema: date,kind,category,amount,currency,account[,to_account,]description
			// newSchema: cols[6]=to_account, cols[7+]=description
			// oldSchema: cols[6+]=description (bisa multi-kolom karena koma)
			e.kind = parse_kind(cols[1]);
			if (e.kind == EntryKind::Transfer) {
				e.ec = ExpenseCategory::Miscellaneous;
			}
			else if (e.kind == EntryKind::Income) {
				auto ic = parse_income_category(cols[2]);
				if (!ic) continue;
				e.ic = *ic;
				e.ec = ExpenseCategory::Miscellaneous;
			}
			else {
				auto cat = parse_category(cols[2]);
				if (!cat) continue;
				e.ec = *cat;
			}
			auto dt = parse_date_iso(cols[0]);
			auto amt = parse_amount_cents(cols[3]);
			if (!dt || !amt || *amt <= 0) continue;
			e.date = *dt;
			e.amountCents = *amt;
			e.currency = std::string(trim_ws(cols[4]));
			if (e.currency.empty()) e.currency = "IDR";
			e.account = std::string(trim_ws(cols[5]));
			const std::size_t descStart = newSchema ? 7 : 6;
			if (newSchema && cols.size() > 6) {
				e.accountTo = std::string(trim_ws(cols[6]));
			}
			if (cols.size() > descStart) {
				e.description = cols[descStart];
				for (std::size_t c = descStart + 1; c < cols.size(); ++c) {
					e.description += ',';
					e.description += cols[c];
				}
			}
		}
		else if (cols.size() >= 4) {
			// Legacy schema: date,category,amount,description
			auto dt = parse_date_iso(cols[0]);
			auto cat = parse_category(cols[1]);
			auto amt = parse_amount_cents(cols[2]);
			if (!dt || !cat || !amt || *amt <= 0) continue;
			e.kind = EntryKind::Expense;
			e.ec = *cat;
			e.amountCents = *amt;
			e.date = *dt;
			e.description = std::move(cols[3]);
		}
		else {
			continue;
		}

		items_.push_back(std::move(e));
	}
	++revision_;
	return true;
}

namespace {

	std::string lower_ascii(std::string_view sv) {
		std::string out(sv);
		for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return out;
	}

	int find_header_col(const std::vector<std::string>& header, std::initializer_list<const char*> names) {
		for (std::size_t i = 0; i < header.size(); ++i) {
			const std::string h = lower_ascii(trim_ws(header[i]));
			for (const char* n : names) {
				if (h == n) return static_cast<int>(i);
			}
		}
		return -1;
	}

} // namespace

int AppController::importExpenses(const std::filesystem::path& csv_path) {
	std::ifstream in(csv_path);
	if (!in.is_open()) return -1;

	struct ColMap {
		int date{ 0 }, kind{ -1 }, cat{ 2 }, amount{ 3 }, currency{ 4 }, account{ 5 },
			toAccount{ -1 }, desc{ 6 };
		bool headerMode{ false };
	};

	std::string line;
	ColMap cm{};
	bool first = true;
	int imported = 0;

	auto field_at = [](const std::vector<std::string>& cols, int idx) -> std::string_view {
		if (idx < 0 || static_cast<std::size_t>(idx) >= cols.size()) return {};
		return cols[static_cast<std::size_t>(idx)];
	};

	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (trim_ws(line).empty()) continue;
		auto cols = split_csv_simple(line);
		if (cols.empty()) continue;

		if (first) {
			first = false;
			const int dCol = find_header_col(cols, { "date", "tanggal", "tgl", "day" });
			if (dCol >= 0) {
				cm.headerMode = true;
				cm.date = dCol;
				cm.kind = find_header_col(cols, { "kind", "type", "jenis", "entrykind" });
				cm.cat = find_header_col(cols, { "category", "kategori", "cat", "income_category" });
				cm.amount = find_header_col(cols, { "amount", "nominal", "total", "value", "sum" });
				cm.currency = find_header_col(cols, { "currency", "ccy", "currency_code", "curr" });
				cm.account = find_header_col(cols, { "account", "rekening", "acc", "wallet", "bank" });
				cm.toAccount = find_header_col(cols, { "to_account", "to", "destination", "tujuan", "account_to" });
				cm.desc = find_header_col(cols, { "description", "desc", "note", "notes", "memo", "keterangan" });
				if (cm.cat < 0) cm.cat = find_header_col(cols, { "category", "kategori", "cat" });
				if (cm.amount < 0) cm.amount = 3;
				continue; // header row consumed
			}
			// no header -> fall through, treat as data in new schema
		}

		const bool posNew = (!cm.headerMode && cols.size() >= 7);
		const bool posHasTo = (!cm.headerMode && cols.size() >= 8);
		const int amtCol = cm.headerMode ? cm.amount : (posNew ? 3 : 2);
		const int dateCol = cm.headerMode ? cm.date : 0;

		Expense e{};
		auto dt = parse_date_iso(field_at(cols, dateCol));
		auto amt = parse_amount_cents(field_at(cols, amtCol));
		if (!dt || !amt || *amt <= 0) continue;
		e.date = *dt;
		e.amountCents = *amt;

		if (posNew) {
			e.kind = parse_kind(cols[1]);
		}
		if (cm.headerMode && cm.kind >= 0) {
			e.kind = parse_kind(field_at(cols, cm.kind));
		}

		if (cm.headerMode) {
			if (e.kind == EntryKind::Transfer) {
				e.ec = ExpenseCategory::Miscellaneous;
			}
			else {
			const auto catSv = field_at(cols, cm.cat);
			if (e.kind == EntryKind::Income) {
				auto ic = parse_income_category(catSv);
				if (!ic) {
					// maybe column holds an expense category -> coerce to Other
					if (parse_category(catSv)) e.ic = IncomeCategory::Other;
					else continue;
				}
				else e.ic = *ic;
				e.ec = ExpenseCategory::Miscellaneous;
			}
			else {
				auto cat = parse_category(catSv);
				if (!cat) {
					if (auto ic = parse_income_category(catSv)) {
						e.kind = EntryKind::Income;
						e.ic = *ic;
						e.ec = ExpenseCategory::Miscellaneous;
					}
					else continue;
				}
				else e.ec = *cat;
			}
			const auto cur = trim_ws(field_at(cols, cm.currency));
			e.currency = cur.empty() ? std::string("IDR") : std::string(cur);
			e.account = std::string(trim_ws(field_at(cols, cm.account)));
			if (cm.toAccount >= 0) e.accountTo = std::string(trim_ws(field_at(cols, cm.toAccount)));
			e.description = std::string(trim_ws(field_at(cols, cm.desc)));
			}
		}
		else {
			// positional schemas
			if (cols.size() >= 7) {
				if (e.kind == EntryKind::Transfer) {
					e.ec = ExpenseCategory::Miscellaneous;
				}
				else if (e.kind == EntryKind::Income) {
					auto ic = parse_income_category(cols[2]);
					if (!ic) continue;
					e.ic = *ic;
					e.ec = ExpenseCategory::Miscellaneous;
				}
				else {
					auto cat = parse_category(cols[2]);
					if (!cat) continue;
					e.ec = *cat;
				}
				e.currency = std::string(trim_ws(cols[4]));
				if (e.currency.empty()) e.currency = "IDR";
				e.account = std::string(trim_ws(cols[5]));
				if (posHasTo) {
					e.accountTo = std::string(trim_ws(cols[6]));
					e.description = cols[7];
					for (std::size_t c = 8; c < cols.size(); ++c) {
						e.description += ',';
						e.description += cols[c];
					}
				}
				else {
					e.description = cols[6];
					for (std::size_t c = 7; c < cols.size(); ++c) {
						e.description += ',';
						e.description += cols[c];
					}
				}
			}
			else if (cols.size() >= 4) {
				auto cat = parse_category(cols[1]);
				if (!cat) continue;
				e.ec = *cat;
				e.description = cols[3];
				for (std::size_t c = 4; c < cols.size(); ++c) {
					e.description += ',';
					e.description += cols[c];
				}
			}
			else continue;
		}
		if (e.description.empty()) e.description = "-";

		items_.push_back(std::move(e));
		++imported;
	}
	if (imported > 0) ++revision_;
	return imported;
}

bool AppController::saveExpenses() const {
	std::error_code ec;
	if (csvPath_.has_parent_path()) {
		std::filesystem::create_directories(csvPath_.parent_path(), ec);
	}

	auto tmp = csvPath_;
	tmp += L".tmp";

	{
		std::ofstream out(tmp, std::ios::trunc);
		if (!out.is_open()) {
			return false;
		}
		out << "date,kind,category,amount,currency,account,to_account,description\n";
		for (const auto& e : items_) {
			out << format_date_iso(e.date) << ','
				<< kind_to_sv(e.kind) << ',';
			if (e.kind == EntryKind::Income) {
				out << income_category_to_sv(e.ic);
			}
			else {
				out << category_to_sv(e.ec);
			}
			out << ','
				<< format_cents_csv(e.amountCents) << ','
				<< escape_csv(e.currency) << ','
				<< escape_csv(e.account) << ','
				<< escape_csv(e.accountTo) << ','
				<< escape_csv(e.description) << '\n';
		}
		out.flush();
		if (!out) {
			std::filesystem::remove(tmp, ec);
			return false;
		}
	}

	std::filesystem::rename(tmp, csvPath_, ec);
	if (ec) {
		std::filesystem::remove(csvPath_, ec);
		ec.clear();
		std::filesystem::rename(tmp, csvPath_, ec);
		if (ec) {
			std::filesystem::remove(tmp, ec);
			return false;
		}
	}
	return true;
}