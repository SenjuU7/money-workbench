module;

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

module SenMoney.planning;

import SenMoney.expense;

namespace {

	int days_in_month_gregorian(int year, unsigned month) noexcept {
		static constexpr int mdays[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
		if (month == 2) {
			const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
			return leap ? 29 : 28;
		}
		if (month < 1 || month > 12) return 30;
		return mdays[month - 1];
	}

	// today + n months, hari di-clamp ke akhir bulan
	std::chrono::year_month_day add_months_clamped(
		std::chrono::year_month_day ymd, int months) {
		const int total = static_cast<int>(ymd.year()) * 12 + static_cast<unsigned>(ymd.month()) - 1 + months;
		const int ny = total / 12;
		const unsigned nm = static_cast<unsigned>(total % 12 + 1);
		const unsigned nd = std::min(static_cast<unsigned>(ymd.day()),
			static_cast<unsigned>(days_in_month_gregorian(ny, nm)));
		return { std::chrono::year{ ny }, std::chrono::month{ nm }, std::chrono::day{ nd } };
	}

} // namespace

NetWorthResult compute_net_worth(
	std::span<const Expense> items,
	std::span<const Account> accounts,
	std::chrono::sys_days today) {
	NetWorthResult res{};

	// Akun bernama kosong = konfigurasi bucket "Unassigned" (opening + currency
	// yang bisa diedit user). Bukan akun nyata: tidak masuk accIdx, opening-nya
	// masuk ke slot pseudo di akhir.
	std::vector<Account> real;
	real.reserve(accounts.size());
	const Account* pseudoCfg = nullptr;
	for (const auto& a : accounts) {
		if (normalized_key(a.name).empty()) {
			if (!pseudoCfg) pseudoCfg = &a;
		}
		else {
			real.push_back(a);
		}
	}
	const std::int64_t pseudoOpening = pseudoCfg ? pseudoCfg->openingCents : 0;
	const std::string pseudoCcy = pseudoCfg ? pseudoCfg->currency : std::string("IDR");

	if (real.empty() && pseudoCfg == nullptr && items.empty()) return res;

	// index akun berdasarkan nama ternormalisasi; index terakhir = Unassigned
	std::unordered_map<std::string, std::size_t> accIdx;
	for (std::size_t i = 0; i < real.size(); ++i) {
		accIdx[normalized_key(real[i].name)] = i;
	}
	constexpr std::size_t kUnassigned = static_cast<std::size_t>(-1);
	const std::size_t nAcc = real.size() + 1; // +1 unassigned

	struct Flow { std::chrono::sys_days day; std::int64_t cents; std::size_t acc; };
	std::vector<Flow> flows;
	flows.reserve(items.size());

	std::chrono::sys_days earliest = today;
	std::chrono::sys_days latest = today;
	bool haveTxn = false;
	for (const auto& e : items) {
		if (!e.date.ok()) continue;
		const std::chrono::sys_days d{ e.date };
		if (!haveTxn || d < earliest) earliest = d;
		if (d > latest) latest = d;
		haveTxn = true;
		const auto it = accIdx.find(normalized_key(e.account));
		const std::size_t srcSlot = (it == accIdx.end()) ? kUnassigned : it->second;
		if (e.kind == EntryKind::Transfer) {
			// Transfer: keluar dari akun sumber, masuk ke akun tujuan.
			// accountTo kosong/tak dikenal -> bucket Unassigned (konsisten
			// dengan akun sumber yang tak match).
			const auto itTo = accIdx.find(normalized_key(e.accountTo));
			const std::size_t dstSlot = (itTo == accIdx.end()) ? kUnassigned : itTo->second;
			if (dstSlot != srcSlot) {
				flows.push_back(Flow{ d, -e.amountCents, srcSlot });
				flows.push_back(Flow{ d, e.amountCents, dstSlot });
			}
			continue;
		}
		const std::int64_t signedCents = is_income(e) ? e.amountCents : -e.amountCents;
		flows.push_back(Flow{ d, signedCents, srcSlot });
	}

	// saldo per akun per hari: map<day, vector<delta per bucket>>
	std::map<std::chrono::sys_days, std::vector<std::int64_t>> daily;
	for (const auto& f : flows) {
		auto& v = daily[f.day];
		if (v.size() < nAcc) v.resize(nAcc, 0);
		const std::size_t slot = (f.acc == kUnassigned) ? real.size() : f.acc;
		v[slot] += f.cents;
	}

	// opening per bucket (sudah IDR); pseudo bucket pakai opening dari config
	std::vector<std::int64_t> bal(real.size() + 1, 0);
	for (std::size_t i = 0; i < real.size(); ++i) bal[i] = real[i].openingCents;
	bal[real.size()] = pseudoOpening;

	// mulai series sehari sebelum transaksi pertama agar opening terlihat
	std::chrono::sys_days cursor = haveTxn ? (earliest - std::chrono::days{ 1 }) : today;
	if (cursor > today) cursor = today;

	std::int64_t total = 0;
	for (std::int64_t b : bal) total += b;
	std::int64_t assigned = 0;
	for (std::size_t i = 0; i < real.size(); ++i) assigned += bal[i];

	// Bangun series harian dari cursor s/d tanggal transaksi terakhir —
	// transaksi ber-tanggal masa depan (mis. gaji terjadwal) tetap masuk
	// saldo akhir agar konsisten dengan metrik arus kas.
	for (auto d = cursor; d <= latest; d += std::chrono::days{ 1 }) {
		const auto it = daily.find(d);
		if (it != daily.end()) {
			for (std::size_t i = 0; i < nAcc; ++i) {
				bal[i] += it->second[i];
				total += it->second[i];
				if (i < real.size()) assigned += it->second[i];
			}
		}
		res.series.push_back(NetWorthPoint{ d, total, assigned });
	}

	// ringkasan saldo akun saat ini
	res.accounts.reserve(real.size() + 1);
	for (std::size_t i = 0; i < real.size(); ++i) {
		std::size_t cnt = 0;
		for (const auto& e : items) {
			if (e.date.ok() && normalized_key(e.account) == normalized_key(real[i].name)) ++cnt;
			else if (e.kind == EntryKind::Transfer && e.date.ok()
				&& normalized_key(e.accountTo) == normalized_key(real[i].name)) ++cnt;
		}
		res.accounts.push_back(AccountBalance{
			.name = real[i].name,
			.currency = real[i].currency,
			.openingCents = real[i].openingCents,
			.balanceCents = bal[i],
			.txnCount = cnt });
	}
	{
		std::size_t cnt = 0;
		for (const auto& e : items) {
			if (!e.date.ok()) continue;
			const bool srcUn = accIdx.find(normalized_key(e.account)) == accIdx.end();
			const bool dstUn = e.kind == EntryKind::Transfer
				&& !normalized_key(e.accountTo).empty()
				&& accIdx.find(normalized_key(e.accountTo)) == accIdx.end();
			if (srcUn || dstUn) ++cnt;
		}
		res.accounts.push_back(AccountBalance{
			.name = "Unassigned",
			.currency = pseudoCcy,
			.openingCents = pseudoOpening,
			.balanceCents = bal[real.size()],
			.txnCount = cnt });
	}
	res.unassignedCents = bal[real.size()];
	return res;
}

GoalEvaluation evaluate_goal(
	const SavingsGoal& goal,
	std::span<const Expense> items,
	std::chrono::sys_days today) {
	GoalEvaluation g{};
	if (goal.targetCents <= 0 || goal.savedCents < 0) return g;
	g.valid = true;
	g.progressPct = (goal.targetCents > 0)
		? (100.0 * static_cast<double>(goal.savedCents) / static_cast<double>(goal.targetCents))
		: 0.0;
	// Override manual: user bisa set laju tabung/bulan sendiri supaya
	// proyeksi sinkron dengan deadline yang diinginkan (berlaku juga saat
	// history kosong — tidak perlu transaksi sama sekali).
	if (goal.monthlySaveCents > 0) {
		g.monthlyNetCents = static_cast<double>(goal.monthlySaveCents);
	}

	// net per bulan kalender (skip transfer & bulan di masa depan —
	// transaksi terjadwal belum tentu terealisasi).
	const auto tdyYmd = std::chrono::year_month_day{ today };
	const int curKey = static_cast<int>(tdyYmd.year()) * 12 + static_cast<unsigned>(tdyYmd.month()) - 1;
	std::map<int, std::int64_t> monthNet; // key = year*12 + (month-1)
	for (const auto& e : items) {
		if (!e.date.ok() || e.kind == EntryKind::Transfer) continue;
		const int key = static_cast<int>(e.date.year()) * 12 + static_cast<unsigned>(e.date.month()) - 1;
		if (key > curKey) continue;
		monthNet[key] += is_income(e) ? e.amountCents : -e.amountCents;
	}
	if (monthNet.empty() && goal.monthlySaveCents <= 0) {
		g.monthsNeeded = -1;
		return g;
	}
	// Rata-rata laju tabung: bulan selesai dihitung penuh; bulan berjalan
	// di-annualize (net s.d. hari ini / fraksi bulan berjalan) supaya bulan
	// parsial tidak dianggap sebagai bulan penuh.
	double numer = 0.0;
	double denom = 0.0;
	bool haveCur = false;
	double curNet = 0.0;
	for (const auto& [k, v] : monthNet) {
		if (k == curKey) { haveCur = true; curNet = static_cast<double>(v); }
		else { numer += static_cast<double>(v); ++denom; }
	}
	if (haveCur) {
		const unsigned dim = static_cast<unsigned>(days_in_month_gregorian(
			static_cast<int>(tdyYmd.year()), static_cast<unsigned>(tdyYmd.month())));
		const double frac = std::clamp(
			static_cast<double>(static_cast<unsigned>(tdyYmd.day())) / static_cast<double>(dim),
			0.05, 1.0);
		numer += curNet / frac;
		denom += 1.0;
	}
	if (goal.monthlySaveCents <= 0) {
		g.monthlyNetCents = (denom > 0.0) ? numer / denom : 0.0;
	}

	const std::int64_t remaining = goal.targetCents - goal.savedCents;
	if (remaining <= 0) {
		g.monthsNeeded = 0;
		g.projectedDate = std::chrono::year_month_day{ today };
		g.onTrack = true;
		return g;
	}
	if (g.monthlyNetCents <= 0.0) {
		g.monthsNeeded = -1;
		g.onTrack = false;
		return g;
	}
	g.monthsNeeded = static_cast<int>(std::ceil(static_cast<double>(remaining) / g.monthlyNetCents));
	const auto ymd = std::chrono::year_month_day{ today };
	g.projectedDate = add_months_clamped(ymd, g.monthsNeeded);
	g.onTrack = !goal.deadline.ok() || (*g.projectedDate <= goal.deadline);
	return g;
}
