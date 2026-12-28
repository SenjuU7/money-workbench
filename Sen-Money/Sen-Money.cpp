// Sen-Money.cpp : Personal Expense Analytics Workbench (Win32/GDI + C++20 Modules)
//

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "framework.h"
#include "Sen-Money.h"

#include <objidl.h>
#include <gdiplus.h>
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <map>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <memory>
#include <numeric>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <wchar.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "gdiplus.lib")

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "uxtheme.lib")

import SenMoney.appController;
import SenMoney.expense;
import SenMoney.analytics;
import SenMoney.riskGuard;
import SenMoney.auditOps;
import SenMoney.forecast;
import SenMoney.planning;

#define MAX_LOADSTRING 100

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif

namespace {

	constexpr int ID_TAB_MAIN = 1000;
	constexpr int ID_CMB_FILTER = 1001;
	constexpr int ID_CMB_MONTH = 1002;
	constexpr int ID_CMB_PRESET = 1003;
	constexpr int ID_EDT_SEARCH = 1004;
	constexpr int ID_CMB_CATEGORY = 1005;
	constexpr int ID_EDT_AMOUNT = 1006;
	constexpr int ID_EDT_DATE = 1007;
	constexpr int ID_EDT_DESC = 1008;
	constexpr int ID_BTN_ADD = 1009;
	constexpr int ID_BTN_UPDATE = 1010;
	constexpr int ID_BTN_CANCEL = 1011;
	constexpr int ID_BTN_DELETE = 1012;
	constexpr int ID_BTN_UNDO = 1013;
	constexpr int ID_BTN_REDO = 1014;
	constexpr int ID_BTN_SAVE = 1015;
	constexpr int ID_BTN_RELOAD = 1016;
	constexpr int ID_BTN_EXPORT = 1017;
	constexpr int ID_CHK_CHART_F = 1018;
	constexpr int ID_CMB_ANOMALY = 1019;
	constexpr int ID_EDT_BUDGET = 1020;
	constexpr int ID_BTN_SAVE_BGT = 1021;
	constexpr int ID_EDT_CUT_PCT = 1022;
	constexpr int ID_EDT_RECURRING = 1023;
	constexpr int ID_BTN_SIM_APPLY = 1024;
	constexpr int ID_LV_EXPENSES = 1025;
	constexpr int ID_LV_OUTLIERS = 1026;
	constexpr int ID_LV_METRICS = 1027;
	constexpr int ID_PNL_KPI = 1028;
	constexpr int ID_PNL_CHART = 1029;
	constexpr int ID_PNL_TREND = 1030;
	constexpr int ID_PNL_PARETO = 1031;
	constexpr int ID_PNL_HEATMAP = 1032;
	constexpr int ID_PNL_BUDGET = 1033;
	constexpr int ID_STATUS_BAR = 1034;
	constexpr int ID_CMB_KIND = 1035;
	constexpr int ID_EDT_CURRENCY = 1036;
	constexpr int ID_EDT_ACCOUNT = 1037;
	constexpr int ID_CMB_INCAT = 1038;
	constexpr int ID_LV_RECURRING = 1039;
	constexpr int ID_LV_DECOMP = 1040;
	constexpr int ID_LV_TAGS = 1041;
	constexpr int ID_PNL_INSIGHTS = 1042;
	constexpr int ID_BTN_IMPORT = 1043;
	constexpr int ID_BTN_RESET = 1061;
	constexpr int ID_BTN_SPLIT = 1062;
	constexpr int ID_BTN_PDF = 1063;
	constexpr int ID_BTN_GOAL_EDIT = 1064;
	constexpr int ID_EDT_DATE_FROM = 1044;
	constexpr int ID_EDT_DATE_TO = 1045;
	constexpr int ID_PNL_NETWORTH = 1046;
	constexpr int ID_PNL_CHART_NW = 1047;
	constexpr int ID_LV_RECENT = 1067;
	constexpr int ID_PNL_DASH = 1069;
	constexpr int ID_LV_CASHFLOW = 1070;
	constexpr int ID_EDT_GOAL_SAVEMO = 1072;
	constexpr int ID_EDT_ACCOUNT_TO = 1073;
	constexpr int ID_LV_ACCOUNTS = 1048;
	constexpr int ID_EDT_ACC_NAME = 1049;
	constexpr int ID_EDT_ACC_OPEN = 1050;
	constexpr int ID_EDT_ACC_CCY = 1051;
	constexpr int ID_BTN_ACC_ADD = 1052;
	constexpr int ID_BTN_ACC_DEL = 1053;
	constexpr int ID_BTN_ACC_EDIT = 1065;
	constexpr int ID_EDT_ACC_CUR = 1066;
	constexpr int ID_LV_GOALS = 1054;
	constexpr int ID_EDT_GOAL_NAME = 1055;
	constexpr int ID_EDT_GOAL_TARGET = 1056;
	constexpr int ID_EDT_GOAL_SAVED = 1057;
	constexpr int ID_EDT_GOAL_DEADLINE = 1058;
	constexpr int ID_BTN_GOAL_ADD = 1059;
	constexpr int ID_BTN_GOAL_DEL = 1060;
	constexpr int IDM_CTX_EDIT = 2001;
	constexpr int IDM_CTX_DUP = 2002;
	constexpr int IDM_CTX_DEL = 2003;
	constexpr int IDM_CTX_SETCAT = 2004;
	constexpr int IDM_CTX_SETACC = 2005;

	struct Theme {
		COLORREF bgApp{};
		COLORREF bgCard{};
		COLORREF bgEdit{};
		COLORREF border{};
		COLORREF textMain{};
		COLORREF textMuted{};
		COLORREF track{};
		HBRUSH brApp{};
		HBRUSH brCard{};
		HBRUSH brEdit{};

		void apply() {
			bgApp = RGB(241, 245, 249);
			bgCard = RGB(255, 255, 255);
			bgEdit = RGB(255, 255, 255);
			border = RGB(203, 213, 225);
			textMain = RGB(15, 23, 42);
			textMuted = RGB(71, 85, 105);
			track = RGB(226, 232, 240);
			if (brApp)  DeleteObject(brApp);
			if (brCard) DeleteObject(brCard);
			if (brEdit) DeleteObject(brEdit);
			brApp = CreateSolidBrush(bgApp);
			brCard = CreateSolidBrush(bgCard);
			brEdit = CreateSolidBrush(bgEdit);
		}
	};

	struct UiHandles {
		HFONT fontBody{};
		HFONT fontBold{};
		HFONT fontKpi{};
		Theme theme{};

		HWND kpiPanel{};
		HWND tab{};

		HWND lblFilter{};
		HWND filter{};
		HWND lblMonth{};
		HWND month{};
		HWND lblPreset{};
		HWND preset{};
		HWND lblSearch{};
		HWND search{};
		HWND lblDateFrom{};
		HWND edtFrom{};
		HWND lblDateTo{};
		HWND edtTo{};
		HWND chartFiltered{};

		HWND lblCategory{};
		HWND category{};
		HWND lblKind{};
		HWND kind{};
		HWND lblInCat{};
		HWND inCat{};
		HWND lblCurrency{};
		HWND currency{};
		HWND lblAccount{};
		HWND account{};
		HWND lblToAcc{};
		HWND toAccount{};
		HWND lblAmount{};
		HWND amount{};
		HWND lblDate{};
		HWND date{};
		HWND lblDesc{};
		HWND desc{};

		HWND btnAdd{};
		HWND btnUpdate{};
		HWND btnCancel{};
		HWND btnDelete{};
		HWND btnUndo{};
		HWND btnRedo{};
		HWND btnSave{};
		HWND btnReload{};
		HWND btnExport{};
		HWND btnImport{};
		HWND btnReset{};
		HWND btnSplit{};
		HWND btnPdf{};

		// Tab 0: Ledger & Chart
		HWND listExpenses{};
		HWND chartCategory{};

		// Tab 1: Trend & Anomaly
		HWND lblAnomaly{};
		HWND anomalyMode{};
		HWND trendChart{};
		HWND listOutliers{};

		// Tab 2: Breakdown & Pareto
		HWND listMetrics{};
		HWND paretoChart{};

		// Tab 3: Budget, Heatmap & What-If
		HWND budgetPanel{};
		HWND heatmapPanel{};

		// Tab 4: Insights
		HWND insightsPanel{};
		HWND lblRecRules{};
		HWND listRecurring{};
		HWND lblDecompOut{};
		HWND listDecomp{};
		HWND lblTagDrift{};
		HWND listTags{};
		HWND lblBudget{};
		HWND edtBudget{};
		HWND btnSaveBudget{};
		HWND lblCutPct{};
		HWND edtCutPct{};
		HWND lblRecurring{};
		HWND edtRecurring{};
		HWND btnSimApply{};

		// Tab 5: Net Worth
		HWND netWorthPanel{};
		HWND dashboardPanel{};
		HWND lblRecent{};
		HWND listRecent{};
		HWND chartNetWorth{};
		HWND listAccounts{};
		HWND lblAccName{};
		HWND edtAccName{};
		HWND lblAccOpen{};
		HWND edtAccOpen{};
		HWND lblAccCur{};
		HWND edtAccCur{};
		HWND lblAccCcy{};
		HWND edtAccCcy{};
		HWND btnAccAdd{};
		HWND btnAccEdit{};
		HWND btnAccDel{};

		// Tab 6: Planning (Goals + Cash Flow)
		HWND lblGoalHdr{};
		HWND listGoals{};
		HWND lblGoalName{};
		HWND edtGoalName{};
		HWND lblGoalTarget{};
		HWND edtGoalTarget{};
		HWND lblGoalSaved{};
		HWND edtGoalSaved{};
		HWND lblGoalDeadline{};
		HWND edtGoalDeadline{};
		HWND lblGoalSaveMo{};
		HWND edtGoalSaveMo{};
		HWND btnGoalAdd{};
		HWND btnGoalEdit{};
		HWND btnGoalDel{};
		HWND lblCfHdr{};
		HWND listCashflow{};

		HWND tooltip{};
		HWND status{};
	};

	constexpr int IDT_SEARCH_DEBOUNCE = 2001;

	constexpr const wchar_t* kCategories[] = {
		L"Food", L"Transportation", L"Entertainment",
		L"Utilities", L"Healthcare", L"Education", L"Miscellaneous"
	};

	constexpr const wchar_t* kIncomeCategories[] = {
		L"Salary", L"Business", L"Investment", L"Gift", L"Other"
	};

	struct AppRuntime {
		std::unique_ptr<AppController> controller;
		UiHandles ui{};
		std::vector<std::vector<Expense>> undoStack{};
		std::vector<std::vector<Expense>> redoStack{};
		std::vector<Expense> lastSavedSnapshot{};
		std::vector<std::size_t> visibleIndices{};
		std::vector<Expense> filteredItems{};
		std::vector<MonthBucket> monthBuckets{};
		std::vector<OutlierEntry> outliers{};
		std::vector<DecomposedOutlier> decompOutliers{};
		WorkbenchSnapshot snapshot{};
		std::int64_t budgetsCents[std::size(kCategories)]{
			15000000, 8000000, 5000000, 10000000, 7500000, 9000000, 5000000
		};
		std::int64_t cashBufferCents{ 250000000 };
		double simCutPct{ 15.0 };
		std::int64_t simRecurringCents{ 0 };
		ExpenseCategory simTargetCat{ ExpenseCategory::Food };
		bool simActive{ false };
		AnomalyMode anomalyMode{ AnomalyMode::ZScore };
		FilterPreset filterPreset{ FilterPreset::None };
		int activeTab{ 0 };
		int filterSel{ 0 };
		int monthSel{ 0 };
		bool chartUseFiltered{ true };
		std::wstring searchQuery{};
		int sortCol{ 0 };
		bool sortAsc{ false };
		bool dirty{ false };
		std::optional<std::size_t> editingIndex{};
		std::optional<std::size_t> editingGoal{};
		std::optional<std::size_t> editingAccount{};
		std::int64_t filteredTotalCents{ 0 };
		std::int64_t filteredIncomeCents{ 0 };
		std::optional<std::filesystem::file_time_type> lastCsvMtime{};
		int lastTooltipRow{ -1 };
		std::size_t buildSig{ ~std::size_t{ 0 } };
		std::unordered_map<std::string, std::int64_t> fxMicros{}; // currency code -> microsPerIdr
		std::vector<Account> accounts{};
		std::vector<SavingsGoal> goals{};
		NetWorthResult netWorth{};
		std::vector<MonthlyCashFlow> cashflow{};
		std::optional<std::chrono::year_month_day> dateFrom{};
		std::optional<std::chrono::year_month_day> dateTo{};
		int auxRevision{ 0 };
		std::string descComplSig{};
		std::string accComplSig{};
		HWND mainHwnd{};
		HINSTANCE hInstance{};
	};

	AppRuntime g_app{};

	constexpr COLORREF kPalette[] = {
		RGB(37, 99, 235),
		RGB(13, 148, 136),
		RGB(217, 119, 6),
		RGB(79, 70, 229),
		RGB(220, 38, 38),
		RGB(2, 132, 199),
		RGB(100, 116, 139)
	};

	std::string wide_to_utf8(std::wstring_view ws) {
		if (ws.empty()) return {};
		const int len = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
		if (len <= 0) return {};
		std::string out(static_cast<std::size_t>(len), '\0');
		WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), len, nullptr, nullptr);
		return out;
	}

	std::wstring utf8_to_wide(std::string_view s) {
		if (s.empty()) return {};
		const int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
		if (len <= 0) return {};
		std::wstring out(static_cast<std::size_t>(len), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
		return out;
	}

	std::wstring to_lower_w(std::wstring_view s) {
		std::wstring out(s);
		for (wchar_t& ch : out) ch = static_cast<wchar_t>(towlower(ch));
		return out;
	}

	std::wstring get_window_text_w(HWND hwnd) {
		const int len = GetWindowTextLengthW(hwnd);
		if (len <= 0) return {};
		std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
		const int copied = GetWindowTextW(hwnd, buf.data(), len + 1);
		buf.resize(static_cast<std::size_t>(copied > 0 ? copied : 0));
		return buf;
	}

	std::optional<std::chrono::year_month_day> parse_date_w(std::wstring_view ws) {
		if (ws.size() != 10 || ws[4] != L'-' || ws[7] != L'-') return std::nullopt;
		auto parse_int = [](std::wstring_view part, int& out) -> bool {
			if (part.empty()) return false;
			int val = 0;
			for (wchar_t ch : part) {
				if (ch < L'0' || ch > L'9') return false;
				val = val * 10 + static_cast<int>(ch - L'0');
			}
			out = val;
			return true;
			};
		int y = 0, m = 0, d = 0;
		if (!parse_int(ws.substr(0, 4), y) || !parse_int(ws.substr(5, 2), m) || !parse_int(ws.substr(8, 2), d)) {
			return std::nullopt;
		}
		std::chrono::year_month_day ymd{
			std::chrono::year{ y },
			std::chrono::month{ static_cast<unsigned>(m) },
			std::chrono::day{ static_cast<unsigned>(d) }
		};
		return ymd.ok() ? std::optional{ ymd } : std::nullopt;
	}

	std::wstring format_date_w(std::chrono::year_month_day ymd) {
		wchar_t buf[16]{};
		swprintf_s(buf, L"%04d-%02u-%02u",
			static_cast<int>(ymd.year()),
			static_cast<unsigned>(ymd.month()),
			static_cast<unsigned>(ymd.day()));
		return buf;
	}

	std::wstring format_cents_w(std::int64_t cents) {
		const bool neg = cents < 0;
		const std::uint64_t absC = neg ? static_cast<std::uint64_t>(-cents) : static_cast<std::uint64_t>(cents);
		const std::uint64_t whole = absC / 100;
		const std::uint64_t rem = absC % 100;

		std::wstring wholeStr = std::to_wstring(whole);
		std::wstring grouped;
		for (std::size_t i = 0; i < wholeStr.size(); ++i) {
			if (i > 0 && (wholeStr.size() - i) % 3 == 0) grouped.push_back(L',');
			grouped.push_back(wholeStr[i]);
		}
		wchar_t tail[8]{};
		swprintf_s(tail, L".%02llu", static_cast<unsigned long long>(rem));
		return (neg ? L"-" : L"") + grouped + tail;
	}

	// Format compact untuk IDR: 1.2M / 850K / 940 — dipakai label proyeksi.
	std::wstring format_compact_idr_w(double idr) {
		wchar_t buf[24]{};
		if (idr >= 1e6) swprintf_s(buf, L"%.1fM", idr / 1e6);
		else if (idr >= 1e3) swprintf_s(buf, L"%.0fK", idr / 1e3);
		else swprintf_s(buf, L"%.0f", idr);
		return buf;
	}

	// Isi rounded-rect (pill) — bar chart lebih modern daripada kotak tajam.
	void fill_rounded_rect(HDC hdc, int l, int t, int r, int b, int radius, COLORREF color) {
		if (r <= l || b <= t) return;
		const int rad = std::min(radius, std::min(r - l, b - t) / 2);
		if (rad <= 0) {
			HBRUSH br = CreateSolidBrush(color);
			RECT rc{ l, t, r, b };
			FillRect(hdc, &rc, br);
			DeleteObject(br);
			return;
		}
		HBRUSH br = CreateSolidBrush(color);
		HGDIOBJ ob = SelectObject(hdc, br);
		HGDIOBJ op = SelectObject(hdc, GetStockObject(NULL_PEN));
		RoundRect(hdc, l, t, r, b, rad * 2, rad * 2);
		SelectObject(hdc, op);
		SelectObject(hdc, ob);
		DeleteObject(br);
	}

	ULONG_PTR g_gdiplusToken = 0;

	// Garis anti-aliased via GDI+ — GDI LineTo/Polyline terlihat "bergerigi".
	void draw_smooth_polyline(HDC hdc, const std::vector<POINT>& pts, COLORREF col, float width) {
		if (pts.size() < 2) return;
		Gdiplus::Graphics gfx(hdc);
		gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		gfx.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		std::vector<Gdiplus::Point> gp;
		gp.reserve(pts.size());
		for (const auto& p : pts) gp.emplace_back(p.x, p.y);
		Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(col), GetGValue(col), GetBValue(col)), width);
		gfx.DrawLines(&pen, gp.data(), static_cast<int>(gp.size()));
	}

	// Polygon isi anti-aliased (area chart).
	void fill_smooth_polygon(HDC hdc, const std::vector<POINT>& pts, COLORREF col) {
		if (pts.size() < 3) return;
		Gdiplus::Graphics gfx(hdc);
		gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		gfx.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		std::vector<Gdiplus::Point> gp;
		gp.reserve(pts.size());
		for (const auto& p : pts) gp.emplace_back(p.x, p.y);
		Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(col), GetGValue(col), GetBValue(col)));
		gfx.FillPolygon(&br, gp.data(), static_cast<int>(gp.size()));
	}

	// Reformat ribuan live. Murni digit -> langsung dikelompokkan.
	// Input dengan '.' (desimal US) atau ',' desimal (ekor 1-2 digit) dibiarkan.
	// ',' yang ternyata pemisah ribuan salah tempat (mis. "25,0005") dibersihkan lalu dikelompokkan ulang.
	std::optional<std::wstring> regroup_digits_w(std::wstring_view ws) {
		auto group = [](std::wstring_view digits) -> std::wstring {
			std::wstring d(digits);
			std::size_t first = d.find_first_not_of(L'0');
			if (first == std::wstring::npos) d = L"0";
			else if (first > 0) d.erase(0, first);
			std::wstring out;
			const std::size_t n = d.size();
			for (std::size_t i = 0; i < n; ++i) {
				if (i > 0 && (n - i) % 3 == 0) out.push_back(L',');
				out.push_back(d[i]);
			}
			return out;
		};
		if (ws.empty()) return std::nullopt;

		bool allDigits = true;
		for (wchar_t ch : ws) if (ch < L'0' || ch > L'9') { allDigits = false; break; }
		if (allDigits) return group(ws);

		if (ws.find(L'.') != std::wstring_view::npos) return std::nullopt; // ada desimal US → hormati input

		const std::size_t commas = static_cast<std::size_t>(std::count(ws.begin(), ws.end(), L','));
		if (commas == 0) return std::nullopt;
		const std::size_t lastComma = ws.find_last_of(L',');
		const std::size_t tailLen = ws.size() - lastComma - 1;
		if (commas == 1 && tailLen >= 1 && tailLen <= 2) return std::nullopt; // koma desimal → hormati
		if (tailLen == 0) return std::nullopt; // koma di akhir → user sedang ketik desimal

		std::wstring digits;
		digits.reserve(ws.size());
		for (wchar_t ch : ws) {
			if (ch >= L'0' && ch <= L'9') digits.push_back(ch);
			else if (ch != L',') return std::nullopt;
		}
		if (digits.empty()) return std::nullopt;
		return group(digits);
	}

	// Live-regroup ribuan pada EDIT control dengan caret preservation.
	// Dipakai form utama maupun dialog aux (Split).
	void regroup_edit_live(HWND editCtl) {
		const std::wstring cur = get_window_text_w(editCtl);
		if (auto rg = regroup_digits_w(cur); rg && *rg != cur) {
			const DWORD sel = static_cast<DWORD>(SendMessageW(editCtl, EM_GETSEL, 0, 0));
			const int caret = static_cast<int>(LOWORD(sel));
			int digitsBefore = 0;
			for (int i = 0; i < caret && i < static_cast<int>(cur.size()); ++i) {
				if (cur[static_cast<std::size_t>(i)] >= L'0' && cur[static_cast<std::size_t>(i)] <= L'9') ++digitsBefore;
			}
			SetWindowTextW(editCtl, rg->c_str());
			int pos = 0, seen = 0;
			while (pos < static_cast<int>(rg->size()) && seen < digitsBefore) {
				if ((*rg)[static_cast<std::size_t>(pos)] >= L'0' && (*rg)[static_cast<std::size_t>(pos)] <= L'9') ++seen;
				++pos;
			}
			SendMessageW(editCtl, EM_SETSEL, pos, pos);
		}
	}

	// Normalisasi input nominal user ke bentuk kanonik "digits[.decimals]".
	// Menerima: 25000 | 25000.50 | 25.000,50 | 25,000.50 | 25000,50 | 25 000
	std::optional<std::wstring> normalize_amount_user(std::wstring_view ws) {
		std::wstring s;
		s.reserve(ws.size());
		for (wchar_t ch : ws) {
			if ((ch >= L'0' && ch <= L'9') || ch == L'.' || ch == L',') {
				s.push_back(ch);
			}
			else if (ch == L' ' || ch == 0x00A0 || ch == 0x202F || ch == L'\'') {
				continue;
			}
			else {
				return std::nullopt;
			}
		}
		if (s.empty()) return std::nullopt;

		int dots = 0, commas = 0;
		for (wchar_t ch : s) {
			dots += (ch == L'.');
			commas += (ch == L',');
		}

		std::wstring norm;
		norm.reserve(s.size());
		if (dots > 0 && commas > 0) {
			// Kedua pemisah ada: yang paling kanan = desimal, lainnya = ribuan.
			const std::size_t decPos = std::max(s.find_last_of(L'.'), s.find_last_of(L','));
			const wchar_t decCh = s[decPos];
			for (std::size_t i = 0; i < s.size(); ++i) {
				const wchar_t ch = s[i];
				if (i == decPos) norm.push_back(L'.');
				else if (ch == decCh || ch == L'.' || ch == L',') continue;
				else norm.push_back(ch);
			}
		}
		else if (dots + commas > 0) {
			const wchar_t sep = (dots > 0) ? L'.' : L',';
			const int cnt = dots + commas;
			const std::size_t sepPos = s.find_last_of(sep);
			const std::size_t tailLen = s.size() - sepPos - 1;
			// Desimal hanya jika tepat 1-2 digit di ekor; 3+ digit = pemisah ribuan.
			if (cnt == 1 && tailLen >= 1 && tailLen <= 2) {
				for (wchar_t ch : s) norm.push_back(ch == sep ? L'.' : ch);
			}
			else {
				for (wchar_t ch : s) if (ch != sep) norm.push_back(ch);
			}
		}
		else {
			norm = s;
		}

		bool hasDigit = false;
		for (wchar_t ch : norm) {
			if (ch >= L'0' && ch <= L'9') hasDigit = true;
			else if (ch != L'.') return std::nullopt;
		}
		if (!hasDigit) return std::nullopt;
		if (norm.find(L'.') != norm.find_last_of(L'.')) return std::nullopt; // titik ganda
		return norm;
	}

	std::optional<double> parse_amount_user(std::wstring_view ws) {
		const auto norm = normalize_amount_user(ws);
		if (!norm) return std::nullopt;
		wchar_t* endPtr = nullptr;
		const double v = std::wcstod(norm->c_str(), &endPtr);
		if (endPtr == norm->c_str() || *endPtr != L'\0' || !std::isfinite(v)) return std::nullopt;
		return v;
	}

	std::wstring_view category_to_wide(ExpenseCategory ec) noexcept {
		const auto idx = static_cast<std::size_t>(ec);
		return (idx < std::size(kCategories)) ? kCategories[idx] : L"Miscellaneous";
	}

	std::wstring entry_category_wide(const Expense& e) {
		if (e.kind == EntryKind::Transfer) return L"Transfer";
		if (is_income(e)) {
			const auto ii = static_cast<std::size_t>(e.ic);
			return std::wstring((ii < std::size(kIncomeCategories)) ? kIncomeCategories[ii] : L"Other");
		}
		return std::wstring(category_to_wide(e.ec));
	}

	std::filesystem::path default_csv_path() {
		wchar_t appData[MAX_PATH]{};
		const DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
		if (n > 0 && n < MAX_PATH) {
			return std::filesystem::path{ appData } / L"Sen-Money" / L"expenses.csv";
		}
		wchar_t exeBuf[MAX_PATH]{};
		const DWORD m = GetModuleFileNameW(nullptr, exeBuf, MAX_PATH);
		if (m == 0 || m >= MAX_PATH) return std::filesystem::path{ L"expenses.csv" };
		return std::filesystem::path{ exeBuf }.parent_path() / L"expenses.csv";
	}

	std::filesystem::path budget_csv_path(const std::filesystem::path& csvPath) {
		return csvPath.parent_path() / L"budgets.csv";
	}

	std::optional<std::filesystem::file_time_type> read_mtime(const std::filesystem::path& p) {
		std::error_code ec;
		if (!std::filesystem::exists(p, ec)) return std::nullopt;
		auto ft = std::filesystem::last_write_time(p, ec);
		return ec ? std::nullopt : std::optional{ ft };
	}

	void load_budgets_csv(AppRuntime& app) {
		if (!app.controller) return;
		const auto bp = budget_csv_path(app.controller->csvPath());
		std::ifstream in(bp);
		if (!in.is_open()) return;
		std::string line;
		while (std::getline(in, line)) {
			const auto comma = line.find(',');
			if (comma == std::string::npos) continue;
			const std::string cat = line.substr(0, comma);
			const double val = std::strtod(line.substr(comma + 1).c_str(), nullptr);
			for (std::size_t i = 0; i < std::size(kCategories); ++i) {
				if (cat == wide_to_utf8(kCategories[i])) {
					app.budgetsCents[i] = double_to_cents(val);
				}
			}
		}
	}

	bool save_budgets_csv(const AppRuntime& app) {
		if (!app.controller) return false;
		const auto bp = budget_csv_path(app.controller->csvPath());
		std::ofstream out(bp, std::ios::trunc);
		if (!out.is_open()) return false;
		out << "category,monthly_budget\n";
		for (std::size_t i = 0; i < std::size(kCategories); ++i) {
			out << wide_to_utf8(kCategories[i]) << ',' << cents_to_double(app.budgetsCents[i]) << '\n';
		}
		return static_cast<bool>(out);
	}

	std::filesystem::path accounts_csv_path(const std::filesystem::path& csvPath) {
		return csvPath.parent_path() / L"accounts.csv";
	}
	std::filesystem::path goals_csv_path(const std::filesystem::path& csvPath) {
		return csvPath.parent_path() / L"goals.csv";
	}

	std::string csv_field(const std::string& s) {
		if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
		std::string out = "\"";
		for (char c : s) { if (c == '"') out += "\"\""; out.push_back(c); }
		out += '"';
		return out;
	}

	std::optional<std::chrono::year_month_day> parse_ymd_iso(const std::string& s) {
		if (s.size() != 10 || s[4] != '-' || s[7] != '-') return std::nullopt;
		const int y = std::atoi(s.substr(0, 4).c_str());
		const int m = std::atoi(s.substr(5, 2).c_str());
		const int d = std::atoi(s.substr(8, 2).c_str());
		std::chrono::year_month_day ymd{ std::chrono::year{ y }, std::chrono::month{ static_cast<unsigned>(m) }, std::chrono::day{ static_cast<unsigned>(d) } };
		return ymd.ok() ? std::optional{ ymd } : std::nullopt;
	}

	std::string ymd_to_iso(std::chrono::year_month_day ymd) {
		char buf[16]{};
		std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u",
			static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
		return buf;
	}

	void load_accounts_csv(AppRuntime& app) {
		app.accounts.clear();
		if (!app.controller) return;
		std::ifstream in(accounts_csv_path(app.controller->csvPath()));
		std::string line;
		bool first = true;
		while (in.is_open() && std::getline(in, line)) {
			if (first) { first = false; if (line.starts_with("name,")) continue; }
			std::vector<std::string> cols;
			std::string cur; bool q = false;
			for (std::size_t i = 0; i < line.size(); ++i) {
				const char c = line[i];
				if (c == '"') {
					if (q && i + 1 < line.size() && line[i + 1] == '"') { cur.push_back('"'); ++i; }
					else q = !q;
				}
				else if (c == ',' && !q) { cols.push_back(std::move(cur)); cur.clear(); }
				else cur.push_back(c);
			}
			cols.push_back(std::move(cur));
			if (cols.size() < 3) continue;
			Account a{};
			a.name = cols[0];
			a.currency = cols[1].empty() ? "IDR" : cols[1];
			a.openingCents = double_to_cents(std::strtod(cols[2].c_str(), nullptr));
			app.accounts.push_back(std::move(a));
		}
		// Baris nama kosong = konfigurasi bucket "Unassigned" — invariant:
		// tepat SATU baris pseudo dan selalu di akhir app.accounts, agar index
		// baris listview (netWorth.accounts = real + pseudo) == index app.accounts.
		std::stable_partition(app.accounts.begin(), app.accounts.end(),
			[](const Account& a) { return a.name.find_first_not_of(" \t") != std::string::npos; });
		auto pseudoIt = std::find_if(app.accounts.begin(), app.accounts.end(),
			[](const Account& a) { return a.name.find_first_not_of(" \t") == std::string::npos; });
		if (pseudoIt != app.accounts.end()) {
			// Buang pseudo ganda — hanya yang pertama yang dipakai compute_net_worth.
			app.accounts.erase(std::remove_if(std::next(pseudoIt), app.accounts.end(),
				[](const Account& a) { return a.name.find_first_not_of(" \t") == std::string::npos; }),
				app.accounts.end());
		}
		else {
			app.accounts.push_back(Account{});
		}
	}

	bool save_accounts_csv(const AppRuntime& app) {
		if (!app.controller) return false;
		std::ofstream out(accounts_csv_path(app.controller->csvPath()), std::ios::trunc);
		if (!out.is_open()) return false;
		out << "name,currency,opening_balance\n";
		for (const auto& a : app.accounts) {
			out << csv_field(a.name) << ',' << csv_field(a.currency) << ','
				<< cents_to_double(a.openingCents) << '\n';
		}
		return static_cast<bool>(out);
	}

	// Auto-register akun yang muncul di field account transaksi tapi belum ada
	// di accounts.csv — supaya tab Net Worth tidak menumpuk semuanya ke
	// "Unassigned". Akun baru disisipkan SEBELUM entri pseudo (nama kosong).
	void sync_accounts_from_transactions(AppRuntime& app) {
		if (!app.controller) return;
		std::unordered_set<std::string> have;
		for (const auto& a : app.accounts) have.insert(normalized_key(a.name));

		auto ins = std::find_if(app.accounts.begin(), app.accounts.end(),
			[](const Account& a) { return a.name.find_first_not_of(" \t") == std::string::npos; });
		if (ins == app.accounts.end()) ins = app.accounts.end();
		const auto insIdx = static_cast<std::size_t>(std::distance(app.accounts.begin(), ins));
		std::size_t inserted = 0;
		bool added = false;
		for (const auto& e : app.controller->items()) {
			// Scan account sumber DAN accountTo (tujuan transfer).
			for (const std::string* accPtr : { &e.account, &e.accountTo }) {
				std::string acc = *accPtr;
				const auto b = acc.find_first_not_of(" \t");
				if (b == std::string::npos) continue;
				acc = acc.substr(b, acc.find_last_not_of(" \t") - b + 1);
				const std::string key = normalized_key(acc);
				if (key.empty() || !have.insert(key).second) continue;
				Account a{};
				a.name = acc;
				a.currency = e.currency.empty() ? "IDR" : e.currency;
				a.openingCents = 0;
				ins = std::next(app.accounts.insert(ins, std::move(a)));
				// Geser editingAccount bila insert terjadi sebelum posisinya.
				if (app.editingAccount && *app.editingAccount >= insIdx + inserted) ++(*app.editingAccount);
				++inserted;
				added = true;
			}
		}
		if (added) save_accounts_csv(app);
	}

	void load_goals_csv(AppRuntime& app) {
		app.goals.clear();
		if (!app.controller) return;
		std::ifstream in(goals_csv_path(app.controller->csvPath()));
		if (!in.is_open()) return;
		std::string line;
		bool first = true;
		while (std::getline(in, line)) {
			if (first) { first = false; if (line.starts_with("name,")) continue; }
			std::vector<std::string> cols;
			std::string cur; bool q = false;
			for (std::size_t i = 0; i < line.size(); ++i) {
				const char c = line[i];
				if (c == '"') {
					if (q && i + 1 < line.size() && line[i + 1] == '"') { cur.push_back('"'); ++i; }
					else q = !q;
				}
				else if (c == ',' && !q) { cols.push_back(std::move(cur)); cur.clear(); }
				else cur.push_back(c);
			}
			cols.push_back(std::move(cur));
			if (cols.size() < 3) continue;
			SavingsGoal g{};
			g.name = cols[0];
			g.targetCents = double_to_cents(std::strtod(cols[1].c_str(), nullptr));
			g.savedCents = double_to_cents(std::strtod(cols[2].c_str(), nullptr));
			if (cols.size() > 3 && !cols[3].empty()) {
				if (auto d = parse_ymd_iso(cols[3])) g.deadline = *d;
			}
			if (cols.size() > 4 && !cols[4].empty()) {
				g.monthlySaveCents = double_to_cents(std::strtod(cols[4].c_str(), nullptr));
				if (g.monthlySaveCents < 0) g.monthlySaveCents = 0;
			}
			if (g.name.empty() || g.targetCents <= 0) continue;
			app.goals.push_back(std::move(g));
		}
	}

	bool save_goals_csv(const AppRuntime& app) {
		if (!app.controller) return false;
		std::ofstream out(goals_csv_path(app.controller->csvPath()), std::ios::trunc);
		if (!out.is_open()) return false;
		out << "name,target,saved,deadline,save_mo\n";
		for (const auto& g : app.goals) {
			out << csv_field(g.name) << ','
				<< cents_to_double(g.targetCents) << ','
				<< cents_to_double(g.savedCents) << ',';
			if (g.deadline.ok()) out << ymd_to_iso(g.deadline);
			out << ',' << cents_to_double(g.monthlySaveCents) << '\n';
		}
		return static_cast<bool>(out);
	}

	std::vector<Expense> take_snapshot(const AppController& ctrl) {
		const auto sp = ctrl.items();
		return std::vector<Expense>(sp.begin(), sp.end());
	}

	void restore_snapshot(AppController& ctrl, const std::vector<Expense>& snap) {
		ctrl.clearItems();
		for (const auto& e : snap) {
			ctrl.addExpense(e);
		}
	}

	void push_undo_snapshot(AppRuntime& app) {
		if (!app.controller) return;
		app.undoStack.push_back(take_snapshot(*app.controller));
		if (app.undoStack.size() > 30) {
			app.undoStack.erase(app.undoStack.begin());
		}
		app.redoStack.clear();
	}

	AppRuntime* get_runtime(HWND hwnd) noexcept {
		return reinterpret_cast<AppRuntime*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
	}

	HWND make_ctl(HWND parent, LPCWSTR cls, LPCWSTR text, DWORD style, int id, HINSTANCE hInst) {
		return CreateWindowExW(0, cls, text, style, 0, 0, 0, 0,
			parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
	}

	void set_status(AppRuntime& app, const wchar_t* msg) {
		if (app.ui.status) {
			SendMessageW(app.ui.status, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(msg));
		}
	}

	// ---------- Toast notification ----------

	constexpr wchar_t kToastClass[] = L"SenMoneyToast";

	LRESULT CALLBACK toast_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
		switch (msg) {
		case WM_PAINT: {
			PAINTSTRUCT ps{};
			HDC hdc = BeginPaint(h, &ps);
			RECT rc{}; GetClientRect(h, &rc);
			HBRUSH br = CreateSolidBrush(RGB(15, 23, 42));
			FillRect(hdc, &rc, br);
			DeleteObject(br);
			FrameRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
			InflateRect(&rc, -1, -1);
			const std::wstring* text = reinterpret_cast<std::wstring*>(
				GetWindowLongPtrW(h, GWLP_USERDATA));
			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, RGB(226, 232, 240));
			HFONT f = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
				DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
			HFONT old = static_cast<HFONT>(SelectObject(hdc, f));
			if (text) DrawTextW(hdc, text->c_str(), -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			SelectObject(hdc, old);
			DeleteObject(f);
			EndPaint(h, &ps);
			return 0;
		}
		case WM_TIMER:
			DestroyWindow(h);
			return 0;
		case WM_NCDESTROY: {
			auto* text = reinterpret_cast<std::wstring*>(GetWindowLongPtrW(h, GWLP_USERDATA));
			delete text;
			SetWindowLongPtrW(h, GWLP_USERDATA, 0);
			return DefWindowProcW(h, msg, wp, lp);
		}
		}
		return DefWindowProcW(h, msg, wp, lp);
	}

	void ensure_toast_class(HINSTANCE hInst) {
		static bool registered = false;
		if (registered) return;
		WNDCLASSW wc{};
		wc.lpfnWndProc = toast_proc;
		wc.hInstance = hInst;
		wc.lpszClassName = kToastClass;
		wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
		RegisterClassW(&wc);
		registered = true;
	}

	// Toast melayang di pojok kanan-bawah jendela utama; auto-hilang ~3 detik.
	void notify_toast(AppRuntime& app, const std::wstring& text) {
		if (!app.mainHwnd || !app.hInstance) return;
		ensure_toast_class(app.hInstance);
		HDC hdc = GetDC(app.mainHwnd);
		HFONT f = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
		HFONT old = static_cast<HFONT>(SelectObject(hdc, f));
		SIZE sz{};
		GetTextExtentPoint32W(hdc, text.c_str(), static_cast<int>(text.size()), &sz);
		SelectObject(hdc, old);
		DeleteObject(f);
		ReleaseDC(app.mainHwnd, hdc);
		const int w = static_cast<int>(std::clamp<LONG>(sz.cx + 36, 200, 460));
		const int h = 38;
		RECT wr{};
		GetWindowRect(app.mainHwnd, &wr);
		const int x = wr.right - w - 18;
		const int y = wr.bottom - h - 56;
		HWND toast = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
			kToastClass, nullptr, WS_POPUP, x, y, w, h, nullptr, nullptr,
			app.hInstance, nullptr);
		if (!toast) return;
		SetWindowLongPtrW(toast, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new std::wstring(text)));
		SetTimer(toast, 1, 3000, nullptr);
		ShowWindow(toast, SW_SHOW);
		UpdateWindow(toast);
	}

	// Muat goal terpilih ke form inline; editingGoal menandai target update
	// sehingga rename nama goal tetap mengupdate baris yang sama.
	void load_goal_into_form(AppRuntime& app, std::size_t idx) {
		if (!app.controller || idx >= app.goals.size()) return;
		const auto& g = app.goals[idx];
		app.editingGoal = idx;
		SetWindowTextW(app.ui.edtGoalName, utf8_to_wide(g.name).c_str());
		SetWindowTextW(app.ui.edtGoalTarget, format_cents_w(g.targetCents).c_str());
		SetWindowTextW(app.ui.edtGoalSaved, format_cents_w(g.savedCents).c_str());
		SetWindowTextW(app.ui.edtGoalDeadline,
			g.deadline.ok() ? format_date_w(g.deadline).c_str() : L"");
		SetWindowTextW(app.ui.edtGoalSaveMo,
			g.monthlySaveCents > 0 ? format_cents_w(g.monthlySaveCents).c_str() : L"");
		wchar_t st[160]{};
		swprintf_s(st, L"Editing goal '%s' - change fields then Add/Update.", utf8_to_wide(g.name).c_str());
		set_status(app, st);
	}

	// Muat akun terpilih ke form; nilai diambil dari app.accounts (currency
	// asli), bukan netWorth.accounts yang sudah terkonversi IDR.
	// Baris "Unassigned" (name kosong) = konfigurasi bucket pseudo.
	std::int64_t account_flow_cents(const AppRuntime& app, const std::string& accountName, const std::string& targetCcy);

	void load_account_into_form(AppRuntime& app, std::size_t idx) {
		if (!app.controller || idx >= app.accounts.size()) return;
		const auto& a = app.accounts[idx];
		app.editingAccount = idx;
		const std::string accName = a.name;
		const std::string accCcy = a.currency;
		const std::int64_t flow = account_flow_cents(app, accName, accCcy);
		const std::int64_t current = a.openingCents + flow;
		if (a.name.find_first_not_of(" \t") == std::string::npos) {
			SetWindowTextW(app.ui.edtAccName, L"(Unassigned)");
			SetWindowTextW(app.ui.edtAccOpen, format_cents_w(a.openingCents).c_str());
			SetWindowTextW(app.ui.edtAccCur, format_cents_w(current).c_str());
			SetWindowTextW(app.ui.edtAccCcy, utf8_to_wide(a.currency).c_str());
			set_status(app, L"Editing 'Unassigned' bucket - set opening balance & currency, then Add/Update.");
			return;
		}
		SetWindowTextW(app.ui.edtAccName, utf8_to_wide(a.name).c_str());
		SetWindowTextW(app.ui.edtAccOpen, format_cents_w(a.openingCents).c_str());
		SetWindowTextW(app.ui.edtAccCur, format_cents_w(current).c_str());
		SetWindowTextW(app.ui.edtAccCcy, utf8_to_wide(a.currency).c_str());
		wchar_t st[160]{};
		swprintf_s(st, L"Editing account '%s' - change fields then Add/Update.", utf8_to_wide(a.name).c_str());
		set_status(app, st);
	}

	std::filesystem::path fxrates_csv_path(const std::filesystem::path& csvPath) {
		return csvPath.parent_path() / L"fxrates.csv";
	}

	void load_fx_rates(AppRuntime& app) {
		app.fxMicros.clear();
		if (!app.controller) return;
		std::ifstream in(fxrates_csv_path(app.controller->csvPath()));
		if (!in.is_open()) return;
		std::string line;
		bool first = true;
		while (std::getline(in, line)) {
			if (first) { first = false; if (line.starts_with("code,")) continue; }
			const auto comma = line.find(',');
			if (comma == std::string::npos) continue;
			std::string code = line.substr(0, comma);
			for (char& c : code) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
			const long long micros = std::strtoll(line.substr(comma + 1).c_str(), nullptr, 10);
			if (!code.empty() && micros > 0) app.fxMicros[code] = micros;
		}
	}

	std::int64_t fx_convert_cents(const AppRuntime& app, std::int64_t cents, const std::string& currency) {
		std::string cur = currency;
		for (char& c : cur) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		if (cur.empty() || cur == "IDR") return cents;
		const auto it = app.fxMicros.find(cur);
		if (it == app.fxMicros.end()) return cents;
		const FxRate rate{ .code = cur, .microsPerIdr = it->second };
		return convert_to_base_cents(cents, rate);
	}

	std::int64_t fx_base_cents(const AppRuntime& app, const Expense& e) {
		return fx_convert_cents(app, e.amountCents, e.currency);
	}

	// Saldo IDR->targetCcy untuk kebutuhan "current balance" akun.
	std::int64_t idr_to_currency_cents(const AppRuntime& app, std::int64_t idrCents, const std::string& targetCcy) {
		std::string cur = targetCcy;
		for (char& c : cur) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		if (cur.empty() || cur == "IDR") return idrCents;
		const auto it = app.fxMicros.find(cur);
		if (it == app.fxMicros.end() || it->second <= 0) return idrCents;
		// idrCents * 1e6 / microsPerIdr = foreign cents (kebalikan convert_to_base_cents)
		return static_cast<std::int64_t>(std::llround(
			(static_cast<long double>(idrCents) * 1'000'000.0L) / static_cast<long double>(it->second)));
	}

	// Total arus kas (income - expense) untuk satu akun, dalam currency akun.
	// accountName kosong = bucket Unassigned (transaksi yang tidak match akun nyata).
	std::int64_t account_flow_cents(const AppRuntime& app, const std::string& accountName, const std::string& targetCcy) {
		if (!app.controller) return 0;
		const std::string wantKey = normalized_key(accountName);
		const bool wantUnassigned = wantKey.empty();
		std::int64_t sumIdr = 0;
		auto accountMatches = [&](const std::string& txnAcc, bool& isRealMatch) -> bool {
			const std::string eKey = normalized_key(txnAcc);
			isRealMatch = false;
			if (wantUnassigned) {
				// Unassigned: akun transaksi tidak cocok dengan akun nyata manapun.
				bool match = true;
				for (const auto& a : app.accounts) {
					if (!a.name.empty() && normalized_key(a.name) == eKey) { match = false; isRealMatch = true; break; }
				}
				return match;
			}
			isRealMatch = (eKey == wantKey);
			return isRealMatch;
		};
		for (const auto& e : app.controller->items()) {
			if (!e.date.ok()) continue;
			const std::int64_t c = fx_base_cents(app, e);
			if (e.kind == EntryKind::Transfer) {
				// sisi keluar dari akun sumber
				bool m1 = false;
				if (accountMatches(e.account, m1)) sumIdr -= c;
				// sisi masuk ke akun tujuan (kosong = diabaikan)
				bool m2 = false;
				if (!normalized_key(e.accountTo).empty() && accountMatches(e.accountTo, m2)) sumIdr += c;
				continue;
			}
			bool m = false;
			if (!accountMatches(e.account, m)) continue;
			sumIdr += is_income(e) ? c : -c;
		}
		return idr_to_currency_cents(app, sumIdr, targetCcy);
	}

	// items dengan amountCents sudah dikonversi ke IDR
	std::vector<Expense> idr_items(const AppRuntime& app) {
		std::vector<Expense> out;
		if (!app.controller) return out;
		const auto all = app.controller->items();
		out.reserve(all.size());
		for (const auto& e : all) {
			Expense c = e;
			c.amountCents = fx_base_cents(app, e);
			out.push_back(std::move(c));
		}
		return out;
	}

	// Jatuh tempo berikutnya untuk recurring rule: majukan lastDay per interval
	// sampai >= today. Return sys_days{} bila rule tidak valid.
	std::chrono::sys_days rule_next_due(const RecurringRule& r, std::chrono::sys_days today) {
		if (r.lastDay == std::chrono::sys_days{} || r.avgIntervalDays <= 0.0) return {};
		const auto step = std::chrono::days{ static_cast<int>(static_cast<double>(
			std::max(1, static_cast<int>(std::lround(r.avgIntervalDays))))) };
		auto due = r.lastDay;
		std::size_t guard = 0;
		while (due < today && guard++ < 600) due += step;
		return due;
	}

	// Rasio hari yang sudah berlalu dalam bulan (year, month) relatif thd today.
	// 1.0 untuk bulan lampau, day/daysInMonth untuk bulan berjalan, 0.0 bulan depan.
	double month_elapsed_ratio(int year, unsigned month, std::chrono::sys_days today) {
		const auto t = std::chrono::year_month_day{ today };
		const int ty = static_cast<int>(t.year());
		const unsigned tm = static_cast<unsigned>(t.month());
		if (year < ty || (year == ty && month < tm)) return 1.0;
		if (year == ty && month == tm) {
			static constexpr int kDim[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
			int dim = kDim[month - 1];
			if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) dim = 29;
			return static_cast<double>(static_cast<unsigned>(t.day())) / static_cast<double>(dim);
		}
		return 0.0;
	}

	// Proyeksi rasio budget akhir bulan: actualRatio / elapsedRatio.
	// elapsed<=0 (bulan depan / data belum jalan) -> pakai actualRatio apa adanya.
	double projected_budget_ratio(double actualRatio, double elapsedRatio) {
		if (elapsedRatio <= 0.001) return actualRatio;
		return actualRatio / elapsedRatio;
	}

	std::vector<Expense> active_scope_items(const AppRuntime& app) {
		if (!app.controller) return {};
		const auto all = app.controller->items();
		std::vector<Expense> base = app.chartUseFiltered ? app.filteredItems : std::vector<Expense>(all.begin(), all.end());
		for (auto& e : base) {
			e.amountCents = fx_base_cents(app, e);
		}
		if (!app.simActive) return base;

		const double factor = std::clamp(1.0 - (app.simCutPct / 100.0), 0.0, 2.0);
		const ExpenseCategory targetCat = app.simTargetCat;
		for (auto& e : base) {
			if (is_expense(e) && e.ec == targetCat) {
				e.amountCents = static_cast<std::int64_t>(std::llround(static_cast<double>(e.amountCents) * factor));
			}
		}
		if (app.simRecurringCents != 0) {
			for (auto it = base.rbegin(); it != base.rend(); ++it) {
				if (is_expense(*it)) {
					it->amountCents += app.simRecurringCents;
					break;
				}
			}
		}
		return base;
	}

	void sync_month_combo(AppRuntime& app) {
		if (!app.controller || !app.ui.month) return;
		const auto prev = app.monthBuckets;
		app.monthBuckets = group_by_month(app.controller->items());

		const int oldSel = app.monthSel;
		SendMessageW(app.ui.month, CB_RESETCONTENT, 0, 0);
		SendMessageW(app.ui.month, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"All Months"));
		for (const auto& mb : app.monthBuckets) {
			wchar_t label[32]{};
			swprintf_s(label, L"%04d-%02u", mb.year, mb.month);
			SendMessageW(app.ui.month, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
		}
		if (oldSel > 0 && oldSel <= static_cast<int>(app.monthBuckets.size()) &&
			oldSel <= static_cast<int>(prev.size()) &&
			prev[static_cast<std::size_t>(oldSel - 1)].year == app.monthBuckets[static_cast<std::size_t>(oldSel - 1)].year &&
			prev[static_cast<std::size_t>(oldSel - 1)].month == app.monthBuckets[static_cast<std::size_t>(oldSel - 1)].month) {
			app.monthSel = oldSel;
		}
		else {
			app.monthSel = 0;
		}
		SendMessageW(app.ui.month, CB_SETCURSEL, static_cast<WPARAM>(app.monthSel), 0);
	}

	// Isi dropdown autocomplete Keterangan & Rekening dari data historis.
	// Di-skip bila user sedang mengetik di combo tsb agar tidak menghapus input.
	void refresh_form_completions(AppRuntime& app) {
		if (!app.controller || !app.ui.desc || !app.ui.account) return;
		const HWND foc = GetFocus();

		if (foc != app.ui.desc) {
			std::unordered_set<std::string> seen;
			std::vector<std::wstring> items;
			std::string sig;
			const auto all = app.controller->items();
			for (auto it = all.rbegin(); it != all.rend() && items.size() < 50; ++it) {
				if (it->description.empty() || it->description == "-") continue;
				if (seen.insert(it->description).second) {
					items.push_back(utf8_to_wide(it->description));
					sig += it->description;
					sig.push_back('\x1f');
				}
			}
			if (sig != app.descComplSig) {
				app.descComplSig = sig;
				const std::wstring cur = get_window_text_w(app.ui.desc);
				SendMessageW(app.ui.desc, CB_RESETCONTENT, 0, 0);
				for (const auto& s : items) {
					SendMessageW(app.ui.desc, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
				}
				if (!cur.empty()) SetWindowTextW(app.ui.desc, cur.c_str());
			}
		}

		if (foc != app.ui.account || (app.ui.toAccount && foc != app.ui.toAccount)) {
			std::unordered_set<std::string> seen;
			std::vector<std::wstring> items;
			std::string sig;
			const auto all = app.controller->items();
			for (const auto& e : all) {
				if (e.account.empty()) continue;
				if (seen.insert(e.account).second) {
					items.push_back(utf8_to_wide(e.account));
					sig += e.account;
					sig.push_back('\x1f');
				}
			}
			for (const auto& e : all) {
				if (e.accountTo.empty()) continue;
				if (seen.insert(e.accountTo).second) {
					items.push_back(utf8_to_wide(e.accountTo));
					sig += e.accountTo;
					sig.push_back('\x1f');
				}
			}
			for (const auto& a : app.accounts) {
				if (a.name.empty()) continue;
				if (seen.insert(a.name).second) {
					items.push_back(utf8_to_wide(a.name));
					sig += a.name;
					sig.push_back('\x1f');
				}
			}
			if (sig != app.accComplSig) {
				app.accComplSig = sig;
				if (foc != app.ui.account) {
					const std::wstring cur = get_window_text_w(app.ui.account);
					SendMessageW(app.ui.account, CB_RESETCONTENT, 0, 0);
					for (const auto& s : items) {
						SendMessageW(app.ui.account, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
					}
					if (!cur.empty()) SetWindowTextW(app.ui.account, cur.c_str());
				}
				if (app.ui.toAccount && foc != app.ui.toAccount) {
					const std::wstring cur = get_window_text_w(app.ui.toAccount);
					SendMessageW(app.ui.toAccount, CB_RESETCONTENT, 0, 0);
					for (const auto& s : items) {
						SendMessageW(app.ui.toAccount, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
					}
					if (!cur.empty()) SetWindowTextW(app.ui.toAccount, cur.c_str());
				}
			}
		}
	}

	void apply_tab_visibility(AppRuntime& app) {
		const int t = app.activeTab;
		const int s0 = (t == 0) ? SW_SHOW : SW_HIDE;
		const int s1 = (t == 1) ? SW_SHOW : SW_HIDE;
		const int s2 = (t == 2) ? SW_SHOW : SW_HIDE;
		const int s3 = (t == 3) ? SW_SHOW : SW_HIDE;
		const int s4 = (t == 4) ? SW_SHOW : SW_HIDE;
		const int s5 = (t == 5) ? SW_SHOW : SW_HIDE;
		const int s6 = (t == 6) ? SW_SHOW : SW_HIDE;
		const int s7 = (t == 7) ? SW_SHOW : SW_HIDE;

		ShowWindow(app.ui.dashboardPanel, s0);
		ShowWindow(app.ui.lblRecent, s0);
		ShowWindow(app.ui.listRecent, s0);

		ShowWindow(app.ui.listExpenses, s1);
		ShowWindow(app.ui.chartCategory, s1);

		ShowWindow(app.ui.lblAnomaly, s2);
		ShowWindow(app.ui.anomalyMode, s2);
		ShowWindow(app.ui.trendChart, s2);
		ShowWindow(app.ui.listOutliers, s2);

		ShowWindow(app.ui.listMetrics, s3);
		ShowWindow(app.ui.paretoChart, s3);

		ShowWindow(app.ui.budgetPanel, s4);
		ShowWindow(app.ui.heatmapPanel, s4);
		ShowWindow(app.ui.lblBudget, s4);
		ShowWindow(app.ui.edtBudget, s4);
		ShowWindow(app.ui.btnSaveBudget, s4);
		ShowWindow(app.ui.lblCutPct, s4);
		ShowWindow(app.ui.edtCutPct, s4);
		ShowWindow(app.ui.lblRecurring, s4);
		ShowWindow(app.ui.edtRecurring, s4);
		ShowWindow(app.ui.btnSimApply, s4);

		ShowWindow(app.ui.insightsPanel, s5);
		ShowWindow(app.ui.lblRecRules, s5);
		ShowWindow(app.ui.listRecurring, s5);
		ShowWindow(app.ui.lblDecompOut, s5);
		ShowWindow(app.ui.listDecomp, s5);
		ShowWindow(app.ui.lblTagDrift, s5);
		ShowWindow(app.ui.listTags, s5);

		ShowWindow(app.ui.netWorthPanel, s6);
		ShowWindow(app.ui.chartNetWorth, s6);
		ShowWindow(app.ui.listAccounts, s6);
		ShowWindow(app.ui.lblAccName, s6);
		ShowWindow(app.ui.edtAccName, s6);
		ShowWindow(app.ui.lblAccOpen, s6);
		ShowWindow(app.ui.edtAccOpen, s6);
		ShowWindow(app.ui.lblAccCur, s6);
		ShowWindow(app.ui.edtAccCur, s6);
		ShowWindow(app.ui.lblAccCcy, s6);
		ShowWindow(app.ui.edtAccCcy, s6);
		ShowWindow(app.ui.btnAccAdd, s6);
		ShowWindow(app.ui.btnAccEdit, s6);
		ShowWindow(app.ui.btnAccDel, s6);

		ShowWindow(app.ui.lblGoalHdr, s7);
		ShowWindow(app.ui.listGoals, s7);
		ShowWindow(app.ui.lblGoalName, s7);
		ShowWindow(app.ui.edtGoalName, s7);
		ShowWindow(app.ui.lblGoalTarget, s7);
		ShowWindow(app.ui.edtGoalTarget, s7);
		ShowWindow(app.ui.lblGoalSaved, s7);
		ShowWindow(app.ui.edtGoalSaved, s7);
		ShowWindow(app.ui.lblGoalDeadline, s7);
		ShowWindow(app.ui.edtGoalDeadline, s7);
		ShowWindow(app.ui.lblGoalSaveMo, s7);
		ShowWindow(app.ui.edtGoalSaveMo, s7);
		ShowWindow(app.ui.btnGoalAdd, s7);
		ShowWindow(app.ui.btnGoalEdit, s7);
		ShowWindow(app.ui.btnGoalDel, s7);
		ShowWindow(app.ui.lblCfHdr, s7);
		ShowWindow(app.ui.listCashflow, s7);
	}

	std::size_t hash_wstr(std::wstring_view s) {
		std::size_t h = 1469598103934665603ULL;
		for (wchar_t c : s) { h ^= static_cast<std::size_t>(c); h *= 1099511628211ULL; }
		return h;
	}

	std::size_t build_signature(const AppRuntime& app) {
		std::size_t sig = app.controller ? app.controller->revision() : 0;
		auto mix = [&sig](std::size_t v) {
			sig ^= v + 0x9e3779b97f4a7c15ULL + (sig << 6) + (sig >> 2);
		};
		mix(static_cast<std::size_t>(app.filterSel));
		mix(static_cast<std::size_t>(app.monthSel));
		mix(static_cast<std::size_t>(app.filterPreset));
		mix(static_cast<std::size_t>(app.anomalyMode));
		mix(app.chartUseFiltered ? 1 : 0);
		mix(app.dirty ? 1 : 0);
		mix(app.simActive ? 1 : 0);
		mix(static_cast<std::size_t>(app.simTargetCat));
		mix(hash_wstr(app.searchQuery));
		std::uint64_t cutBits{};
		static_assert(sizeof(cutBits) >= sizeof(double));
		std::memcpy(&cutBits, &app.simCutPct, sizeof(double));
		mix(static_cast<std::size_t>(cutBits));
		mix(static_cast<std::size_t>(app.simRecurringCents));
		for (std::size_t i = 0; i < std::size(app.budgetsCents); ++i) {
			mix(static_cast<std::size_t>(app.budgetsCents[i]));
		}
		for (const auto& [code, micros] : app.fxMicros) {
			mix(hash_wstr(utf8_to_wide(code)) ^ static_cast<std::size_t>(micros));
		}
		mix(app.dateFrom ? hash_wstr(format_date_w(*app.dateFrom)) : 0);
		mix(app.dateTo ? hash_wstr(format_date_w(*app.dateTo)) : 0);
		mix(static_cast<std::size_t>(app.auxRevision));
		mix(static_cast<std::size_t>(app.activeTab));
		return sig;
	}

	void rebuild_workbench(AppRuntime& app) {
		if (!app.controller) return;
		const std::size_t sig = build_signature(app);
		if (sig == app.buildSig) return;
		app.buildSig = sig;

		// Daftarkan akun yang muncul di transaksi ke accounts.csv (idempotent).
		sync_accounts_from_transactions(app);

		const auto items = app.controller->items();

		std::optional<std::chrono::sys_days> maxDay{};
		for (const auto& e : items) {
			if (!e.date.ok()) continue;
			const auto sd = std::chrono::sys_days{ e.date };
			if (!maxDay || sd > *maxDay) maxDay = sd;
		}

		std::unordered_set<std::size_t> outlierIndices;
		if (app.filterPreset == FilterPreset::OutliersOnly) {
			const auto baseOutliers = detect_outliers(items, app.anomalyMode, 1.8);
			for (const auto& o : baseOutliers) outlierIndices.insert(o.sourceIndex);
		}

		bool overBudgetCat[7]{};
		if (app.filterPreset == FilterPreset::OverBudget) {
			for (std::size_t i = 0; i < 7; ++i) {
				const auto ec = static_cast<ExpenseCategory>(i);
				overBudgetCat[i] = app.controller->totalByCategoryCents(ec) > app.budgetsCents[i];
			}
		}

		app.visibleIndices.clear();
		app.filteredItems.clear();
		app.visibleIndices.reserve(items.size());

		const bool hasCatFilter = (app.filterSel > 0 && app.filterSel <= static_cast<int>(std::size(kCategories)));
		const auto filterEc = static_cast<ExpenseCategory>(app.filterSel - 1);

		const bool hasMonthFilter = (app.monthSel > 0 && app.monthSel <= static_cast<int>(app.monthBuckets.size()));
		const MonthBucket targetMonth = hasMonthFilter
			? app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)]
			: MonthBucket{};

		const std::wstring needle = to_lower_w(app.searchQuery);

		std::vector<std::wstring> descLow(items.size());
		std::vector<std::wstring> catLow(items.size());
		for (std::size_t i = 0; i < items.size(); ++i) {
			descLow[i] = to_lower_w(utf8_to_wide(items[i].description));
			catLow[i] = to_lower_w(entry_category_wide(items[i]));
		}

		std::int64_t filteredSum = 0;
		std::int64_t filteredInc = 0;
		for (std::size_t i = 0; i < items.size(); ++i) {
			const auto& e = items[i];
			if (hasCatFilter && (!is_expense(e) || e.ec != filterEc)) continue;
			if (hasMonthFilter) {
				if (static_cast<int>(e.date.year()) != targetMonth.year ||
					static_cast<unsigned>(e.date.month()) != targetMonth.month) {
					continue;
				}
			}
			if (app.dateFrom && e.date < *app.dateFrom) continue;
			if (app.dateTo && e.date > *app.dateTo) continue;
			if (app.filterPreset == FilterPreset::Last7Days && maxDay && e.date.ok()) {
				const auto diff = (*maxDay - std::chrono::sys_days{ e.date }).count();
				if (diff < 0 || diff > 7) continue;
			}
			else if (app.filterPreset == FilterPreset::OutliersOnly) {
				if (!outlierIndices.contains(i)) continue;
			}
			else if (app.filterPreset == FilterPreset::OverBudget) {
				if (!is_expense(e)) continue;
				const auto idx = static_cast<std::size_t>(e.ec);
				if (idx >= 7 || !overBudgetCat[idx]) continue;
			}
			if (!needle.empty()) {
				if (descLow[i].find(needle) == std::wstring::npos && catLow[i].find(needle) == std::wstring::npos) {
					continue;
				}
			}
			app.visibleIndices.push_back(i);
			app.filteredItems.push_back(e);
			const std::int64_t baseC = fx_base_cents(app, e);
			if (is_income(e)) filteredInc += baseC;
			else if (is_expense(e)) filteredSum += baseC;
		}
		app.filteredTotalCents = filteredSum;
		app.filteredIncomeCents = filteredInc;

		std::sort(app.visibleIndices.begin(), app.visibleIndices.end(), [&](std::size_t a, std::size_t b) {
			const auto& ea = items[a];
			const auto& eb = items[b];
			int cmp = 0;
			switch (app.sortCol) {
			case 0: {
				const auto da = std::chrono::sys_days{ ea.date };
				const auto db = std::chrono::sys_days{ eb.date };
				cmp = (da < db) ? -1 : (da > db ? 1 : 0);
				break;
			}
			case 1: cmp = static_cast<int>(ea.kind) - static_cast<int>(eb.kind); break;
			case 2: cmp = catLow[a].compare(catLow[b]); break;
			case 3: cmp = (ea.amountCents < eb.amountCents) ? -1 : (ea.amountCents > eb.amountCents ? 1 : 0); break;
			case 4: cmp = ea.currency.compare(eb.currency); break;
			case 5: cmp = ea.account.compare(eb.account); break;
			default: cmp = descLow[a].compare(descLow[b]); break;
			}
			return app.sortAsc ? (cmp < 0) : (cmp > 0);
			});

		const auto scope = active_scope_items(app);
		app.snapshot = build_workbench_snapshot(scope, items, app.anomalyMode, app.cashBufferCents);
		app.outliers = app.snapshot.outliers;

		// Ledger
		SendMessageW(app.ui.listExpenses, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listExpenses);
		for (int row = 0; row < static_cast<int>(app.visibleIndices.size()); ++row) {
			const auto& e = items[app.visibleIndices[static_cast<std::size_t>(row)]];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring dateW = format_date_w(e.date);
			lvi.pszText = dateW.data();
			ListView_InsertItem(app.ui.listExpenses, &lvi);
			ListView_SetItemText(app.ui.listExpenses, row, 1, const_cast<LPWSTR>(
				e.kind == EntryKind::Transfer ? L"Transfer" : (is_income(e) ? L"Income" : L"Expense")));
			std::wstring catW = entry_category_wide(e);
			ListView_SetItemText(app.ui.listExpenses, row, 2, catW.data());
			std::wstring amtW = format_cents_w(e.amountCents);
			ListView_SetItemText(app.ui.listExpenses, row, 3, amtW.data());
			std::wstring curW = utf8_to_wide(e.currency);
			ListView_SetItemText(app.ui.listExpenses, row, 4, curW.data());
			std::wstring accW = utf8_to_wide(e.account);
			if (e.kind == EntryKind::Transfer && !e.accountTo.empty()) {
				accW += L" \x2192 ";
				accW += utf8_to_wide(e.accountTo);
			}
			ListView_SetItemText(app.ui.listExpenses, row, 5, accW.data());
			std::wstring descW = utf8_to_wide(e.description);
			ListView_SetItemText(app.ui.listExpenses, row, 6, descW.data());
		}
		SendMessageW(app.ui.listExpenses, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listExpenses, nullptr, TRUE);

		// Outliers
		SendMessageW(app.ui.listOutliers, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listOutliers);
		for (int row = 0; row < static_cast<int>(app.outliers.size()); ++row) {
			const auto& o = app.outliers[static_cast<std::size_t>(row)];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring dateW = format_date_w(o.expense.date);
			lvi.pszText = dateW.data();
			ListView_InsertItem(app.ui.listOutliers, &lvi);
			std::wstring catW(category_to_wide(o.expense.ec));
			ListView_SetItemText(app.ui.listOutliers, row, 1, catW.data());
			std::wstring amtW = format_cents_w(o.expense.amountCents);
			ListView_SetItemText(app.ui.listOutliers, row, 2, amtW.data());
			wchar_t sBuf[32]{};
			swprintf_s(sBuf, L"%+.2f", o.score);
			ListView_SetItemText(app.ui.listOutliers, row, 3, sBuf);
			std::wstring descW = utf8_to_wide(o.expense.description);
			ListView_SetItemText(app.ui.listOutliers, row, 4, descW.data());
		}
		SendMessageW(app.ui.listOutliers, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listOutliers, nullptr, TRUE);

		// Metrics
		const auto& metrics = app.snapshot.metrics;

		// MoM delta per kategori expense: bulan terpilih vs bulan sebelumnya
		// (semua item, IDR). Bulan acuan = monthSel jika difilter, else bulan ini.
		std::array<std::int64_t, std::size(kCategories)> momCur{}, momPrev{};
		{
			int refY = 0;
			unsigned refM = 0;
			if (app.monthSel > 0 && app.monthSel <= static_cast<int>(app.monthBuckets.size())) {
				refY = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].year;
				refM = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].month;
			}
			else {
				const auto tdy = std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()) };
				refY = static_cast<int>(tdy.year());
				refM = static_cast<unsigned>(tdy.month());
			}
			int py = refY;
			unsigned pm = refM;
			if (pm == 1) { pm = 12; --py; } else { --pm; }
			if (app.controller) {
				for (const auto& e : app.controller->items()) {
					if (!e.date.ok() || !is_expense(e)) continue;
					const auto ymd = std::chrono::year_month_day{ e.date };
					const auto idx = static_cast<std::size_t>(e.ec);
					if (idx >= momCur.size()) continue;
					const std::int64_t c = fx_base_cents(app, e);
					if (static_cast<int>(ymd.year()) == refY && static_cast<unsigned>(ymd.month()) == refM) momCur[idx] += c;
					else if (static_cast<int>(ymd.year()) == py && static_cast<unsigned>(ymd.month()) == pm) momPrev[idx] += c;
				}
			}
		}

		SendMessageW(app.ui.listMetrics, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listMetrics);
		for (int row = 0; row < static_cast<int>(metrics.size()); ++row) {
			const auto& m = metrics[static_cast<std::size_t>(row)];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring catW(category_to_wide(m.ec));
			lvi.pszText = catW.data();
			ListView_InsertItem(app.ui.listMetrics, &lvi);
			std::wstring cntW = std::to_wstring(m.count);
			ListView_SetItemText(app.ui.listMetrics, row, 1, cntW.data());
			std::wstring sumW = format_cents_w(m.sumCents);
			ListView_SetItemText(app.ui.listMetrics, row, 2, sumW.data());
			wchar_t pctBuf[32]{};
			swprintf_s(pctBuf, L"%.1f%%", m.sharePct);
			ListView_SetItemText(app.ui.listMetrics, row, 3, pctBuf);
			wchar_t cumBuf[32]{};
			swprintf_s(cumBuf, L"%.1f%%", m.cumulativePct);
			ListView_SetItemText(app.ui.listMetrics, row, 4, cumBuf);
			std::wstring maxW = format_cents_w(m.maxCents);
			ListView_SetItemText(app.ui.listMetrics, row, 5, maxW.data());
			const auto midx = static_cast<std::size_t>(m.ec);
			wchar_t momBuf[32]{};
			if (midx < momCur.size()) {
				const std::int64_t cur = momCur[midx];
				const std::int64_t prev = momPrev[midx];
				if (prev > 0) {
					swprintf_s(momBuf, L"%+.0f%%",
						100.0 * static_cast<double>(cur - prev) / static_cast<double>(prev));
				}
				else if (cur > 0) {
					wcscpy_s(momBuf, L"new");
				}
				else {
					wcscpy_s(momBuf, L"-");
				}
			}
			ListView_SetItemText(app.ui.listMetrics, row, 6, momBuf);
		}
		SendMessageW(app.ui.listMetrics, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listMetrics, nullptr, TRUE);

		// Insights tab
		SendMessageW(app.ui.listRecurring, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listRecurring);
		for (int row = 0; row < static_cast<int>(app.snapshot.recurring.size()); ++row) {
			const auto& r = app.snapshot.recurring[static_cast<std::size_t>(row)];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring mW = utf8_to_wide(r.merchant);
			lvi.pszText = mW.data();
			ListView_InsertItem(app.ui.listRecurring, &lvi);
			std::wstring catW(category_to_wide(r.ec));
			ListView_SetItemText(app.ui.listRecurring, row, 1, catW.data());
			std::wstring amtW = format_cents_w(r.avgAmountCents);
			ListView_SetItemText(app.ui.listRecurring, row, 2, amtW.data());
			wchar_t ivBuf[24]{};
			swprintf_s(ivBuf, L"%.0f", r.avgIntervalDays);
			ListView_SetItemText(app.ui.listRecurring, row, 3, ivBuf);
			std::wstring cntW = std::to_wstring(r.occurrences);
			ListView_SetItemText(app.ui.listRecurring, row, 4, cntW.data());
			if (r.lastDay != std::chrono::sys_days{}) {
				const auto lastYmd = std::chrono::year_month_day{ r.lastDay };
				std::wstring lastW = format_date_w(lastYmd);
				ListView_SetItemText(app.ui.listRecurring, row, 5, lastW.data());
				const auto due = rule_next_due(r, std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()));
				if (due != std::chrono::sys_days{}) {
					const auto nextYmd = std::chrono::year_month_day{ due };
					std::wstring nextW = format_date_w(nextYmd);
					ListView_SetItemText(app.ui.listRecurring, row, 6, nextW.data());
				}
			}
		}
		SendMessageW(app.ui.listRecurring, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listRecurring, nullptr, TRUE);

		app.decompOutliers = decompose_outliers(scope, app.snapshot.recurring);
		SendMessageW(app.ui.listDecomp, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listDecomp);
		for (int row = 0; row < static_cast<int>(app.decompOutliers.size()); ++row) {
			const auto& d = app.decompOutliers[static_cast<std::size_t>(row)];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring dateW = format_date_w(d.expense.date);
			lvi.pszText = dateW.data();
			ListView_InsertItem(app.ui.listDecomp, &lvi);
			std::wstring descW = utf8_to_wide(d.expense.description);
			ListView_SetItemText(app.ui.listDecomp, row, 1, descW.data());
			wchar_t zBuf[24]{};
			swprintf_s(zBuf, L"%+.2f", d.score);
			ListView_SetItemText(app.ui.listDecomp, row, 2, zBuf);
			ListView_SetItemText(app.ui.listDecomp, row, 3,
				const_cast<LPWSTR>(d.kind == OutlierKind::RecurringLumpSum ? L"Recurring" : L"Anomaly"));
		}
		SendMessageW(app.ui.listDecomp, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listDecomp, nullptr, TRUE);

		SendMessageW(app.ui.listTags, WM_SETREDRAW, FALSE, 0);
		ListView_DeleteAllItems(app.ui.listTags);
		for (int row = 0; row < static_cast<int>(app.snapshot.topTags.size()); ++row) {
			const auto& t = app.snapshot.topTags[static_cast<std::size_t>(row)];
			LVITEMW lvi{};
			lvi.mask = LVIF_TEXT;
			lvi.iItem = row;
			std::wstring lblW = utf8_to_wide(t.label);
			lvi.pszText = lblW.data();
			ListView_InsertItem(app.ui.listTags, &lvi);
			std::wstring totW = format_cents_w(t.totalCents);
			ListView_SetItemText(app.ui.listTags, row, 1, totW.data());
			std::wstring cntW = std::to_wstring(t.count);
			ListView_SetItemText(app.ui.listTags, row, 2, cntW.data());
		}
		SendMessageW(app.ui.listTags, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(app.ui.listTags, nullptr, TRUE);

		// Tab 5: Net Worth — semua dalam IDR, scope all-items (planning)
		{
			const auto idr = idr_items(app);
			std::vector<Account> accIdr;
			accIdr.reserve(app.accounts.size());
			for (const auto& a : app.accounts) {
				Account c = a;
				c.openingCents = fx_convert_cents(app, a.openingCents, a.currency);
				accIdr.push_back(std::move(c));
			}
			const auto today = std::chrono::sys_days{ std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()) } };
			app.netWorth = compute_net_worth(idr, accIdr, today);

			SendMessageW(app.ui.listAccounts, WM_SETREDRAW, FALSE, 0);
			ListView_DeleteAllItems(app.ui.listAccounts);
			for (int row = 0; row < static_cast<int>(app.netWorth.accounts.size()); ++row) {
				const auto& b = app.netWorth.accounts[static_cast<std::size_t>(row)];
				LVITEMW lvi{};
				lvi.mask = LVIF_TEXT;
				lvi.iItem = row;
				std::wstring nW = utf8_to_wide(b.name);
				lvi.pszText = nW.data();
				ListView_InsertItem(app.ui.listAccounts, &lvi);
				std::wstring ccyW = utf8_to_wide(b.currency);
				ListView_SetItemText(app.ui.listAccounts, row, 1, ccyW.data());
				std::wstring opW = format_cents_w(b.openingCents);
				ListView_SetItemText(app.ui.listAccounts, row, 2, opW.data());
				std::wstring balW = format_cents_w(b.balanceCents);
				ListView_SetItemText(app.ui.listAccounts, row, 3, balW.data());
				std::wstring cntW = std::to_wstring(b.txnCount);
				ListView_SetItemText(app.ui.listAccounts, row, 4, cntW.data());
			}
			SendMessageW(app.ui.listAccounts, WM_SETREDRAW, TRUE, 0);
			InvalidateRect(app.ui.listAccounts, nullptr, TRUE);
			InvalidateRect(app.ui.chartNetWorth, nullptr, TRUE);
		}

		// Tab 6: Goals + Cash Flow (all-items, IDR)
		{
			const auto idr = idr_items(app);
			const auto today = std::chrono::sys_days{ std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()) } };

			SendMessageW(app.ui.listGoals, WM_SETREDRAW, FALSE, 0);
			ListView_DeleteAllItems(app.ui.listGoals);
			for (int row = 0; row < static_cast<int>(app.goals.size()); ++row) {
				const auto& g = app.goals[static_cast<std::size_t>(row)];
				const auto ev = evaluate_goal(g, idr, today);
				LVITEMW lvi{};
				lvi.mask = LVIF_TEXT;
				lvi.iItem = row;
				std::wstring nW = utf8_to_wide(g.name);
				lvi.pszText = nW.data();
				ListView_InsertItem(app.ui.listGoals, &lvi);
				std::wstring tgtW = format_cents_w(g.targetCents);
				ListView_SetItemText(app.ui.listGoals, row, 1, tgtW.data());
				std::wstring svW = format_cents_w(g.savedCents);
				ListView_SetItemText(app.ui.listGoals, row, 2, svW.data());
				// Save/mo: override user, atau "auto <rate>" — rate = rata-rata
				// net bulanan (basis sama dgn Cash-Flow Forecast).
				std::wstring smoW;
				if (g.monthlySaveCents > 0) {
					smoW = format_cents_w(g.monthlySaveCents);
				}
				else if (ev.monthlyNetCents > 0.0) {
					smoW = L"auto " + format_compact_idr_w(ev.monthlyNetCents / 100.0);
				}
				else {
					smoW = L"auto";
				}
				ListView_SetItemText(app.ui.listGoals, row, 3, smoW.data());
				wchar_t pctBuf[24]{};
				swprintf_s(pctBuf, L"%.0f%%", ev.progressPct);
				ListView_SetItemText(app.ui.listGoals, row, 4, pctBuf);
				std::wstring dlW = g.deadline.ok() ? format_date_w(g.deadline) : L"-";
				ListView_SetItemText(app.ui.listGoals, row, 5, dlW.data());
				std::wstring pjW = (ev.projectedDate && ev.projectedDate->ok()) ? format_date_w(*ev.projectedDate) : L"-";
				ListView_SetItemText(app.ui.listGoals, row, 6, pjW.data());
				std::wstring status;
				if (!ev.valid) {
					status = L"N/A";
				}
				else if (ev.monthsNeeded < 0) {
					status = L"No savings";
				}
				else if (ev.monthsNeeded == 0) {
					status = L"Reached";
				}
				else {
					wchar_t sb[160]{};
					if (ev.onTrack) {
						swprintf_s(sb, L"On track ~%dmo", ev.monthsNeeded);
					}
					else {
						int lateMo = 0;
						if (g.deadline.ok() && ev.projectedDate && ev.projectedDate->ok()) {
							// Selisih dalam hari -> bulan (30.44 hari/bln), tanggal
							// yang sama dengan kolom Projected & Deadline.
							const auto pDays = std::chrono::sys_days{ *ev.projectedDate };
							const auto dDays = std::chrono::sys_days{ g.deadline };
							lateMo = static_cast<int>(std::lround(
								static_cast<double>((pDays - dDays).count()) / 30.4375));
							if (lateMo < 0) lateMo = 0;
						}
						// Sinkron dgn deadline: kalau Behind, tampilkan laju tabung
						// yang dibutuhkan per bulan agar tepat waktu.
						if (lateMo > 0 && g.deadline.ok()) {
							const auto dlDays = std::chrono::sys_days{ g.deadline };
							const double monthsLeft = std::max(0.0,
								static_cast<double>((dlDays - today).count()) / 30.4375);
							const std::int64_t remaining = g.targetCents - g.savedCents;
							if (monthsLeft > 0.05 && remaining > 0) {
								const double req = static_cast<double>(remaining) / monthsLeft;
								const std::wstring reqW = format_compact_idr_w(req / 100.0);
								swprintf_s(sb, L"Behind ~%dmo (need %s/mo)", lateMo, reqW.c_str());
							}
							else swprintf_s(sb, L"Behind ~%dmo", lateMo);
						}
						else if (lateMo > 0) swprintf_s(sb, L"Behind ~%dmo", lateMo);
						else swprintf_s(sb, L"Behind");
					}
					status = sb;
				}
				ListView_SetItemText(app.ui.listGoals, row, 7, const_cast<LPWSTR>(status.c_str()));
			}
			SendMessageW(app.ui.listGoals, WM_SETREDRAW, TRUE, 0);
			InvalidateRect(app.ui.listGoals, nullptr, TRUE);

			app.cashflow = forecast_cashflow_monthly(idr, 6);
			SendMessageW(app.ui.listCashflow, WM_SETREDRAW, FALSE, 0);
			ListView_DeleteAllItems(app.ui.listCashflow);
			for (int row = 0; row < static_cast<int>(app.cashflow.size()); ++row) {
				const auto& m = app.cashflow[static_cast<std::size_t>(row)];
				LVITEMW lvi{};
				lvi.mask = LVIF_TEXT;
				lvi.iItem = row;
				wchar_t ymBuf[16]{};
				swprintf_s(ymBuf, L"%04d-%02u", m.year, m.month);
				lvi.pszText = ymBuf;
				ListView_InsertItem(app.ui.listCashflow, &lvi);
				std::wstring incW = format_cents_w(static_cast<std::int64_t>(std::llround(m.incomeCents)));
				ListView_SetItemText(app.ui.listCashflow, row, 1, incW.data());
				std::wstring expW = format_cents_w(static_cast<std::int64_t>(std::llround(m.expenseCents)));
				ListView_SetItemText(app.ui.listCashflow, row, 2, expW.data());
				std::wstring netW = format_cents_w(static_cast<std::int64_t>(std::llround(m.netCents)));
				ListView_SetItemText(app.ui.listCashflow, row, 3, netW.data());
				// CI net 80% = income CI dikombinasikan dengan expense CI
				const double netLo = m.incomeLo80 - m.expenseHi80;
				const double netHi = m.incomeHi80 - m.expenseLo80;
				std::wstring ciW = L"[" + format_cents_w(static_cast<std::int64_t>(std::llround(netLo)))
					+ L" .. " + format_cents_w(static_cast<std::int64_t>(std::llround(netHi))) + L"]";
				ListView_SetItemText(app.ui.listCashflow, row, 4, ciW.data());
			}
			SendMessageW(app.ui.listCashflow, WM_SETREDRAW, TRUE, 0);
			InvalidateRect(app.ui.listCashflow, nullptr, TRUE);
		}

		// Tab 0 (Home): 10 transaksi terbaru berdasarkan tanggal (desc)
		{
			std::vector<std::size_t> ord(items.size());
			std::iota(ord.begin(), ord.end(), std::size_t{ 0 });
			std::sort(ord.begin(), ord.end(), [&](std::size_t a, std::size_t b) {
				const auto& ea = items[a];
				const auto& eb = items[b];
				if (ea.date != eb.date) return ea.date > eb.date;
				return a > b;
			});
			SendMessageW(app.ui.listRecent, WM_SETREDRAW, FALSE, 0);
			ListView_DeleteAllItems(app.ui.listRecent);
			const std::size_t nRecent = std::min<std::size_t>(ord.size(), 10);
			for (std::size_t r = 0; r < nRecent; ++r) {
				const auto& e = items[ord[r]];
				const int row = static_cast<int>(r);
				LVITEMW lvi{};
				lvi.mask = LVIF_TEXT;
				lvi.iItem = row;
				std::wstring dW = format_date_w(e.date);
				lvi.pszText = dW.data();
				ListView_InsertItem(app.ui.listRecent, &lvi);
				std::wstring kW = e.kind == EntryKind::Transfer ? L"Transfer" : (is_income(e) ? L"Income" : L"Expense");
				ListView_SetItemText(app.ui.listRecent, row, 1, kW.data());
				std::wstring cW = entry_category_wide(e);
				ListView_SetItemText(app.ui.listRecent, row, 2, cW.data());
				std::wstring aW = format_cents_w(e.amountCents);
				ListView_SetItemText(app.ui.listRecent, row, 3, aW.data());
				std::wstring accW = utf8_to_wide(e.account);
				ListView_SetItemText(app.ui.listRecent, row, 4, accW.empty() ? const_cast<LPWSTR>(L"-") : accW.data());
				std::wstring descW = utf8_to_wide(e.description);
				ListView_SetItemText(app.ui.listRecent, row, 5, descW.data());
			}
			SendMessageW(app.ui.listRecent, WM_SETREDRAW, TRUE, 0);
			InvalidateRect(app.ui.listRecent, nullptr, TRUE);
		}

		refresh_form_completions(app);

		InvalidateRect(app.ui.kpiPanel, nullptr, TRUE);
		InvalidateRect(app.ui.dashboardPanel, nullptr, TRUE);
		InvalidateRect(app.ui.chartCategory, nullptr, TRUE);
		InvalidateRect(app.ui.trendChart, nullptr, TRUE);
		InvalidateRect(app.ui.paretoChart, nullptr, TRUE);
		InvalidateRect(app.ui.budgetPanel, nullptr, TRUE);
		InvalidateRect(app.ui.heatmapPanel, nullptr, TRUE);
		InvalidateRect(app.ui.insightsPanel, nullptr, TRUE);

		const auto diff = diff_snapshots(app.lastSavedSnapshot, items);
		const std::int64_t var95Cents = static_cast<std::int64_t>(std::llround(app.snapshot.tailRisk.var95Cents));

		wchar_t st[512]{};
		swprintf_s(
			st,
			L"%sRows %zu/%zu | Diff:%s%s | Runway med: %.0f d | Risk95/day: %s | Conc: %.0f %s| Undo:%zu Redo:%zu | %sCtrl+S Save",
			app.dirty ? L"[UNSAVED] " : L"",
			app.visibleIndices.size(),
			items.size(),
			diff.deltaCents >= 0 ? L"+" : L"",
			format_cents_w(diff.deltaCents).c_str(),
			app.snapshot.mcRunway.p50Days,
			format_cents_w(var95Cents).c_str(),
			app.snapshot.hhi,
			app.snapshot.drift.regimeShift ? L"[TREND] " : L"",
			app.undoStack.size(),
			app.redoStack.size(),
			app.simActive ? L"[WHAT-IF] " : L"");
		set_status(app, st);
	}

	int chart_row_height(HWND hChart) {
		RECT rc{};
		GetClientRect(hChart, &rc);
		const int topY = 44;
		const int avail = static_cast<int>(rc.bottom) - topY - 16;
		return std::max(38, avail / static_cast<int>(std::size(kCategories)));
	}

	// Proyeksikan next-due per rule: majukan dari lastDay sampai >= today,
	// lalu cek apakah jatuh tempo dalam N hari ke depan.
	std::pair<std::int64_t, std::size_t> upcoming_recurring_30d(
		std::span<const RecurringRule> rules, int horizonDays = 30) {
		const auto today = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
		const auto horizon = today + std::chrono::days{ horizonDays };
		std::int64_t total = 0;
		std::size_t n = 0;
		for (const auto& r : rules) {
			const auto due = rule_next_due(r, today);
			if (due != std::chrono::sys_days{} && due <= horizon) {
				total += r.avgAmountCents;
				++n;
			}
		}
		return { total, n };
	}

	void draw_kpi_cards(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgApp);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		const auto& stats = app.snapshot.dist;
		std::int64_t expCents = 0, incCents = 0;
		if (app.controller) {
			for (const auto& e : app.controller->items()) {
				const std::int64_t bc = fx_base_cents(app, e);
				if (is_income(e)) incCents += bc;
				else if (is_expense(e)) expCents += bc;
			}
		}
		const std::int64_t netCents = incCents - expCents;
		const double savRate = (incCents > 0) ? (static_cast<double>(netCents) / static_cast<double>(incCents) * 100.0) : 0.0;
		wchar_t savBuf[48]{};
		swprintf_s(savBuf, L"%.1f%%", savRate);

		struct Card {
			const wchar_t* label;
			std::wstring value;
			COLORREF accent;
		} cards[6]{
			{ L"EXPENSES", format_cents_w(expCents), RGB(220, 38, 38) },
			{ L"INCOME", format_cents_w(incCents), RGB(13, 148, 136) },
			{ L"NET SAVINGS", format_cents_w(netCents), RGB(37, 99, 235) },
			{ L"SAVINGS RATE", savBuf, RGB(79, 70, 229) },
			{ L"FILTERED NET", format_cents_w(app.filteredIncomeCents - app.filteredTotalCents), RGB(2, 132, 199) },
			{ L"MEDIAN / TXN", format_cents_w(static_cast<std::int64_t>(std::llround(stats.medianCents))), RGB(217, 119, 6) }
		};

		const int gap = 10;
		const int cardW = std::max(80, (w - gap * 5) / 6);

		for (int i = 0; i < 6; ++i) {
			const int left = i * (cardW + gap);
			const int right = (i == 5) ? w : (left + cardW);
			RECT c{ left, 0, right, h };

			HBRUSH brCard = CreateSolidBrush(app.ui.theme.bgCard);
			FillRect(mem, &c, brCard);
			DeleteObject(brCard);

			RECT bar{ left, 0, left + 4, h };
			HBRUSH brBar = CreateSolidBrush(cards[i].accent);
			FillRect(mem, &bar, brBar);
			DeleteObject(brBar);

			HPEN pen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
			HGDIOBJ oldPen = SelectObject(mem, pen);
			HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
			Rectangle(mem, c.left, c.top, c.right, c.bottom);
			SelectObject(mem, oldBrush);
			SelectObject(mem, oldPen);
			DeleteObject(pen);

			SetBkMode(mem, TRANSPARENT);
			SetTextColor(mem, app.ui.theme.textMuted);
			SelectObject(mem, app.ui.fontBody);
			RECT rLbl{ left + 14, 8, right - 10, 28 };
			DrawTextW(mem, cards[i].label, -1, &rLbl, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

			SetTextColor(mem, app.ui.theme.textMain);
			SelectObject(mem, app.ui.fontKpi);
			RECT rVal{ left + 14, 28, right - 10, h - 6 };
			DrawTextW(mem, cards[i].value.c_str(), -1, &rVal, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
		}

		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_category_chart(HWND hChart, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hChart, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN pen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, pen);
		HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
		Rectangle(mem, 0, 0, w, h);
		SelectObject(mem, oldBrush);
		SelectObject(mem, oldPen);
		DeleteObject(pen);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		const wchar_t* title = app.chartUseFiltered ? L"Total per Category (Click to Filter)" : L"Total per Category (All)";
		TextOutW(mem, 14, 12, title, static_cast<int>(wcslen(title)));

		const auto& metrics = app.snapshot.metrics;

		std::int64_t values[std::size(kCategories)]{};
		double maxAbs = 0.0;
		for (const auto& m : metrics) {
			const std::size_t idx = static_cast<std::size_t>(m.ec);
			values[idx] = m.sumCents;
			maxAbs = std::max(maxAbs, std::abs(static_cast<double>(m.sumCents)));
		}

		if (maxAbs <= 0.0) {
			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, 44, L"No data for current scope.", 26);
			BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
			SelectObject(mem, oldBmp);
			DeleteObject(bmp);
			DeleteDC(mem);
			return;
		}

		const int topY = 44;
		const int rowH = chart_row_height(hChart);
		const int barLeft = 14;
		const int barMaxW = std::max(40, w - 125);

		for (std::size_t i = 0; i < std::size(kCategories); ++i) {
			const int y = topY + static_cast<int>(i) * rowH;
			double share = 0.0;
			for (const auto& m : metrics) {
				if (static_cast<std::size_t>(m.ec) == i) {
					share = m.sharePct;
					break;
				}
			}

			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMain);
			wchar_t lbl[96]{};
			swprintf_s(lbl, L"%s  (%.0f%%)", kCategories[i], share);
			TextOutW(mem, barLeft, y, lbl, static_cast<int>(wcslen(lbl)));

			const int trackY = y + 20;
			fill_rounded_rect(mem, barLeft, trackY, barLeft + barMaxW, trackY + 12, 6,
				app.ui.theme.track);

			const double ratio = std::abs(static_cast<double>(values[i])) / maxAbs;
			const int barW = static_cast<int>(std::clamp(ratio, 0.0, 1.0) * static_cast<double>(barMaxW));
			if (barW > 0) {
				fill_rounded_rect(mem, barLeft, trackY, barLeft + barW, trackY + 12, 6, kPalette[i]);
			}

			SetTextColor(mem, app.ui.theme.textMuted);
			std::wstring amt = format_cents_w(values[i]);
			RECT rAmt{ barLeft + barMaxW + 8, trackY - 3, w - 10, trackY + 16 };
			DrawTextW(mem, amt.c_str(), -1, &rAmt, DT_SINGLELINE | DT_RIGHT | DT_VCENTER);
		}

		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_trend_ema_chart(HWND hChart, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hChart, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 12, L"Daily Spend + 10/20 Moving Avg", 30);

		const auto scope = active_scope_items(app);
		const auto pts = compute_daily_ema(scope);

		if (pts.size() < 2) {
			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, 46, L"Need at least 2 distinct days to draw trend.", 44);
			SelectObject(mem, oldBrush);
			SelectObject(mem, oldPen);
			DeleteObject(borderPen);
			BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
			SelectObject(mem, oldBmp);
			DeleteObject(bmp);
			DeleteDC(mem);
			return;
		}

		double maxY = 1.0;
		for (const auto& p : pts) maxY = std::max({ maxY, p.actualCents, p.ema10, p.ema20 });

		const int left = 56;
		const int right = std::max(left + 20, w - 24);
		const int top = 46;
		const int bottom = std::max(top + 20, h - 42);

		// Grid horizontal per kuartil + label sumbu-Y (nilai IDR)
		SetTextColor(mem, app.ui.theme.textMuted);
		SelectObject(mem, app.ui.fontBody);
		HPEN gridPen = CreatePen(PS_DOT, 1, app.ui.theme.track);
		SelectObject(mem, gridPen);
		for (int k = 0; k <= 4; ++k) {
			const int gy = bottom - static_cast<int>(k * (bottom - top) / 4);
			MoveToEx(mem, left, gy, nullptr); LineTo(mem, right, gy);
			const double vIdr = (maxY * (1.0 - k / 4.0)) / 100.0;
			wchar_t yl[32]{};
			swprintf_s(yl, L"%.0f", vIdr);
			TextOutW(mem, 4, gy - 7, yl, static_cast<int>(wcslen(yl)));
		}
		// sumbu-Y kiri solid
		SelectObject(mem, borderPen);
		MoveToEx(mem, left, top, nullptr); LineTo(mem, left, bottom);

		auto series_pts = [&](auto getter) {
			std::vector<POINT> v;
			v.reserve(pts.size());
			for (std::size_t i = 0; i < pts.size(); ++i) {
				const double tx = static_cast<double>(i) / static_cast<double>(pts.size() - 1);
				const int x = left + static_cast<int>(tx * static_cast<double>(right - left));
				const double val = std::max(0.0, getter(pts[i]));
				const int y = bottom - static_cast<int>((val / maxY) * static_cast<double>(bottom - top));
				v.push_back(POINT{ x, y });
			}
			return v;
		};

		draw_smooth_polyline(mem, series_pts([](const EmaPoint& p) { return p.actualCents; }), RGB(148, 163, 184), 1.0f);
		draw_smooth_polyline(mem, series_pts([](const EmaPoint& p) { return p.ema10; }), RGB(37, 99, 235), 2.0f);
		draw_smooth_polyline(mem, series_pts([](const EmaPoint& p) { return p.ema20; }), RGB(217, 119, 6), 2.0f);

		SelectObject(mem, app.ui.fontBody);
		SetTextColor(mem, RGB(37, 99, 235));
		TextOutW(mem, left, bottom + 12, L"\u25A0 MA 10", 7);
		SetTextColor(mem, RGB(217, 119, 6));
		TextOutW(mem, left + 95, bottom + 12, L"\u25A0 MA 20", 7);
		SetTextColor(mem, RGB(100, 116, 139));
		TextOutW(mem, left + 190, bottom + 12, L"\u2500 Daily", 7);

		// Label tanggal: pertama / tengah / terakhir
		SetTextColor(mem, app.ui.theme.textMuted);
		auto date_lbl = [](const EmaPoint& p) {
			const auto ymd = std::chrono::year_month_day{ p.date };
			wchar_t b[16]{};
			swprintf_s(b, L"%02u-%02u", static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
			return std::wstring(b);
		};
		const std::wstring dFirst = date_lbl(pts.front());
		const std::wstring dMid = date_lbl(pts[pts.size() / 2]);
		const std::wstring dLast = date_lbl(pts.back());
		TextOutW(mem, left, bottom + 26, dFirst.c_str(), static_cast<int>(dFirst.size()));
		SIZE msz{};
		GetTextExtentPoint32W(mem, dMid.c_str(), static_cast<int>(dMid.size()), &msz);
		TextOutW(mem, left + (right - left) / 2 - msz.cx / 2, bottom + 26, dMid.c_str(), static_cast<int>(dMid.size()));
		GetTextExtentPoint32W(mem, dLast.c_str(), static_cast<int>(dLast.size()), &msz);
		TextOutW(mem, right - msz.cx, bottom + 26, dLast.c_str(), static_cast<int>(dLast.size()));

		SelectObject(mem, oldBrush);
		SelectObject(mem, oldPen);
		DeleteObject(gridPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_networth_header(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);
		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);
		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 8, L"Net Worth (IDR, all accounts)", 28);

		const auto& nw = app.netWorth;
		const std::int64_t latest = nw.series.empty() ? 0 : nw.series.back().totalCents;
		wchar_t buf[256]{};
		swprintf_s(buf, L"Total: %s | Accounts: %zu | Unassigned: %s",
			format_cents_w(latest).c_str(),
			nw.accounts.size(),
			format_cents_w(nw.unassignedCents).c_str());
		SelectObject(mem, app.ui.fontBody);
		SetTextColor(mem, app.ui.theme.textMuted);
		TextOutW(mem, 14, 22, buf, static_cast<int>(wcslen(buf)));

		SelectObject(mem, oldBrush);
		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	std::wstring fit_text_w(HDC hdc, HFONT font, const std::wstring& s, int maxW);

	void draw_networth_chart(HWND hChart, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hChart, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);
		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);
		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		const auto& series = app.netWorth.series;
		if (series.size() < 2) {
			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, 20, L"No data yet - add accounts below or log transactions.", static_cast<int>(wcslen(L"No data yet - add accounts below or log transactions.")));
			SelectObject(mem, oldBrush);
			SelectObject(mem, oldPen);
			DeleteObject(borderPen);
			BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
			SelectObject(mem, oldBmp);
			DeleteObject(bmp);
			DeleteDC(mem);
			return;
		}

		std::int64_t minV = series.front().totalCents;
		std::int64_t maxV = series.front().totalCents;
		for (const auto& p : series) {
			minV = std::min(minV, p.totalCents);
			maxV = std::max(maxV, p.totalCents);
		}
		if (maxV == minV) { maxV = minV + 1; }
		// beri padding agar garis tidak nempel tepi
		const std::int64_t pad = (maxV - minV) / 10 + 1;
		minV -= pad; maxV += pad;

		const int left = 90;
		// Sisakan panel kanan untuk komposisi akun jika lebar cukup.
		const int compW = (w >= 860) ? 320 : 0;
		const int right = std::max(left + 20, w - 20 - compW);
		const int top = 16;
		const int bottom = std::max(top + 20, h - 30);

		SetTextColor(mem, app.ui.theme.textMuted);
		SelectObject(mem, app.ui.fontBody);

		// Grid horizontal per kuartil + label sumbu-Y
		HPEN gridPen = CreatePen(PS_DOT, 1, app.ui.theme.track);
		SelectObject(mem, gridPen);
		for (int k = 0; k <= 4; ++k) {
			const int gy = bottom - static_cast<int>(k * (bottom - top) / 4);
			MoveToEx(mem, left, gy, nullptr); LineTo(mem, right, gy);
			const std::int64_t vq = minV + static_cast<std::int64_t>(
				static_cast<double>(maxV - minV) * k / 4.0);
			wchar_t yl[32]{};
			swprintf_s(yl, L"%.1fM", cents_to_double(vq) / 1e6);
			TextOutW(mem, 4, gy - 7, yl, static_cast<int>(wcslen(yl)));
		}
		// garis zero (lebih tegas dari grid)
		if (minV < 0 && maxV > 0) {
			const int zy = bottom - static_cast<int>((0 - minV) * (bottom - top) / (maxV - minV));
			HPEN zeroPen = CreatePen(PS_SOLID, 1, RGB(148, 163, 184));
			SelectObject(mem, zeroPen);
			MoveToEx(mem, left, zy, nullptr); LineTo(mem, right, zy);
			SelectObject(mem, gridPen);
			DeleteObject(zeroPen);
		}

		// Area fill di bawah garis (poligon ke sumbu bawah)
		const double span = static_cast<double>(maxV - minV);
		std::vector<POINT> areaPts;
		areaPts.reserve(series.size() + 2);
		for (std::size_t i = 0; i < series.size(); ++i) {
			const double tx = static_cast<double>(i) / static_cast<double>(series.size() - 1);
			const int x = left + static_cast<int>(tx * static_cast<double>(right - left));
			const double v = static_cast<double>(series[i].totalCents - minV);
			const int y = bottom - static_cast<int>((v / span) * static_cast<double>(bottom - top));
			areaPts.push_back(POINT{ x, y });
		}
		if (areaPts.size() >= 2) {
			std::vector<POINT> poly = areaPts;
			poly.push_back(POINT{ areaPts.back().x, bottom });
			poly.push_back(POINT{ areaPts.front().x, bottom });
			fill_smooth_polygon(mem, poly, RGB(191, 219, 254));
		}

		draw_smooth_polyline(mem, areaPts, RGB(37, 99, 235), 2.0f);
		// titik pada nilai terakhir
		if (!areaPts.empty()) {
			HBRUSH brDot = CreateSolidBrush(RGB(37, 99, 235));
			HGDIOBJ od = SelectObject(mem, brDot);
			HGDIOBJ opd = SelectObject(mem, GetStockObject(NULL_PEN));
			const POINT& lp = areaPts.back();
			Ellipse(mem, lp.x - 4, lp.y - 4, lp.x + 5, lp.y + 5);
			SelectObject(mem, opd);
			SelectObject(mem, od);
			DeleteObject(brDot);
		}

		// label tanggal pertama & terakhir
		SelectObject(mem, app.ui.fontBody);
		SetTextColor(mem, app.ui.theme.textMuted);
		wchar_t d0[24]{}, d1[24]{};
		swprintf_s(d0, L"%04d-%02u-%02u",
			static_cast<int>(std::chrono::year_month_day{ series.front().day }.year()),
			static_cast<unsigned>(std::chrono::year_month_day{ series.front().day }.month()),
			static_cast<unsigned>(std::chrono::year_month_day{ series.front().day }.day()));
		swprintf_s(d1, L"%04d-%02u-%02u",
			static_cast<int>(std::chrono::year_month_day{ series.back().day }.year()),
			static_cast<unsigned>(std::chrono::year_month_day{ series.back().day }.month()),
			static_cast<unsigned>(std::chrono::year_month_day{ series.back().day }.day()));
		TextOutW(mem, left, bottom + 10, d0, static_cast<int>(wcslen(d0)));
		TextOutW(mem, right - 80, bottom + 10, d1, static_cast<int>(wcslen(d1)));

		// ---- Komposisi per akun (panel kanan) ----
		if (compW > 0 && !app.netWorth.accounts.empty()) {
			const int px = right + 24;          // padding kiri panel
			const int pw = w - px - 14;         // lebar panel sampai tepi
			SelectObject(mem, app.ui.fontBold);
			SetTextColor(mem, app.ui.theme.textMain);
			TextOutW(mem, px, 10, L"Composition", 11);

			std::vector<std::size_t> ord(app.netWorth.accounts.size());
			for (std::size_t i = 0; i < ord.size(); ++i) ord[i] = i;
			std::sort(ord.begin(), ord.end(), [&](std::size_t a, std::size_t b) {
				return std::llabs(app.netWorth.accounts[a].balanceCents)
					> std::llabs(app.netWorth.accounts[b].balanceCents);
			});
			std::int64_t maxAbs = 1;
			for (const auto& a : app.netWorth.accounts)
				maxAbs = std::max(maxAbs, std::llabs(a.balanceCents));

			HPEN divPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
			HGDIOBJ odv = SelectObject(mem, divPen);
			MoveToEx(mem, right + 12, 6, nullptr);
			LineTo(mem, right + 12, bottom + 10);
			SelectObject(mem, odv);
			DeleteObject(divPen);

			// Tiap baris: nama + saldo di atas, bar penuh di bawah.
			// rowH menyesuaikan jumlah akun agar semua muat tanpa scroll.
			const int availH = bottom + 8 - 34;
			const int nAcc = static_cast<int>(ord.size());
			int rowH2 = 42;
			bool compact = false;
			if (nAcc > 0 && availH / nAcc < 34) {
				// Terlalu banyak akun: baris kompak 1 baris (nama + saldo).
				compact = true;
				rowH2 = std::clamp(availH / nAcc, 18, 26);
			}
			else if (nAcc > 0) {
				rowH2 = std::clamp(availH / nAcc, 30, 42);
			}
			const int maxRows = std::max(0, availH / rowH2);
			const std::size_t shown = std::min<std::size_t>(ord.size(), static_cast<std::size_t>(maxRows));
			for (std::size_t r = 0; r < shown; ++r) {
				const auto& b = app.netWorth.accounts[ord[r]];
				const int ry = 34 + static_cast<int>(r) * rowH2;

				SelectObject(mem, app.ui.fontBody);
				std::wstring balW = format_cents_w(b.balanceCents);
				SIZE bsz{};
				GetTextExtentPoint32W(mem, balW.c_str(), static_cast<int>(balW.size()), &bsz);
				const int nameMaxW = pw - bsz.cx - 12;

				if (compact) {
					// Baris tunggal: kotak warna + nama + saldo
					SetTextColor(mem, app.ui.theme.textMain);
					const std::wstring nm = fit_text_w(mem, app.ui.fontBody, utf8_to_wide(b.name), nameMaxW - 18);
					TextOutW(mem, px + 14, ry + 3, nm.c_str(), static_cast<int>(nm.size()));
					SetTextColor(mem, kPalette[r % (sizeof(kPalette) / sizeof(kPalette[0]))]);
					TextOutW(mem, px, ry + 3, L"■", 1);
					SetTextColor(mem, app.ui.theme.textMuted);
					TextOutW(mem, px + pw - bsz.cx, ry + 3, balW.c_str(), static_cast<int>(balW.size()));
					continue;
				}

				// Baris 1: nama (kiri) + saldo (kanan)
				SetTextColor(mem, app.ui.theme.textMain);
				const std::wstring nm = fit_text_w(mem, app.ui.fontBody, utf8_to_wide(b.name), nameMaxW);
				TextOutW(mem, px, ry, nm.c_str(), static_cast<int>(nm.size()));
				SetTextColor(mem, app.ui.theme.textMuted);
				TextOutW(mem, px + pw - bsz.cx, ry, balW.c_str(), static_cast<int>(balW.size()));

				// Baris 2: bar proporsional terhadap saldo absolut terbesar
				const int by = ry + 17;
				const int bh = 9;
				const double frac = std::clamp<double>(
					static_cast<double>(std::llabs(b.balanceCents)) / static_cast<double>(maxAbs),
					0.015, 1.0);
				const int bw = static_cast<int>(frac * static_cast<double>(pw));
				fill_rounded_rect(mem, px, by, px + bw, by + bh, 4,
					kPalette[r % (sizeof(kPalette) / sizeof(kPalette[0]))]);
			}
			if (ord.size() > shown) {
				SelectObject(mem, app.ui.fontBody);
				SetTextColor(mem, app.ui.theme.textMuted);
				wchar_t more[48]{};
				swprintf_s(more, L"+%zu more (see table below)", ord.size() - shown);
				TextOutW(mem, px, 34 + static_cast<int>(shown) * rowH2, more, static_cast<int>(wcslen(more)));
			}
		}

		SelectObject(mem, oldBrush);
		SelectObject(mem, oldPen);
		DeleteObject(gridPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_pareto_chart(HWND hChart, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hChart, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 12, L"Pareto 80/20 - Cumulative Share", static_cast<int>(wcslen(L"Pareto 80/20 - Cumulative Share")));

		const auto& metrics = app.snapshot.metrics;

		const int left = 46;
		const int right = std::max(left + 20, w - 20);
		const int top = 46;
		const int bottom = std::max(top + 20, h - 42);
		const int n = static_cast<int>(metrics.size());
		const int slotW = (right - left) / std::max(1, n);

		// Grid horizontal per 25% + label sumbu-Y
		HPEN gridPen = CreatePen(PS_DOT, 1, app.ui.theme.track);
		SelectObject(mem, gridPen);
		SetTextColor(mem, app.ui.theme.textMuted);
		SelectObject(mem, app.ui.fontBody);
		for (int k = 1; k <= 4; ++k) {
			const int gy = bottom - static_cast<int>(k * (bottom - top) / 4);
			MoveToEx(mem, left, gy, nullptr); LineTo(mem, right, gy);
			wchar_t gl[16]{};
			const int pct = k * 25;
			swprintf_s(gl, L"%d%%", pct);
			TextOutW(mem, 14, gy - 7, gl, static_cast<int>(wcslen(gl)));
		}
		SelectObject(mem, borderPen);

		std::vector<POINT> linePts;
		linePts.reserve(metrics.size());

		for (int i = 0; i < n; ++i) {
			const auto& m = metrics[static_cast<std::size_t>(i)];
			const int x0 = left + i * slotW + 4;
			const int x1 = std::max(x0 + 4, left + (i + 1) * slotW - 4);
			const int barH = static_cast<int>((m.sharePct / 100.0) * static_cast<double>(bottom - top));
			RECT bar{ x0, bottom - barH, x1, bottom };
			fill_rounded_rect(mem, bar.left, bar.top, bar.right, bar.bottom, 5,
				kPalette[static_cast<std::size_t>(m.ec)]);

			const int cx = (x0 + x1) / 2;
			const int cy = bottom - static_cast<int>((m.cumulativePct / 100.0) * static_cast<double>(bottom - top));
			linePts.push_back(POINT{ cx, cy });

			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMuted);
			wchar_t abbr[8]{};
			wcsncpy_s(abbr, category_to_wide(m.ec).data(), 4);
			TextOutW(mem, x0, bottom + 10, abbr, static_cast<int>(wcslen(abbr)));
		}

		// Garis referensi 80% (Pareto rule)
		{
			const int y80 = bottom - static_cast<int>(0.8 * static_cast<double>(bottom - top));
			HPEN p80 = CreatePen(PS_DASH, 1, RGB(100, 116, 139));
			HGDIOBJ o80 = SelectObject(mem, p80);
			MoveToEx(mem, left, y80, nullptr); LineTo(mem, right, y80);
			SelectObject(mem, o80);
			DeleteObject(p80);
		}

		if (linePts.size() >= 2) {
			draw_smooth_polyline(mem, linePts, RGB(220, 38, 38), 2.0f);
			// Titik di tiap puncak kumulatif
			HBRUSH brDot = CreateSolidBrush(RGB(220, 38, 38));
			HGDIOBJ od = SelectObject(mem, brDot);
			HGDIOBJ opd = SelectObject(mem, GetStockObject(NULL_PEN));
			for (const auto& p : linePts) {
				Ellipse(mem, p.x - 3, p.y - 3, p.x + 4, p.y + 4);
			}
			SelectObject(mem, opd);
			SelectObject(mem, od);
			DeleteObject(brDot);
		}

		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_budget_burn_panel(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 12, L"Budget vs Actual & Burn Rate", 28);

		const auto scope = active_scope_items(app);

		std::int64_t actualByCat[std::size(kCategories)]{};
		for (const auto& e : scope) {
			if (!is_expense(e)) continue;
			const auto idx = static_cast<std::size_t>(e.ec);
			if (idx < std::size(kCategories)) {
				actualByCat[idx] += e.amountCents;
			}
		}

		// Tinggi baris dinamis: 7 kategori harus selalu muat di atas footer burn-rate,
		// berapapun tinggi panel (window bisa di-resize kecil).
		// Scope month untuk pace projection (sama dengan burn-rate di footer).
		int scopeYear = 0;
		unsigned scopeMonth = 0;
		if (!scope.empty()) {
			if (app.monthSel > 0 && app.monthSel <= static_cast<int>(app.monthBuckets.size())) {
				scopeYear = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].year;
				scopeMonth = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].month;
			}
			else {
				scopeYear = static_cast<int>(scope.back().date.year());
				scopeMonth = static_cast<unsigned>(scope.back().date.month());
			}
		}
		const auto todayDays = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
		const double elapsedRatio = (scopeYear > 0)
			? month_elapsed_ratio(scopeYear, scopeMonth, todayDays) : 1.0;

		const int nCat = static_cast<int>(std::size(kCategories));
		const int rowH = std::clamp((h - 58 - 64) / nCat, 26, 46);
		const int barH = std::min(12, rowH - 18);

		int y = 58;
		std::int64_t totalBudget = 0;
		for (std::size_t i = 0; i < static_cast<std::size_t>(nCat); ++i) {
			const std::int64_t actual = actualByCat[i];
			const std::int64_t bgt = app.budgetsCents[i];
			totalBudget += bgt;

			const double ratio = (bgt > 0) ? (static_cast<double>(actual) / static_cast<double>(bgt)) : 0.0;
			const double projRatio = projected_budget_ratio(ratio, elapsedRatio);

			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMain);
			wchar_t line[192]{};
			swprintf_s(line, L"%s: %s / %s (%.0f%%>%.0f%%)", kCategories[i],
				format_cents_w(actual).c_str(), format_cents_w(bgt).c_str(),
				ratio * 100.0, projRatio * 100.0);
			TextOutW(mem, 14, y, line, static_cast<int>(wcslen(line)));

			const int barTop = y + rowH - barH - 6;
			RECT barBg{ 14, barTop, std::max(80, w - 18), barTop + barH };
			fill_rounded_rect(mem, barBg.left, barBg.top, barBg.right, barBg.bottom, 6,
				app.ui.theme.track);

			const int fillW = static_cast<int>(std::clamp(ratio, 0.0, 1.0) * static_cast<double>(barBg.right - barBg.left));
			COLORREF fillCol = (projRatio > 1.0) ? RGB(220, 38, 38)
				: ((projRatio > 0.8 || ratio > 0.8) ? RGB(217, 119, 6) : RGB(13, 148, 136));
			RECT fill{ barBg.left, barBg.top, barBg.left + fillW, barBg.bottom };
			fill_rounded_rect(mem, fill.left, fill.top, fill.right, fill.bottom, 5, fillCol);

			// Tick pace: posisi seharusnya spend sekarang (elapsed ratio bulan).
			if (elapsedRatio > 0.0 && elapsedRatio < 1.0 && bgt > 0) {
				const int tickX = barBg.left + static_cast<int>(elapsedRatio * static_cast<double>(barBg.right - barBg.left));
				HPEN tickPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
				HGDIOBJ ot = SelectObject(mem, tickPen);
				MoveToEx(mem, tickX, barBg.top - 1, nullptr);
				LineTo(mem, tickX, barBg.bottom + 1);
				SelectObject(mem, ot);
				DeleteObject(tickPen);
			}

			y += rowH;
		}

		if (!scope.empty()) {
			const int yy = scopeYear;
			const unsigned mm = scopeMonth;

			// Budget scope: if a single expense category is filtered, compare
			// against that category's budget only; otherwise use the total.
			std::int64_t scopeBudget = totalBudget;
			if (app.filterSel > 0 && app.filterSel <= static_cast<int>(std::size(kCategories))) {
				scopeBudget = app.budgetsCents[static_cast<std::size_t>(app.filterSel - 1)];
			}
			const auto br = compute_burn_rate(scope, yy, mm, scopeBudget);
			const auto pacing = compute_pacing_summary(br);
			const auto& mc = app.snapshot.mcRunway;

			wchar_t burnTxt[400]{};
			wchar_t p10[16]{}, p50[16]{}, p90[16]{};
			swprintf_s(p10, L"%.0f", mc.p10Days);
			swprintf_s(p50, L"%.0f", mc.p50Days);
			swprintf_s(p90, L"%.0f", mc.p90Days);
			swprintf_s(burnTxt, L"Burn/day: %s | Pacing: %.2f | Sim runway P10/P50/P90: %s/%s/%s d (risk <=30d: %.0f%%)",
				format_cents_w(static_cast<std::int64_t>(std::llround(br.dailyBurnCents))).c_str(),
				pacing.spi, p10, p50, p90, mc.breachProbPct);
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, h - 30, burnTxt, static_cast<int>(wcslen(burnTxt)));
		}

		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	// Pendek teks agar muat dalam maxW piksel (dengan ellipsis).
	std::wstring fit_text_w(HDC hdc, HFONT font, const std::wstring& s, int maxW) {
		if (maxW <= 0) return L"";
		HGDIOBJ of = SelectObject(hdc, font);
		SIZE sz{};
		GetTextExtentPoint32W(hdc, s.c_str(), static_cast<int>(s.size()), &sz);
		if (sz.cx <= maxW) { SelectObject(hdc, of); return s; }
		std::wstring t = s;
		while (t.size() > 4) {
			t.pop_back();
			const std::wstring e = t + L"...";
			GetTextExtentPoint32W(hdc, e.c_str(), static_cast<int>(e.size()), &sz);
			if (sz.cx <= maxW) { SelectObject(hdc, of); return e; }
		}
		SelectObject(hdc, of);
		return L"...";
	}

	void draw_dashboard_panel(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		Rectangle(mem, 0, 0, w, h);
		SetBkMode(mem, TRANSPARENT);

		const auto today = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
		const auto todayYmd = std::chrono::year_month_day{ today };

		// ---- Judul ----
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 8, L"Home", 4);

		// ---- Data ringkasan ----
		std::int64_t nwNow = 0, nwPrev = 0;
		if (!app.netWorth.series.empty()) {
			nwNow = app.netWorth.series.back().totalCents;
			const auto& s = app.netWorth.series;
			const std::size_t back7 = (s.size() > 7) ? s.size() - 8 : 0;
			nwPrev = s[back7].totalCents;
		}
		std::int64_t mtdExp = 0, mtdInc = 0;
		if (app.controller) {
			for (const auto& e : app.controller->items()) {
				if (!e.date.ok()) continue;
				const auto ymd = std::chrono::year_month_day{ e.date };
				if (ymd.year() != todayYmd.year() || ymd.month() != todayYmd.month()) continue;
				const std::int64_t c = fx_base_cents(app, e);
				if (is_income(e)) mtdInc += c; else if (is_expense(e)) mtdExp += c;
			}
		}
		const double savRate = (mtdInc > 0)
			? (100.0 * static_cast<double>(mtdInc - mtdExp) / static_cast<double>(mtdInc)) : 0.0;

		// Perbandingan apples-to-apples: spend MTD vs spend bulan lalu pada
		// hari yang sama dalam bulan (prev day <= today.day).
		std::int64_t prevMtdExp = 0;
		{
			int py = static_cast<int>(todayYmd.year());
			unsigned pm = static_cast<unsigned>(todayYmd.month());
			if (pm == 1) { pm = 12; --py; } else { --pm; }
			const unsigned tday = static_cast<unsigned>(todayYmd.day());
			if (app.controller) {
				for (const auto& e : app.controller->items()) {
				if (!e.date.ok() || !is_expense(e)) continue;
				const auto ymd = std::chrono::year_month_day{ e.date };
				if (static_cast<int>(ymd.year()) != py || static_cast<unsigned>(ymd.month()) != pm) continue;
					if (static_cast<unsigned>(ymd.day()) > tday) continue;
					prevMtdExp += fx_base_cents(app, e);
				}
			}
		}
		std::wstring vsLastVal = L"-";
		if (prevMtdExp > 0) {
			const double dPct = 100.0 * static_cast<double>(mtdExp - prevMtdExp) / static_cast<double>(prevMtdExp);
			vsLastVal = (dPct > 0 ? L"+" : L"") + format_cents_w(mtdExp - prevMtdExp) + L" (" +
				[&] { wchar_t b[24]{}; swprintf_s(b, L"%+.1f%%", dPct); return std::wstring(b); }() + L")";
		}

		wchar_t savBuf[32]{};
		swprintf_s(savBuf, L"%.1f%%", savRate);
		const std::int64_t nwDeltaC = nwNow - nwPrev;
		std::wstring nwDelta = (nwDeltaC == 0) ? L"-"
			: (nwDeltaC > 0 ? L"+" : L"") + format_cents_w(nwDeltaC) + L" / 7d";

		struct Card { const wchar_t* title; std::wstring value; std::wstring sub; COLORREF col; };
		Card cards[4] = {
			{ L"NET WORTH", format_cents_w(nwNow), nwDelta, RGB(37, 99, 235) },
			{ L"SPEND THIS MONTH", format_cents_w(mtdExp), L"MTD, all accounts", RGB(220, 38, 38) },
			{ L"SAVINGS RATE", savBuf, L"income - expense", RGB(13, 148, 136) },
			{ L"VS LAST MO", vsLastVal, L"spend delta vs prev MTD", RGB(79, 70, 229) },
		};

		// ---- Kartu: layout tetap, teks di-clip ----
		const int cardY = 30;
		const int cardH = std::clamp(h / 4, 64, 92);
		const int cardGap = 10;
		const int cardW = std::max(80, (w - 28 - cardGap * 3) / 4);
		for (int i = 0; i < 4; ++i) {
			const int cx = 14 + i * (cardW + cardGap);
			RECT cardRc{ cx, cardY, cx + cardW, cardY + cardH };
			HBRUSH brCard = CreateSolidBrush(app.ui.theme.bgApp);
			FillRect(mem, &cardRc, brCard);
			DeleteObject(brCard);
			HPEN cp = CreatePen(PS_SOLID, 1, app.ui.theme.border);
			HGDIOBJ op = SelectObject(mem, cp);
			Rectangle(mem, cardRc.left, cardRc.top, cardRc.right, cardRc.bottom);
			SelectObject(mem, op);
			DeleteObject(cp);

			SetTextColor(mem, cards[i].col);
			SelectObject(mem, app.ui.fontBold);
			TextOutW(mem, cx + 10, cardY + 7, cards[i].title, static_cast<int>(wcslen(cards[i].title)));
			SetTextColor(mem, app.ui.theme.textMain);
			SelectObject(mem, app.ui.fontKpi);
			const std::wstring vFit = fit_text_w(mem, app.ui.fontKpi, cards[i].value, cardW - 20);
			TextOutW(mem, cx + 10, cardY + cardH - 42, vFit.c_str(), static_cast<int>(vFit.size()));
			SetTextColor(mem, app.ui.theme.textMuted);
			SelectObject(mem, app.ui.fontBody);
			const std::wstring sFit = fit_text_w(mem, app.ui.fontBody, cards[i].sub, cardW - 20);
			TextOutW(mem, cx + 10, cardY + cardH - 20, sFit.c_str(), static_cast<int>(sFit.size()));
		}

		// ---- Zona bawah: bills (kiri) + budget health (kanan) ----
		const int secY = cardY + cardH + 10;
		const int secH = std::max(0, h - secY - 8);
		if (secH >= 40) {
			const int billW = std::clamp(static_cast<int>(w * 0.42), 180, 460);
			const int budX = 14 + billW + 12;
			const int budW = std::max(140, w - budX - 14);

			// Upcoming bills <= 14 hari — teks di-clip ke lebar kolom
			SelectObject(mem, app.ui.fontBold);
			SetTextColor(mem, app.ui.theme.textMain);
			TextOutW(mem, 14, secY, L"Upcoming bills (14d)", 20);
			struct Bill { std::chrono::sys_days due; std::int64_t cents; std::wstring label; };
			std::vector<Bill> bills;
			const auto horizon = today + std::chrono::days{ 14 };
			for (const auto& r : app.snapshot.recurring) {
				const auto due = rule_next_due(r, today);
				if (due == std::chrono::sys_days{} || due > horizon) continue;
				std::wstring label = r.merchant.empty()
					? std::wstring(category_to_wide(r.ec)) : utf8_to_wide(r.merchant);
				bills.push_back({ due, r.avgAmountCents, std::move(label) });
			}
			std::sort(bills.begin(), bills.end(), [](const Bill& a, const Bill& b) { return a.due < b.due; });
			int by = secY + 20;
			const int billRowH = 20;
			const int billMaxRows = std::max(0, (secY + secH - by) / billRowH);
			if (bills.empty()) {
				SelectObject(mem, app.ui.fontBody);
				SetTextColor(mem, app.ui.theme.textMuted);
				TextOutW(mem, 14, by, L"No upcoming bills detected.", 27);
			}
			else {
				const std::size_t shown = std::min<std::size_t>(bills.size(), static_cast<std::size_t>(billMaxRows));
				for (std::size_t i = 0; i < shown; ++i) {
					const auto& b = bills[i];
					const auto dy = std::chrono::year_month_day{ b.due };
					const long daysLeft = static_cast<long>((b.due - today).count());
					wchar_t when[48]{};
					if (daysLeft < 0) swprintf_s(when, L"overdue %ldd", -daysLeft);
					else if (daysLeft == 0) swprintf_s(when, L"today");
					else swprintf_s(when, L"in %ldd", daysLeft);
					wchar_t line[320]{};
					swprintf_s(line, L"%s  %s  -%s  (%s)", format_date_w(dy).c_str(), b.label.c_str(),
						format_cents_w(b.cents).c_str(), when);
					SelectObject(mem, app.ui.fontBody);
					SetTextColor(mem, daysLeft <= 2 ? RGB(220, 38, 38) : app.ui.theme.textMain);
					const std::wstring fit = fit_text_w(mem, app.ui.fontBody, line, billW - 6);
					TextOutW(mem, 14, by, fit.c_str(), static_cast<int>(fit.size()));
					by += billRowH;
				}
				if (bills.size() > shown) {
					SelectObject(mem, app.ui.fontBody);
					SetTextColor(mem, app.ui.theme.textMuted);
					wchar_t more[48]{};
					swprintf_s(more, L"+%zu more", bills.size() - shown);
					TextOutW(mem, 14, by, more, static_cast<int>(wcslen(more)));
				}
			}

			// Budget health — bar di kanan, label di-clip
			SelectObject(mem, app.ui.fontBold);
			SetTextColor(mem, app.ui.theme.textMain);
			TextOutW(mem, budX, secY, L"Budget health", 13);
			std::int64_t actualByCat[std::size(kCategories)]{};
			const auto scope = active_scope_items(app);
			for (const auto& e : scope) {
				if (!is_expense(e)) continue;
				const auto idx = static_cast<std::size_t>(e.ec);
				if (idx < std::size(kCategories)) actualByCat[idx] += e.amountCents;
			}
			int warnCount = 0, overCount = 0;
			for (std::size_t i = 0; i < std::size(kCategories); ++i) {
				const double r = (app.budgetsCents[i] > 0)
					? static_cast<double>(actualByCat[i]) / static_cast<double>(app.budgetsCents[i]) : 0.0;
				if (r >= 1.0) ++overCount; else if (r >= 0.8) ++warnCount;
			}
			const double dashElapsed = month_elapsed_ratio(
				static_cast<int>(todayYmd.year()), static_cast<unsigned>(todayYmd.month()), today);

			const int budHeaderH = 20;
			const int warnH = (warnCount + overCount > 0) ? 20 : 0;
			const int sparkH = (secH >= 120) ? 58 : 0;
			const int rowsAreaH = secH - budHeaderH - warnH - sparkH - 8;
			const int rowH = std::clamp(rowsAreaH / 7, 16, 26);
			const int barW = std::clamp(budW / 4, 60, 140);
			const int labelMaxW = budW - barW - 14;
			int ry = secY + budHeaderH;
			for (std::size_t i = 0; i < std::size(kCategories); ++i) {
				if (ry + rowH > secY + secH - warnH - sparkH) break;
				const std::int64_t bgt = app.budgetsCents[i];
				const double ratio = (bgt > 0) ? static_cast<double>(actualByCat[i]) / static_cast<double>(bgt) : 0.0;
				const double proj = projected_budget_ratio(ratio, dashElapsed);
				wchar_t pct[24]{};
				swprintf_s(pct, L"%.0f%%>%.0f%%", ratio * 100.0, proj * 100.0);
				wchar_t line[256]{};
				swprintf_s(line, L"%s  %s/%s (%s)", kCategories[i],
					format_cents_w(actualByCat[i]).c_str(), format_cents_w(bgt).c_str(), pct);
				SelectObject(mem, app.ui.fontBody);
				SetTextColor(mem, proj >= 1.0 ? RGB(220, 38, 38) : (ratio >= 0.8 ? RGB(217, 119, 6) : app.ui.theme.textMain));
				const std::wstring fit = fit_text_w(mem, app.ui.fontBody, line, labelMaxW);
				TextOutW(mem, budX, ry + 3, fit.c_str(), static_cast<int>(fit.size()));
				// mini bar di kanan kolom
				const int barX = budX + budW - barW;
				RECT track{ barX, ry + 4, barX + barW, ry + 4 + 10 };
				HBRUSH brT = CreateSolidBrush(app.ui.theme.track);
				FillRect(mem, &track, brT);
				DeleteObject(brT);
				const int fillW = static_cast<int>(std::clamp(ratio, 0.0, 1.0) * barW);
				RECT fill{ track.left, track.top, track.left + fillW, track.bottom };
				fill_rounded_rect(mem, fill.left, fill.top, fill.right, fill.bottom, 5,
					proj >= 1.0 ? RGB(220, 38, 38) : (ratio >= 0.8 ? RGB(217, 119, 6) : RGB(13, 148, 136)));
				ry += rowH;
			}
			if (warnCount + overCount > 0) {
				SelectObject(mem, app.ui.fontBody);
				SetTextColor(mem, RGB(217, 119, 6));
				wchar_t warn[96]{};
				swprintf_s(warn, L"%d near budget, %d over budget", warnCount, overCount);
				TextOutW(mem, budX, ry + 2, warn, static_cast<int>(wcslen(warn)));
			}

			// Sparkline net worth — hanya jika ruang cukup
			if (sparkH > 0 && app.netWorth.series.size() >= 2) {
				const int spX = budX;
				const int spY = secY + secH - sparkH;
				const int spW = budW;
				const int spH = sparkH - 16;
				SelectObject(mem, app.ui.fontBody);
				SetTextColor(mem, app.ui.theme.textMuted);
				TextOutW(mem, spX, spY, L"Net worth trend", 15);
				std::int64_t vMin = app.netWorth.series.front().totalCents;
				std::int64_t vMax = vMin;
				for (const auto& p : app.netWorth.series) {
					vMin = std::min(vMin, p.totalCents);
					vMax = std::max(vMax, p.totalCents);
				}
				const double span = (vMax > vMin) ? static_cast<double>(vMax - vMin) : 1.0;
				HPEN spPen = CreatePen(PS_SOLID, 2, RGB(37, 99, 235));
				HGDIOBJ osp = SelectObject(mem, spPen);
				const std::size_t n = app.netWorth.series.size();
				const std::size_t step = std::max<std::size_t>(1, n / 120);
				bool first = true;
				POINT prev{};
				for (std::size_t i = 0; i < n; i += step) {
					const double t = static_cast<double>(i) / static_cast<double>(n - 1);
					const double v = static_cast<double>(app.netWorth.series[i].totalCents - vMin) / span;
					POINT pt{ spX + static_cast<int>(t * spW), spY + spH + 12 - 4 - static_cast<int>(v * (spH - 8)) };
					if (!first) { MoveToEx(mem, prev.x, prev.y, nullptr); LineTo(mem, pt.x, pt.y); }
					prev = pt; first = false;
				}
				SelectObject(mem, osp);
				DeleteObject(spPen);
			}
		}

		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_heatmap_and_split(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 12, L"Daily Heatmap & Weekday vs Weekend", 34);

		const auto scope = active_scope_items(app);
		const auto days = group_by_day(scope);
		const auto split = compute_weekday_weekend_split(scope);

		std::int64_t maxDay = 1;
		for (const auto& d : days) maxDay = std::max(maxDay, d.totalCents);

		const int cell = 42;
		const int gap = 6;
		const int cols = std::max(1, (w - 28) / (cell + gap));
		for (std::size_t i = 0; i < days.size(); ++i) {
			const int r = static_cast<int>(i) / cols;
			const int c = static_cast<int>(i) % cols;
			const int x = 14 + c * (cell + gap);
			const int y = 44 + r * (cell + gap);
			if (y + cell > h - 96) break;

			const double t = std::clamp(static_cast<double>(days[i].totalCents) / static_cast<double>(maxDay), 0.0, 1.0);
			const BYTE rCol = static_cast<BYTE>(219 - t * 182);
			const BYTE gCol = static_cast<BYTE>(234 - t * 135);
			const BYTE bCol = static_cast<BYTE>(254 - t * 19);

			RECT box{ x, y, x + cell, y + cell };
			fill_rounded_rect(mem, box.left, box.top, box.right, box.bottom, 7, RGB(rCol, gCol, bCol));

			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, (t > 0.55) ? RGB(255, 255, 255) : app.ui.theme.textMain);
			wchar_t dLbl[8]{};
			swprintf_s(dLbl, L"%02u", static_cast<unsigned>(days[i].date.day()));
			DrawTextW(mem, dLbl, -1, &box, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
		}

		wchar_t pVal[16]{};
		swprintf_s(pVal, L"%.3f", app.snapshot.dow.pValue);
		wchar_t splitTxt[300]{};
		swprintf_s(splitTxt,
			L"Weekday: %s (avg %s)   |   Weekend: %s (avg %s)  [effect=%+.2f, p=%s]",
			format_cents_w(split.weekdayCents).c_str(),
			format_cents_w(static_cast<std::int64_t>(std::llround(split.weekdayAvgCents))).c_str(),
			format_cents_w(split.weekendCents).c_str(),
			format_cents_w(static_cast<std::int64_t>(std::llround(split.weekendAvgCents))).c_str(),
			app.snapshot.dow.cohensD,
			pVal);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, h - 68, splitTxt, static_cast<int>(wcslen(splitTxt)));

		if (app.controller) {
			ExpenseCategory targetCat = app.simTargetCat;
			if (app.ui.category) {
				const int sel = static_cast<int>(SendMessageW(app.ui.category, CB_GETCURSEL, 0, 0));
				if (sel >= 0 && sel < static_cast<int>(std::size(kCategories))) {
					targetCat = static_cast<ExpenseCategory>(sel);
				}
			}

			const auto sim = simulate_what_if(app.controller->items(), targetCat, app.simCutPct, app.simRecurringCents);
			const std::int64_t var95Cents = static_cast<std::int64_t>(std::llround(app.snapshot.tailRisk.var95Cents));
			std::wstring topTag = app.snapshot.topTags.empty() ? L"-" : utf8_to_wide(app.snapshot.topTags.front().label);

			wchar_t simTxt[420]{};
			swprintf_s(simTxt,
				L"Scenario [%s] (%s -%.0f%%): %s%s | Risk95/day: %s | Conc: %.0f | Top: %s%s",
				app.simActive ? L"ON" : L"OFF",
				category_to_wide(targetCat).data(),
				app.simCutPct,
				sim.deltaCents >= 0 ? L"+" : L"",
				format_cents_w(sim.deltaCents).c_str(),
				format_cents_w(var95Cents).c_str(),
				app.snapshot.hhi,
				topTag.c_str(),
				app.snapshot.drift.regimeShift ? L" [TREN]" : L"");
			SelectObject(mem, app.ui.fontBody);
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, h - 38, simTxt, static_cast<int>(wcslen(simTxt)));
		}

		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void draw_insights_panel(HWND hPanel, HDC hdc, const AppRuntime& app) {
		RECT rc{};
		GetClientRect(hPanel, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		HDC mem = CreateCompatibleDC(hdc);
		HBITMAP bmp = CreateCompatibleBitmap(hdc, std::max(1, w), std::max(1, h));
		HGDIOBJ oldBmp = SelectObject(mem, bmp);

		HBRUSH brBg = CreateSolidBrush(app.ui.theme.bgCard);
		FillRect(mem, &rc, brBg);
		DeleteObject(brBg);

		HPEN borderPen = CreatePen(PS_SOLID, 1, app.ui.theme.border);
		HGDIOBJ oldPen = SelectObject(mem, borderPen);
		Rectangle(mem, 0, 0, w, h);

		SetBkMode(mem, TRANSPARENT);
		SelectObject(mem, app.ui.fontBold);
		SetTextColor(mem, app.ui.theme.textMain);
		TextOutW(mem, 14, 12, L"Summary - MoM / Runway / Risk", static_cast<int>(wcslen(L"Summary - MoM / Runway / Risk")));

		if (app.controller) {
			const auto all = app.controller->items();

			int yy = 0;
			unsigned mm = 0;
			if (app.monthSel > 0 && app.monthSel <= static_cast<int>(app.monthBuckets.size())) {
				yy = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].year;
				mm = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)].month;
			}
			else {
				for (const auto& e : all) {
					if (e.date.ok() && is_expense(e)) {
						yy = static_cast<int>(e.date.year());
						mm = static_cast<unsigned>(e.date.month());
					}
				}
			}

			int y = 44;
			SelectObject(mem, app.ui.fontBody);
			if (yy > 0) {
				const auto mom = compute_mom_comparison(all, yy, mm);
				wchar_t pctBuf[32]{};
				if (mom.hasPrevious && mom.previousCents != 0) {
					swprintf_s(pctBuf, L"%.1f%%", mom.deltaPct);
				}
				else {
					wcscpy_s(pctBuf, mom.hasCurrent ? L"n/a (no prev)" : L"n/a");
				}
				wchar_t momTxt[256]{};
				swprintf_s(momTxt, L"MoM %04d-%02u: cur %s | prev %s | delta %s%s (%s)",
					yy, mm,
					format_cents_w(mom.currentCents).c_str(),
					format_cents_w(mom.previousCents).c_str(),
					mom.deltaCents >= 0 ? L"+" : L"",
					format_cents_w(mom.deltaCents).c_str(),
					pctBuf);
				TextOutW(mem, 14, y, momTxt, static_cast<int>(wcslen(momTxt)));
				y += 22;
			}

			const auto days = group_by_day(all);
			double dailyBurn = 0.0;
			if (!days.empty()) {
				std::int64_t tot = 0;
				for (const auto& d : days) tot += d.totalCents;
				dailyBurn = static_cast<double>(tot) / static_cast<double>(days.size());
			}
			const auto rw = compute_runway(app.cashBufferCents, app.snapshot.recurring, dailyBurn);
			wchar_t rwTxt[256]{};
			swprintf_s(rwTxt, L"Runway: safe %.0f d | stressed %.0f d | fixed/mo %s | burn/day %s",
				rw.safeDays, rw.stressedDays,
				format_cents_w(rw.monthlyFixedCents).c_str(),
				format_cents_w(static_cast<std::int64_t>(std::llround(rw.dailyBurnCents))).c_str());
			TextOutW(mem, 14, y, rwTxt, static_cast<int>(wcslen(rwTxt)));
			y += 22;

			std::int64_t expC = 0, incC = 0;
			for (const auto& e : all) {
				const std::int64_t bc = fx_base_cents(app, e);
				if (is_income(e)) incC += bc;
				else if (is_expense(e)) expC += bc;
			}
			const double rate = (incC > 0) ? (static_cast<double>(incC - expC) / static_cast<double>(incC) * 100.0) : 0.0;
			wchar_t riskTxt[320]{};
			swprintf_s(riskTxt,
				L"Net %s%s | savings %.1f%% | conc %.0f %s| recurring %zu | outliers split %zu",
				(incC - expC) >= 0 ? L"+" : L"",
				format_cents_w(incC - expC).c_str(), rate,
				app.snapshot.hhi,
				app.snapshot.drift.regimeShift ? L"[TREND] " : L"",
				app.snapshot.recurring.size(),
				app.decompOutliers.size());
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, y, riskTxt, static_cast<int>(wcslen(riskTxt)));
			y += 20;

			const auto& fc = app.snapshot.forecast;
			if (fc.sufficientData) {
				wchar_t fcTxt[320]{};
				swprintf_s(fcTxt, L"30-day forecast: %s [80%%: %s - %s | 95%%: %s - %s] rmse %s",
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.pointCents))).c_str(),
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.lo80Cents))).c_str(),
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.hi80Cents))).c_str(),
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.lo95Cents))).c_str(),
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.hi95Cents))).c_str(),
					format_cents_w(static_cast<std::int64_t>(std::llround(fc.rmseCents))).c_str());
				TextOutW(mem, 14, y, fcTxt, static_cast<int>(wcslen(fcTxt)));
			}
			else {
				TextOutW(mem, 14, y, L"Forecast: insufficient data (<30 days)", 38);
			}
			y += 20;

			const auto& cf = app.snapshot.tailRiskCf;
			wchar_t varTxt[256]{};
			swprintf_s(varTxt, L"Worst day 95%% (hist): %s | adj: %s | 99%% adj: %s",
				format_cents_w(static_cast<std::int64_t>(std::llround(app.snapshot.tailRisk.var95Cents))).c_str(),
				format_cents_w(static_cast<std::int64_t>(std::llround(cf.var95Cf))).c_str(),
				format_cents_w(static_cast<std::int64_t>(std::llround(cf.var99Cf))).c_str());
			TextOutW(mem, 14, y, varTxt, static_cast<int>(wcslen(varTxt)));
			y += 20;

			wchar_t ciTxt[384]{};
			swprintf_s(ciTxt,
				L"Savings rate CI95 [%.1f%% - %.1f%%] (avg %.1f%%) | spend/day CI95 [%s - %s]",
				app.snapshot.savingsRateCi.lo * 100.0, app.snapshot.savingsRateCi.hi * 100.0,
				app.snapshot.savingsRateCi.mean * 100.0,
				format_cents_w(static_cast<std::int64_t>(std::llround(app.snapshot.meanSpendCi.lo))).c_str(),
				format_cents_w(static_cast<std::int64_t>(std::llround(app.snapshot.meanSpendCi.hi))).c_str());
			SetTextColor(mem, app.ui.theme.textMuted);
			TextOutW(mem, 14, y, ciTxt, static_cast<int>(wcslen(ciTxt)));
			y += 20;

			const auto upcoming = upcoming_recurring_30d(app.snapshot.recurring, 30);
			if (upcoming.second > 0) {
				wchar_t upTxt[256]{};
				swprintf_s(upTxt, L"Upcoming bills (30d): %s across %zu rules",
					format_cents_w(upcoming.first).c_str(), upcoming.second);
				SetTextColor(mem, app.ui.theme.textMain);
				TextOutW(mem, 14, y, upTxt, static_cast<int>(wcslen(upTxt)));
			}
		}

		SelectObject(mem, oldPen);
		DeleteObject(borderPen);
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(mem, oldBmp);
		DeleteObject(bmp);
		DeleteDC(mem);
	}

	void layout_controls(HWND hWnd, AppRuntime& app) {
		RECT rc{};
		GetClientRect(hWnd, &rc);
		const int w = static_cast<int>(rc.right - rc.left);
		const int h = static_cast<int>(rc.bottom - rc.top);

		SendMessageW(app.ui.status, WM_SIZE, 0, 0);
		RECT stRc{};
		GetWindowRect(app.ui.status, &stRc);
		const int statusH = static_cast<int>(stRc.bottom - stRc.top);

		const int pad = 12;
		const int kpiH = 66;
		SetWindowPos(app.ui.kpiPanel, nullptr, pad, pad, std::max(120, w - pad * 2), kpiH, SWP_NOZORDER);

		const int lblY = pad + kpiH + 8;
		const int ctlY = lblY + 19;
		const int ctlH = 26;

		int x = pad;
		SetWindowPos(app.ui.lblFilter, nullptr, x, lblY, 60, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.filter, nullptr, x, ctlY, 102, 220, SWP_NOZORDER);

		x += 108;
		SetWindowPos(app.ui.lblMonth, nullptr, x, lblY, 56, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.month, nullptr, x, ctlY, 92, 220, SWP_NOZORDER);

		x += 98;
		SetWindowPos(app.ui.lblPreset, nullptr, x, lblY, 62, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.preset, nullptr, x, ctlY, 106, 220, SWP_NOZORDER);

		x += 112;
		SetWindowPos(app.ui.lblSearch, nullptr, x, lblY, 60, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.search, nullptr, x, ctlY, 84, ctlH, SWP_NOZORDER);

		x += 90;
		SetWindowPos(app.ui.lblDateFrom, nullptr, x, lblY, 34, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.edtFrom, nullptr, x, ctlY, 88, ctlH, SWP_NOZORDER);

		x += 94;
		SetWindowPos(app.ui.lblDateTo, nullptr, x, lblY, 22, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.edtTo, nullptr, x, ctlY, 88, ctlH, SWP_NOZORDER);

		x += 94;
		SetWindowPos(app.ui.chartFiltered, nullptr, x, ctlY + 3, 140, 20, SWP_NOZORDER);

		// Row B1: field utama form entry
		const int rowBLblY = ctlY + ctlH + 8;
		const int rowBCtlY = rowBLblY + 19;
		x = pad;
		SetWindowPos(app.ui.lblKind, nullptr, x, rowBLblY, 44, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.kind, nullptr, x, rowBCtlY, 92, 220, SWP_NOZORDER);

		x += 98;
		SetWindowPos(app.ui.lblCategory, nullptr, x, rowBLblY, 68, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.category, nullptr, x, rowBCtlY, 110, 220, SWP_NOZORDER);
		SetWindowPos(app.ui.lblInCat, nullptr, x, rowBLblY, 68, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.inCat, nullptr, x, rowBCtlY, 110, 220, SWP_NOZORDER);

		x += 116;
		SetWindowPos(app.ui.lblAmount, nullptr, x, rowBLblY, 60, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.amount, nullptr, x, rowBCtlY, 104, ctlH, SWP_NOZORDER);

		x += 110;
		SetWindowPos(app.ui.lblCurrency, nullptr, x, rowBLblY, 56, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.currency, nullptr, x, rowBCtlY, 64, ctlH, SWP_NOZORDER);

		x += 70;
		SetWindowPos(app.ui.lblAccount, nullptr, x, rowBLblY, 56, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.account, nullptr, x, rowBCtlY, 96, ctlH, SWP_NOZORDER);

		x += 102;
		SetWindowPos(app.ui.lblDate, nullptr, x, rowBLblY, 66, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.date, nullptr, x, rowBCtlY, 96, ctlH, SWP_NOZORDER);

		x += 102;
		SetWindowPos(app.ui.lblToAcc, nullptr, x, rowBLblY, 30, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.toAccount, nullptr, x, rowBCtlY, 96, ctlH, SWP_NOZORDER);

		// Row B2: keterangan + tombol primer
		const int rowB2Y = rowBCtlY + ctlH + 8;
		const int pbw = 58;
		const int pgap = 6;
		const int primaryCount = 5;
		const int primaryClusterW = primaryCount * pbw + (primaryCount - 1) * pgap;
		SetWindowPos(app.ui.lblDesc, nullptr, pad, rowB2Y + 5, 74, 16, SWP_NOZORDER);
		const int descW = std::max(120, w - pad - 80 - pad - primaryClusterW - 10);
		SetWindowPos(app.ui.desc, nullptr, pad + 80, rowB2Y, descW, ctlH, SWP_NOZORDER);

		int bx = w - pad - primaryClusterW;
		HWND primaryBtns[primaryCount]{
			app.ui.btnAdd, app.ui.btnUpdate,
			app.ui.btnCancel, app.ui.btnDelete, app.ui.btnSplit
		};
		for (int i = 0; i < primaryCount; ++i) {
			SetWindowPos(primaryBtns[i], nullptr, bx + i * (pbw + pgap), rowB2Y, pbw, ctlH, SWP_NOZORDER);
		}

		// Row B3: toolbar sekunder
		const int rowB3Y = rowB2Y + ctlH + 6;
		const int sbw = 58;
		const int sgap = 6;
		const int secondaryCount = 8;
		HWND secondaryBtns[secondaryCount]{
			app.ui.btnUndo, app.ui.btnRedo,
			app.ui.btnSave, app.ui.btnReload,
			app.ui.btnExport, app.ui.btnImport, app.ui.btnReset, app.ui.btnPdf
		};
		for (int i = 0; i < secondaryCount; ++i) {
			SetWindowPos(secondaryBtns[i], nullptr, pad + i * (sbw + sgap), rowB3Y, sbw, ctlH, SWP_NOZORDER);
		}

		const int tabTop = rowB3Y + ctlH + 8;
		const int tabH = std::max(160, h - tabTop - statusH - pad);
		SetWindowPos(app.ui.tab, nullptr, pad, tabTop, std::max(240, w - pad * 2), tabH, SWP_NOZORDER);

		RECT inner{};
		SetRect(&inner, pad + 10, tabTop + 34, w - pad - 10, tabTop + tabH - 10);
		const int iw = std::max(200, static_cast<int>(inner.right - inner.left));
		const int ih = std::max(120, static_cast<int>(inner.bottom - inner.top));

		// Tab 0: Home — dashboard panel + recent transactions
		const int dashH = std::max(200, static_cast<int>(ih * 0.62));
		SetWindowPos(app.ui.dashboardPanel, nullptr, inner.left, inner.top, iw, dashH, SWP_NOZORDER);
		const int recLblY = inner.top + dashH + 4;
		SetWindowPos(app.ui.lblRecent, nullptr, inner.left, recLblY, 160, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.listRecent, nullptr, inner.left, recLblY + 18, iw,
			std::max(80, static_cast<int>(inner.bottom - recLblY - 18)), SWP_NOZORDER);

		const int chartW = (iw >= 780) ? 360 : 0;
		const int listW = std::max(220, iw - (chartW > 0 ? chartW + 12 : 0));

		SetWindowPos(app.ui.listExpenses, nullptr, inner.left, inner.top, listW, ih, SWP_NOZORDER);
		if (chartW > 0) SetWindowPos(app.ui.chartCategory, nullptr, inner.left + listW + 12, inner.top, chartW, ih, SWP_NOZORDER);

		SetWindowPos(app.ui.lblAnomaly, nullptr, inner.left, inner.top, 60, 22, SWP_NOZORDER);
		SetWindowPos(app.ui.anomalyMode, nullptr, inner.left + 64, inner.top, 190, 200, SWP_NOZORDER);
		const int trendTop = inner.top + 32;
		const int trendH = std::max(150, (ih - 32) / 2 - 6);
		SetWindowPos(app.ui.trendChart, nullptr, inner.left, trendTop, iw, trendH, SWP_NOZORDER);
		SetWindowPos(app.ui.listOutliers, nullptr, inner.left, trendTop + trendH + 10, iw, std::max(100, ih - 32 - trendH - 10), SWP_NOZORDER);

		SetWindowPos(app.ui.listMetrics, nullptr, inner.left, inner.top, listW, ih, SWP_NOZORDER);
		if (chartW > 0) SetWindowPos(app.ui.paretoChart, nullptr, inner.left + listW + 12, inner.top, chartW, ih, SWP_NOZORDER);

		// Tab 4: Insights
		const int insH = std::max(170, ih / 3);
		SetWindowPos(app.ui.insightsPanel, nullptr, inner.left, inner.top, iw, insH, SWP_NOZORDER);
		const int insLblY = inner.top + insH + 2;
		const int insListTop = insLblY + 18;
		const int insListH = std::max(80, static_cast<int>(inner.bottom - insListTop));
		const int colGap = 10;
		const int colW = std::max(150, (iw - colGap * 2) / 3);
		const int colX[3] = { inner.left, inner.left + colW + colGap, inner.left + 2 * (colW + colGap) };
		SetWindowPos(app.ui.lblRecRules, nullptr, colX[0], insLblY, colW, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.listRecurring, nullptr, colX[0], insListTop, colW, insListH, SWP_NOZORDER);
		SetWindowPos(app.ui.lblDecompOut, nullptr, colX[1], insLblY, colW, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.listDecomp, nullptr, colX[1], insListTop, colW, insListH, SWP_NOZORDER);
		SetWindowPos(app.ui.lblTagDrift, nullptr, colX[2], insLblY, colW, 16, SWP_NOZORDER);
		SetWindowPos(app.ui.listTags, nullptr, colX[2], insListTop, colW, insListH, SWP_NOZORDER);

		const int leftColW = std::max(320, iw / 2 - 6);
		const int rightColX = inner.left + leftColW + 12;
		const int rightColW = std::max(240, iw - leftColW - 12);

		SetWindowPos(app.ui.budgetPanel, nullptr, inner.left, inner.top, leftColW, ih - 38, SWP_NOZORDER);
		SetWindowPos(app.ui.lblBudget, nullptr, inner.left, inner.top + ih - 32, 110, 24, SWP_NOZORDER);
		SetWindowPos(app.ui.edtBudget, nullptr, inner.left + 114, inner.top + ih - 32, 130, 24, SWP_NOZORDER);
		SetWindowPos(app.ui.btnSaveBudget, nullptr, inner.left + 250, inner.top + ih - 32, 95, 24, SWP_NOZORDER);

		SetWindowPos(app.ui.heatmapPanel, nullptr, rightColX, inner.top, rightColW, ih - 38, SWP_NOZORDER);
		int sx = rightColX;
		const int sy = inner.top + ih - 32;
		SetWindowPos(app.ui.lblCutPct, nullptr, sx, sy, 52, 24, SWP_NOZORDER);
		SetWindowPos(app.ui.edtCutPct, nullptr, sx + 54, sy, 52, 24, SWP_NOZORDER);
		sx += 114;
		SetWindowPos(app.ui.lblRecurring, nullptr, sx, sy, 62, 24, SWP_NOZORDER);
		SetWindowPos(app.ui.edtRecurring, nullptr, sx + 64, sy, 86, 24, SWP_NOZORDER);
		SetWindowPos(app.ui.btnSimApply, nullptr, sx + 158, sy, 88, 24, SWP_NOZORDER);

		// Tab 5: Net Worth — header panel + chart + accounts list + inline form
		{
			const int hdrH = 42;
			const int chartH5 = std::max(120, static_cast<int>(ih * 0.42));
			const int formH5 = 34;
			SetWindowPos(app.ui.netWorthPanel, nullptr, inner.left, inner.top, iw, hdrH, SWP_NOZORDER);
			SetWindowPos(app.ui.chartNetWorth, nullptr, inner.left, inner.top + hdrH + 4, iw, chartH5, SWP_NOZORDER);
			const int listTop5 = inner.top + hdrH + 4 + chartH5 + 8;
			const int listH5 = std::max(80, static_cast<int>(inner.bottom) - listTop5 - formH5 - 8);
			SetWindowPos(app.ui.listAccounts, nullptr, inner.left, listTop5, iw, listH5, SWP_NOZORDER);
			const int fy = inner.bottom - formH5 - 2;
			int ax = inner.left;
			SetWindowPos(app.ui.lblAccName, nullptr, ax, fy, 38, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtAccName, nullptr, ax + 40, fy, 124, ctlH, SWP_NOZORDER);
			ax += 172;
			SetWindowPos(app.ui.lblAccOpen, nullptr, ax, fy, 46, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtAccOpen, nullptr, ax + 48, fy, 96, ctlH, SWP_NOZORDER);
			ax += 152;
			SetWindowPos(app.ui.lblAccCur, nullptr, ax, fy, 52, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtAccCur, nullptr, ax + 54, fy, 96, ctlH, SWP_NOZORDER);
			ax += 158;
			SetWindowPos(app.ui.lblAccCcy, nullptr, ax, fy, 26, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtAccCcy, nullptr, ax + 28, fy, 48, ctlH, SWP_NOZORDER);
			ax += 82;
			SetWindowPos(app.ui.btnAccAdd, nullptr, ax, fy, 84, ctlH, SWP_NOZORDER);
			ax += 90;
			SetWindowPos(app.ui.btnAccEdit, nullptr, ax, fy, 50, ctlH, SWP_NOZORDER);
			ax += 56;
			SetWindowPos(app.ui.btnAccDel, nullptr, ax, fy, 64, ctlH, SWP_NOZORDER);
		}

		// Tab 6: Planning — goals list + inline form + cash-flow list
		{
			const int formH6 = 62;
			const int hdr6 = 20;
			const int goalsH = std::max(110, static_cast<int>(ih * 0.40));
			SetWindowPos(app.ui.lblGoalHdr, nullptr, inner.left, inner.top, iw, hdr6, SWP_NOZORDER);
			SetWindowPos(app.ui.listGoals, nullptr, inner.left, inner.top + hdr6, iw, goalsH, SWP_NOZORDER);
			const int fy = inner.top + hdr6 + goalsH + 6;
			int gx = inner.left;
			SetWindowPos(app.ui.lblGoalName, nullptr, gx, fy, 42, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtGoalName, nullptr, gx + 44, fy, 140, ctlH, SWP_NOZORDER);
			gx += 190;
			SetWindowPos(app.ui.lblGoalTarget, nullptr, gx, fy, 52, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtGoalTarget, nullptr, gx + 54, fy, 110, ctlH, SWP_NOZORDER);
			gx += 170;
			SetWindowPos(app.ui.lblGoalSaved, nullptr, gx, fy, 48, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtGoalSaved, nullptr, gx + 50, fy, 110, ctlH, SWP_NOZORDER);
			gx += 166;
			SetWindowPos(app.ui.lblGoalDeadline, nullptr, gx, fy, 58, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtGoalDeadline, nullptr, gx + 60, fy, 100, ctlH, SWP_NOZORDER);
			gx += 166;
			SetWindowPos(app.ui.btnGoalAdd, nullptr, gx, fy, 90, ctlH, SWP_NOZORDER);
			gx += 96;
			SetWindowPos(app.ui.btnGoalEdit, nullptr, gx, fy, 56, ctlH, SWP_NOZORDER);
			gx += 62;
			SetWindowPos(app.ui.btnGoalDel, nullptr, gx, fy, 70, ctlH, SWP_NOZORDER);
			// Baris 2: override laju tabung/bulan untuk proyeksi (opsional).
			const int fy2 = fy + ctlH + 6;
			SetWindowPos(app.ui.lblGoalSaveMo, nullptr, inner.left, fy2, 58, 24, SWP_NOZORDER);
			SetWindowPos(app.ui.edtGoalSaveMo, nullptr, inner.left + 60, fy2, 140, ctlH, SWP_NOZORDER);
			const int cfHdrY = fy + formH6 + 2;
			SetWindowPos(app.ui.lblCfHdr, nullptr, inner.left, cfHdrY, iw, 18, SWP_NOZORDER);
			const int cfTop = cfHdrY + 20;
			SetWindowPos(app.ui.listCashflow, nullptr, inner.left, cfTop, iw, std::max(80, static_cast<int>(inner.bottom) - cfTop), SWP_NOZORDER);
		}

		apply_tab_visibility(app);
	}

	bool save_with_backup(AppRuntime& app) {
		if (!app.controller) return false;
		const auto& csvPath = app.controller->csvPath();
		std::error_code ec;
		if (std::filesystem::exists(csvPath, ec)) {
			auto bak = csvPath;
			bak += L".bak";
			std::filesystem::copy_file(csvPath, bak, std::filesystem::copy_options::overwrite_existing, ec);
		}
		const bool ok = app.controller->saveExpenses();
		if (ok) {
			app.lastCsvMtime = read_mtime(csvPath);
			app.lastSavedSnapshot = take_snapshot(*app.controller);
			append_audit_log(csvPath, "SAVE", "rows=" + std::to_string(app.lastSavedSnapshot.size()));
		}
		return ok;
	}

	std::string json_escape(std::string_view s) {
		std::string out;
		out.reserve(s.size() + 8);
		for (char c : s) {
			switch (c) {
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\t': out += "\\t"; break;
			default: out.push_back(c);
			}
		}
		return out;
	}

	std::string category_name_utf8(const Expense& e) {
		if (e.kind == EntryKind::Transfer) return "Transfer";
		if (is_income(e)) {
			const auto ii = static_cast<std::size_t>(e.ic);
			return wide_to_utf8((ii < std::size(kIncomeCategories)) ? kIncomeCategories[ii] : L"Other");
		}
		const auto idx = static_cast<std::size_t>(e.ec);
		return wide_to_utf8((idx < std::size(kCategories)) ? kCategories[idx] : L"Miscellaneous");
	}

	std::string format_date_iso_w(std::chrono::year_month_day ymd) {
		char buf[16]{};
		std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u",
			static_cast<int>(ymd.year()),
			static_cast<unsigned>(ymd.month()),
			static_cast<unsigned>(ymd.day()));
		return buf;
	}

	bool export_transactions_file(HWND hWnd, const AppController& ctrl) {
		wchar_t fileBuf[MAX_PATH]{ L"sen-money-export.csv" };
		OPENFILENAMEW ofn{};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = hWnd;
		ofn.lpstrFilter = L"CSV Transactions (*.csv)\0*.csv\0JSON (*.json)\0*.json\0";
		ofn.lpstrFile = fileBuf;
		ofn.nMaxFile = MAX_PATH;
		ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
		ofn.lpstrDefExt = L"csv";
		if (!GetSaveFileNameW(&ofn)) return false;

		const std::wstring pathW(fileBuf);
		const bool asJson = pathW.size() >= 5 &&
			(_wcsicmp(pathW.c_str() + pathW.size() - 5, L".json") == 0);

		std::ofstream out(fileBuf, std::ios::trunc);
		if (!out.is_open()) return false;

		const auto items = ctrl.items();
		if (asJson) {
			out << "[\n";
			for (std::size_t i = 0; i < items.size(); ++i) {
				const auto& e = items[i];
				out << "  {\"date\":\"" << format_date_iso_w(e.date) << "\","
					<< "\"kind\":\"" << (e.kind == EntryKind::Transfer ? "transfer" : (is_income(e) ? "income" : "expense")) << "\","
					<< "\"category\":\"" << category_name_utf8(e) << "\","
					<< "\"amount\":" << cents_to_double(e.amountCents) << ","
					<< "\"currency\":\"" << json_escape(e.currency) << "\","
					<< "\"account\":\"" << json_escape(e.account) << "\","
					<< "\"to_account\":\"" << json_escape(e.accountTo) << "\","
					<< "\"description\":\"" << json_escape(e.description) << "\"}"
					<< (i + 1 < items.size() ? "," : "") << "\n";
			}
			out << "]\n";
		}
		else {
			out << "date,kind,category,amount,currency,account,to_account,description\n";
			for (const auto& e : items) {
				out << format_date_iso_w(e.date) << ','
					<< (e.kind == EntryKind::Transfer ? "transfer" : (is_income(e) ? "income" : "expense")) << ','
					<< category_name_utf8(e) << ','
					<< cents_to_double(e.amountCents) << ','
					<< json_escape(e.currency) << ','
					<< json_escape(e.account) << ','
					<< json_escape(e.accountTo) << ',';
				// CSV-escape description
				const std::string d = e.description;
				const bool needQ = d.find_first_of(",\"\r\n") != std::string::npos;
				if (needQ) {
					out << '"';
					for (char c : d) { if (c == '"') out << '"'; out << c; }
					out << '"';
				}
				else out << d;
				out << '\n';
			}
		}
		return static_cast<bool>(out);
	}

	// ---------- Minimal PDF report writer (no external deps) ----------

	struct PdfLine {
		std::string text;
		int font{};   // 1 = Helvetica, 2 = Helvetica-Bold
		float size{ 10.f };
	};

	std::string pdf_escape(const std::string& s) {
		std::string out;
		out.reserve(s.size() + 8);
		for (char c : s) {
			if (c == '(' || c == ')' || c == '\\') out.push_back('\\');
			out.push_back((c >= 32 && c < 127) ? c : '?');
		}
		return out;
	}

	std::string pdf_wide_to_ascii(const std::wstring& ws) {
		std::string out;
		out.reserve(ws.size());
		for (wchar_t ch : ws) {
			switch (ch) {
			case 0x2013: case 0x2014: out.push_back('-'); break;   // en/em dash
			case 0x2018: case 0x2019: out.push_back('\''); break;  // curly quotes
			case 0x201C: case 0x201D: out.push_back('"'); break;
			case 0x2026: out += "..."; break;
			default: out.push_back((ch >= 32 && ch < 127) ? static_cast<char>(ch) : '?');
			}
		}
		return out;
	}

	void pdf_add_line(std::vector<PdfLine>& lines, const std::wstring& text, int font = 1, float size = 10.f) {
		lines.push_back({ pdf_wide_to_ascii(text), font, size });
	}

	void pdf_addf(std::vector<PdfLine>& lines, const wchar_t* fmt, ...) {
		wchar_t buf[512]{};
		va_list ap;
		va_start(ap, fmt);
		_vsnwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, ap);
		va_end(ap);
		pdf_add_line(lines, buf);
	}

	std::string pdf_content_stream(const std::vector<PdfLine>& page, float& y) {
		std::string s;
		s.reserve(page.size() * 80);
		y = 760.f;
		for (const auto& ln : page) {
			char head[64]{};
			std::snprintf(head, sizeof(head), "BT /F%d %.1f Tf 50 %.1f Td (%s) Tj ET\n",
				ln.font, static_cast<double>(ln.size), static_cast<double>(y), pdf_escape(ln.text).c_str());
			s += head;
			y -= (ln.size > 12.f ? 22.f : 14.f);
		}
		return s;
	}

	bool export_report_pdf(HWND hWnd, AppRuntime& app) {
		if (!app.controller) return false;
		wchar_t fileBuf[MAX_PATH]{ L"sen-money-report.pdf" };
		OPENFILENAMEW ofn{};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = hWnd;
		ofn.lpstrFilter = L"PDF Report (*.pdf)\0*.pdf\0";
		ofn.lpstrFile = fileBuf;
		ofn.nMaxFile = MAX_PATH;
		ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
		ofn.lpstrDefExt = L"pdf";
		if (!GetSaveFileNameW(&ofn)) return false;

		const auto items = app.controller->items();
		const auto idr = idr_items(app);

		std::vector<PdfLine> lines;
		pdf_add_line(lines, L"Sen-Money Report", 2, 18.f);
		{
			const auto now = std::chrono::system_clock::now();
			const auto t = std::chrono::system_clock::to_time_t(now);
			std::tm tmv{};
			localtime_s(&tmv, &t);
			wchar_t dbuf[32]{};
			swprintf_s(dbuf, L"Generated: %04d-%02d-%02d %02d:%02d",
				tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
			pdf_add_line(lines, dbuf);
		}
		pdf_add_line(lines, L"");

		// Scope
		pdf_add_line(lines, L"Scope", 2, 12.f);
		{
			std::wstring sc = L"Transactions: " + std::to_wstring(items.size());
			if (app.filterSel > 0 && app.filterSel <= static_cast<int>(std::size(kCategories))) {
				sc += L" | Category: " + std::wstring(kCategories[app.filterSel - 1]);
			}
			if (app.monthSel > 0 && app.monthSel <= static_cast<int>(app.monthBuckets.size())) {
				const auto& mb = app.monthBuckets[static_cast<std::size_t>(app.monthSel - 1)];
				wchar_t mbuf[24]{};
				swprintf_s(mbuf, L"%04d-%02u", mb.year, mb.month);
				sc += L" | Month: " + std::wstring(mbuf);
			}
			if (app.dateFrom) sc += L" | From: " + format_date_w(*app.dateFrom);
			if (app.dateTo) sc += L" | To: " + format_date_w(*app.dateTo);
			if (!app.searchQuery.empty()) sc += L" | Search: " + app.searchQuery;
			pdf_add_line(lines, sc);
		}
		pdf_add_line(lines, L"");

		// KPI summary (IDR)
		std::int64_t expC = 0, incC = 0;
		std::int64_t catCents[7]{};
		std::map<std::pair<int, unsigned>, std::pair<std::int64_t, std::int64_t>> monthly; // (y,m) -> (inc,exp)
		for (const auto& e : idr) {
			const std::int64_t bc = e.amountCents;
			if (is_income(e)) {
				incC += bc;
				if (e.date.ok()) monthly[{ static_cast<int>(e.date.year()), static_cast<unsigned>(e.date.month()) }].first += bc;
			}
			else if (is_expense(e)) {
				expC += bc;
				catCents[static_cast<std::size_t>(e.ec)] += bc;
				if (e.date.ok()) monthly[{ static_cast<int>(e.date.year()), static_cast<unsigned>(e.date.month()) }].second += bc;
			}
		}
		const std::int64_t netC = incC - expC;
		const double savRate = (incC > 0) ? (static_cast<double>(netC) / static_cast<double>(incC) * 100.0) : 0.0;

		pdf_add_line(lines, L"Summary (IDR)", 2, 12.f);
		pdf_addf(lines, L"Expenses: %s", format_cents_w(expC).c_str());
		pdf_addf(lines, L"Income: %s", format_cents_w(incC).c_str());
		pdf_addf(lines, L"Net Savings: %s", format_cents_w(netC).c_str());
		pdf_addf(lines, L"Savings Rate: %.1f%%", savRate);
		pdf_addf(lines, L"Filtered Net: %s", format_cents_w(app.filteredIncomeCents - app.filteredTotalCents).c_str());
		pdf_add_line(lines, L"");

		pdf_add_line(lines, L"Expense by Category", 2, 12.f);
		for (std::size_t i = 0; i < std::size(kCategories); ++i) {
			if (catCents[i] == 0) continue;
			const double pct = (expC > 0) ? (static_cast<double>(catCents[i]) / static_cast<double>(expC) * 100.0) : 0.0;
			pdf_addf(lines, L"%s: %s (%.1f%%)", kCategories[i], format_cents_w(catCents[i]).c_str(), pct);
		}
		pdf_add_line(lines, L"");

		if (!monthly.empty()) {
			pdf_add_line(lines, L"Monthly Totals (IDR)", 2, 12.f);
			for (const auto& [ym, ie] : monthly) {
				wchar_t mbuf[24]{};
				swprintf_s(mbuf, L"%04d-%02u", ym.first, ym.second);
				pdf_addf(lines, L"%s: in %s / out %s / net %s", mbuf,
					format_cents_w(ie.first).c_str(), format_cents_w(ie.second).c_str(),
					format_cents_w(ie.first - ie.second).c_str());
			}
			pdf_add_line(lines, L"");
		}

		pdf_add_line(lines, L"Net Worth & Goals", 2, 12.f);
		if (!app.netWorth.series.empty()) {
			pdf_addf(lines, L"Net Worth (IDR): %s | Accounts: %zu | Unassigned: %s",
				format_cents_w(app.netWorth.series.back().totalCents).c_str(),
				app.netWorth.accounts.size(),
				format_cents_w(app.netWorth.unassignedCents).c_str());
		}
		else {
			pdf_add_line(lines, L"Net Worth: no account data");
		}
		const auto todaySd = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
		for (const auto& g : app.goals) {
			const auto ev = evaluate_goal(g, idr, todaySd);
			std::wstring status = !ev.valid ? L"N/A"
				: (ev.monthsNeeded < 0 ? L"No savings" : (ev.onTrack ? L"On track" : L"Behind"));
			std::wstring line = utf8_to_wide(g.name) + L": " + format_cents_w(g.savedCents)
				+ L" / " + format_cents_w(g.targetCents)
				+ L" (" + std::to_wstring(static_cast<int>(ev.progressPct)) + L"%) - " + status;
			if (ev.projectedDate && ev.projectedDate->ok()) {
				line += L", projected " + format_date_w(*ev.projectedDate);
			}
			pdf_add_line(lines, line);
		}

		// ---- Susun PDF ----
		constexpr int kLinesPerPage = 48;
		std::vector<std::vector<PdfLine>> pages;
		for (std::size_t i = 0; i < lines.size(); i += kLinesPerPage) {
			const std::size_t n = std::min<std::size_t>(kLinesPerPage, lines.size() - i);
			pages.emplace_back(lines.begin() + static_cast<std::ptrdiff_t>(i),
				lines.begin() + static_cast<std::ptrdiff_t>(i + n));
		}
		if (pages.empty()) pages.push_back({});

		// obj numbering: 1 catalog, 2 pages, 3 F1, 4 F2, then per page: pageObj, contentObj
		const int pageCount = static_cast<int>(pages.size());
		const int firstPageObj = 5;
		const int totalObjs = 4 + pageCount * 2;

		std::string pdf;
		pdf.reserve(64 * 1024);
		std::vector<std::size_t> offsets(static_cast<std::size_t>(totalObjs) + 1, 0);
		auto emit_obj = [&](int num, const std::string& body) {
			offsets[static_cast<std::size_t>(num)] = pdf.size();
			pdf += std::to_string(num) + " 0 obj\n" + body + "\nendobj\n";
		};

		pdf = "%PDF-1.4\n";
		emit_obj(1, "<< /Type /Catalog /Pages 2 0 R >>");
		{
			std::string kids;
			for (int i = 0; i < pageCount; ++i) {
				if (i) kids += ' ';
				kids += std::to_string(firstPageObj + i * 2) + " 0 R";
			}
			emit_obj(2, "<< /Type /Pages /Kids [" + kids + "] /Count " + std::to_string(pageCount) + " >>");
		}
		emit_obj(3, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>");
		emit_obj(4, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold >>");

		for (int i = 0; i < pageCount; ++i) {
			float y = 0.f;
			const std::string content = pdf_content_stream(pages[static_cast<std::size_t>(i)], y);
			const int pageObj = firstPageObj + i * 2;
			const int contObj = pageObj + 1;
			emit_obj(pageObj,
				"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] "
				"/Resources << /Font << /F1 3 0 R /F2 4 0 R >> >> "
				"/Contents " + std::to_string(contObj) + " 0 R >>");
			emit_obj(contObj,
				"<< /Length " + std::to_string(content.size()) + " >>\nstream\n" + content + "endstream");
		}

		const std::size_t xrefPos = pdf.size();
		pdf += "xref\n0 " + std::to_string(totalObjs + 1) + "\n";
		pdf += "0000000000 65535 f \n";
		for (int i = 1; i <= totalObjs; ++i) {
			char xbuf[32]{};
			std::snprintf(xbuf, sizeof(xbuf), "%010zu 00000 n \n", offsets[static_cast<std::size_t>(i)]);
			pdf += xbuf;
		}
		pdf += "trailer\n<< /Size " + std::to_string(totalObjs + 1) + " /Root 1 0 R >>\n";
		pdf += "startxref\n" + std::to_string(xrefPos) + "\n%%EOF\n";

		std::ofstream out(fileBuf, std::ios::binary | std::ios::trunc);
		if (!out.is_open()) return false;
		out.write(pdf.data(), static_cast<std::streamsize>(pdf.size()));
		return static_cast<bool>(out);
	}

	struct FormInput {
		EntryKind kind{ EntryKind::Expense };
		int catIndex{};
		std::int64_t cents{};
		std::chrono::year_month_day date{};
		std::string desc{};
		std::string currency{ "IDR" };
		std::string account{};
		std::string accountTo{};
	};

	struct FormResult {
		std::optional<FormInput> fi{};
		std::wstring error{};
		HWND focusCtl{};
	};

	FormResult read_form_input(AppRuntime& app) {
		FormResult r;
		const int kindSel = static_cast<int>(SendMessageW(app.ui.kind, CB_GETCURSEL, 0, 0));
		const bool isInc = (kindSel == 1);
		const bool isXfer = (kindSel == 2);

		int sel = 0;
		if (!isXfer) {
		HWND catCtl = isInc ? app.ui.inCat : app.ui.category;
		sel = static_cast<int>(SendMessageW(catCtl, CB_GETCURSEL, 0, 0));
		const int catCount = isInc ? static_cast<int>(std::size(kIncomeCategories))
			: static_cast<int>(std::size(kCategories));
		if (sel < 0 || sel >= catCount) {
			r.error = isInc ? L"Pick an income category first." : L"Pick a category first.";
			r.focusCtl = catCtl;
			return r;
		}
		}
		if (isXfer && normalized_key(wide_to_utf8(get_window_text_w(app.ui.toAccount))).empty()) {
			r.error = L"Pick or type a destination account for the transfer.";
			r.focusCtl = app.ui.toAccount;
			return r;
		}
		const std::wstring amtW = get_window_text_w(app.ui.amount);
		const auto amount = parse_amount_user(amtW);
		if (!amount || *amount <= 0.0) {
			r.error = L"Invalid amount (must be > 0).";
			r.focusCtl = app.ui.amount;
			return r;
		}
		const auto dt = parse_date_w(get_window_text_w(app.ui.date));
		if (!dt) {
			r.error = L"Date must be in YYYY-MM-DD format.";
			r.focusCtl = app.ui.date;
			return r;
		}
		FormInput fi{};
		fi.kind = isXfer ? EntryKind::Transfer : (isInc ? EntryKind::Income : EntryKind::Expense);
		fi.catIndex = sel;
		fi.cents = double_to_cents(*amount);
		fi.date = *dt;
		fi.desc = wide_to_utf8(get_window_text_w(app.ui.desc));
		if (fi.desc.empty()) fi.desc = "-";
		fi.currency = wide_to_utf8(get_window_text_w(app.ui.currency));
		if (fi.currency.empty()) fi.currency = "IDR";
		for (char& c : fi.currency) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		fi.account = wide_to_utf8(get_window_text_w(app.ui.account));
		fi.accountTo = isXfer ? wide_to_utf8(get_window_text_w(app.ui.toAccount)) : std::string{};
		r.fi = fi;
		return r;
	}

	Expense form_to_expense(const FormInput& fi) {
		Expense e{};
		e.kind = fi.kind;
		e.amountCents = fi.cents;
		e.date = fi.date;
		e.description = fi.desc;
		e.currency = fi.currency;
		e.account = fi.account;
		e.accountTo = fi.accountTo;
		if (fi.kind == EntryKind::Income) {
			e.ic = static_cast<IncomeCategory>(std::clamp(fi.catIndex, 0, static_cast<int>(std::size(kIncomeCategories)) - 1));
			e.ec = ExpenseCategory::Miscellaneous;
		}
		else if (fi.kind == EntryKind::Transfer) {
			e.ec = ExpenseCategory::Miscellaneous;
		}
		else {
			e.ec = static_cast<ExpenseCategory>(std::clamp(fi.catIndex, 0, static_cast<int>(std::size(kCategories)) - 1));
		}
		return e;
	}

	void set_form_kind_visibility(AppRuntime& app, int kindSel) {
		const bool inc = (kindSel == 1);
		const bool xfer = (kindSel == 2);
		ShowWindow(app.ui.category, (inc || xfer) ? SW_HIDE : SW_SHOW);
		ShowWindow(app.ui.lblCategory, (inc || xfer) ? SW_HIDE : SW_SHOW);
		ShowWindow(app.ui.inCat, inc ? SW_SHOW : SW_HIDE);
		ShowWindow(app.ui.lblInCat, inc ? SW_SHOW : SW_HIDE);
		ShowWindow(app.ui.toAccount, xfer ? SW_SHOW : SW_HIDE);
		ShowWindow(app.ui.lblToAcc, xfer ? SW_SHOW : SW_HIDE);
	}

	void begin_edit_row(AppRuntime& app, std::size_t realIdx) {
		if (!app.controller || realIdx >= app.controller->items().size()) return;
		const auto& e = app.controller->items()[realIdx];
		app.editingIndex = realIdx;
		const int kindSel = e.kind == EntryKind::Transfer ? 2 : (is_income(e) ? 1 : 0);
		SendMessageW(app.ui.kind, CB_SETCURSEL, static_cast<WPARAM>(kindSel), 0);
		set_form_kind_visibility(app, kindSel);
		if (e.kind == EntryKind::Income) {
			const auto ii = static_cast<int>(e.ic);
			SendMessageW(app.ui.inCat, CB_SETCURSEL,
				static_cast<WPARAM>(std::clamp(ii, 0, static_cast<int>(std::size(kIncomeCategories)) - 1)), 0);
		}
		else if (e.kind != EntryKind::Transfer) {
			SendMessageW(app.ui.category, CB_SETCURSEL, static_cast<WPARAM>(e.ec), 0);
		}
		SetWindowTextW(app.ui.amount, format_cents_w(e.amountCents).c_str());
		SetWindowTextW(app.ui.date, format_date_w(e.date).c_str());
		SetWindowTextW(app.ui.desc, utf8_to_wide(e.description).c_str());
		SetWindowTextW(app.ui.currency, utf8_to_wide(e.currency).c_str());
		SetWindowTextW(app.ui.account, utf8_to_wide(e.account).c_str());
		SetWindowTextW(app.ui.toAccount, utf8_to_wide(e.accountTo).c_str());
	}

	// Index real (controller) dari semua baris listview yang terseleksi, urut ascending.
	std::vector<std::size_t> selected_real_indices(const AppRuntime& app) {
		std::vector<std::size_t> out;
		if (!app.ui.listExpenses) return out;
		int row = ListView_GetNextItem(app.ui.listExpenses, -1, LVNI_SELECTED);
		while (row >= 0) {
			if (static_cast<std::size_t>(row) < app.visibleIndices.size()) {
				out.push_back(app.visibleIndices[static_cast<std::size_t>(row)]);
			}
			row = ListView_GetNextItem(app.ui.listExpenses, row, LVNI_SELECTED);
		}
		return out;
	}

	bool delete_selected_expenses(AppRuntime& app) {
		if (!app.controller) return false;
		auto idxs = selected_real_indices(app);
		if (idxs.empty()) {
			set_status(app, L"Select a table row first.");
			return false;
		}
		if (idxs.size() > 1) {
			wchar_t msg[160]{};
			swprintf_s(msg, L"Delete %zu selected transactions?", idxs.size());
			if (MessageBoxW(app.mainHwnd, msg, L"Sen-Money", MB_YESNO | MB_ICONWARNING) != IDYES) {
				return false;
			}
		}
		push_undo_snapshot(app);
		std::sort(idxs.begin(), idxs.end(), std::greater<std::size_t>{});
		std::string firstDesc = app.controller->items()[idxs.back()].description;
		for (const auto idx : idxs) app.controller->removeAt(idx);
		app.dirty = true; app.editingIndex.reset();
		append_audit_log(app.controller->csvPath(), "DELETE", firstDesc + (idxs.size() > 1 ? " x" + std::to_string(idxs.size()) : ""));
		sync_month_combo(app); rebuild_workbench(app);
		wchar_t tmsg[96]{};
		swprintf_s(tmsg, idxs.size() > 1 ? L"Deleted %zu transactions." : L"Transaction deleted.", idxs.size());
		notify_toast(app, tmsg);
		return true;
	}

	// ---------- Auxiliary modal dialogs (Split / Set Category) ----------

	enum class AuxDlgMode { Split, SetCategory, SetAccount };

	struct AuxDlgState {
		AuxDlgMode mode{};
		Expense orig{};
		bool isIncome{};
		std::vector<Expense> splitResult{};
		std::size_t selCount{};
		int catResult{ -1 };
		std::wstring strResult{};
		std::vector<std::wstring> acctNames{};
		HWND combos[4]{};
		HWND edits[4]{};
		HWND statusLbl{};
		HWND sumLbl{};
		const wchar_t* const* catNames{};
		int catCount{};
		HFONT font{};
		HFONT fontBold{};
		HINSTANCE hInst{};
	};

	constexpr int AUX_ID_OK = 1;
	constexpr int AUX_ID_CANCEL = 2;
	constexpr int AUX_ID_FILL = 3;
	constexpr int AUX_ID_COMBO_BASE = 100;
	constexpr int AUX_ID_EDIT_BASE = 200;

	void aux_dlg_set_status(AuxDlgState& st, const wchar_t* msg) {
		if (st.statusLbl) SetWindowTextW(st.statusLbl, msg);
	}

	// Footer split: total teralokasi vs sisa yang harus pas dengan nominal asli.
	void aux_dlg_update_sum(AuxDlgState& st) {
		if (!st.sumLbl) return;
		if (st.mode == AuxDlgMode::SetAccount) {
			std::wstring t = L"New account: " + get_window_text_w(st.combos[0]);
			const auto b = t.find_first_not_of(L" \t");
			if (b != std::wstring::npos) t.erase(0, b);
			SetWindowTextW(st.sumLbl, t.c_str());
			return;
		}
		if (st.mode == AuxDlgMode::SetCategory) {
			const int sel = static_cast<int>(SendMessageW(st.combos[0], CB_GETCURSEL, 0, 0));
			std::wstring t = L"New category: ";
			t += (sel >= 0 && st.catNames && sel < st.catCount)
				? std::wstring(st.catNames[sel]) : L"-";
			SetWindowTextW(st.sumLbl, t.c_str());
			return;
		}
		std::int64_t sum = 0;
		for (int i = 0; i < 4; ++i) {
			const std::wstring amtW = get_window_text_w(st.edits[i]);
			if (amtW.empty()) continue;
			const auto v = parse_amount_user(amtW);
			if (v && *v > 0.0) sum += double_to_cents(*v);
		}
		const std::int64_t remain = st.orig.amountCents - sum;
		wchar_t buf[256]{};
		swprintf_s(buf, L"Allocated: %s    Remaining: %s%s",
			format_cents_w(sum).c_str(), format_cents_w(remain).c_str(),
			(remain == 0 && sum > 0) ? L"  (balanced)" : L"");
		SetWindowTextW(st.sumLbl, buf);
	}

	// Isi sisa nominal ke baris pertama yang masih kosong/tidak valid.
	void aux_dlg_fill_rest(AuxDlgState& st) {
		if (st.mode != AuxDlgMode::Split) return;
		std::int64_t sum = 0;
		int firstEmpty = -1;
		for (int i = 0; i < 4; ++i) {
			const std::wstring amtW = get_window_text_w(st.edits[i]);
			const auto b = amtW.find_first_not_of(L" \t");
			const bool empty = (b == std::wstring::npos);
			const auto v = empty ? std::nullopt : parse_amount_user(amtW);
			if (!empty && v && *v > 0.0) {
				sum += double_to_cents(*v);
			}
			else if (firstEmpty < 0) {
				firstEmpty = i; // kosong atau teks tidak valid -> bisa diisi
			}
		}
		const std::int64_t remain = st.orig.amountCents - sum;
		if (remain <= 0) {
			aux_dlg_set_status(st, L"Nothing left to allocate.");
			return;
		}
		if (firstEmpty < 0) {
			aux_dlg_set_status(st, L"All 4 rows filled - lower an amount first.");
			return;
		}
		SetWindowTextW(st.edits[firstEmpty], format_cents_w(remain).c_str());
		SetFocus(st.edits[firstEmpty]);
		aux_dlg_update_sum(st);
	}

	void aux_dlg_ok(AuxDlgState& st, HWND dlg) {
		if (st.mode == AuxDlgMode::SetCategory) {
			const int sel = static_cast<int>(SendMessageW(st.combos[0], CB_GETCURSEL, 0, 0));
			if (sel < 0) { aux_dlg_set_status(st, L"Pick a category."); return; }
			st.catResult = sel;
			DestroyWindow(dlg);
			return;
		}
		if (st.mode == AuxDlgMode::SetAccount) {
			std::wstring t = get_window_text_w(st.combos[0]);
			const auto b = t.find_first_not_of(L" \t");
			if (b == std::wstring::npos) { aux_dlg_set_status(st, L"Enter an account name."); return; }
			t = t.substr(b, t.find_last_not_of(L" \t") - b + 1);
			st.strResult = t;
			DestroyWindow(dlg);
			return;
		}

		// Split: kumpulkan baris terisi
		struct Part { int cat{}; std::int64_t cents{}; };
		std::vector<Part> parts;
		std::int64_t sum = 0;
		for (int i = 0; i < 4; ++i) {
			const std::wstring amtW = get_window_text_w(st.edits[i]);
			if (amtW.empty()) continue;
			const auto v = parse_amount_user(amtW);
			if (!v || *v <= 0.0) {
				aux_dlg_set_status(st, L"Each part amount must be > 0.");
				return;
			}
			const int cat = static_cast<int>(SendMessageW(st.combos[i], CB_GETCURSEL, 0, 0));
			if (cat < 0) {
				aux_dlg_set_status(st, L"Pick a category for every part.");
				return;
			}
			const std::int64_t c = double_to_cents(*v);
			parts.push_back({ cat, c });
			sum += c;
		}
		if (parts.size() < 2) {
			aux_dlg_set_status(st, L"Need at least 2 non-empty parts.");
			return;
		}
		if (sum != st.orig.amountCents) {
			wchar_t buf[160]{};
			swprintf_s(buf, L"Parts sum %s but original is %s.",
				format_cents_w(sum).c_str(), format_cents_w(st.orig.amountCents).c_str());
			aux_dlg_set_status(st, buf);
			return;
		}
		int partNo = 0;
		for (const auto& p : parts) {
			Expense e = st.orig;
			e.description += " (part " + std::to_string(++partNo) + "/" + std::to_string(parts.size()) + ")";
			if (st.isIncome) {
				e.ic = static_cast<IncomeCategory>(std::clamp(p.cat, 0, static_cast<int>(std::size(kIncomeCategories)) - 1));
				e.ec = ExpenseCategory::Miscellaneous;
			}
			else {
				e.ec = static_cast<ExpenseCategory>(std::clamp(p.cat, 0, static_cast<int>(std::size(kCategories)) - 1));
			}
			e.amountCents = p.cents;
			st.splitResult.push_back(std::move(e));
		}
		DestroyWindow(dlg);
	}

	LRESULT CALLBACK aux_dlg_proc(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam) {
		auto* st = reinterpret_cast<AuxDlgState*>(GetWindowLongPtrW(dlg, GWLP_USERDATA));
		switch (msg) {
		case WM_CREATE: {
			st = static_cast<AuxDlgState*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
			SetWindowLongPtrW(dlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
			st->font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
				CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
			st->fontBold = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
				CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
			const bool split = (st->mode == AuxDlgMode::Split);
			const bool setAcc = (st->mode == AuxDlgMode::SetAccount);
			const int rows = split ? 4 : 1;

			auto mk_static = [&](const wchar_t* text, int x, int y, int w, int h,
					DWORD style = SS_LEFT, HFONT f = nullptr) {
				HWND s = CreateWindowExW(0, L"STATIC", text,
					WS_CHILD | WS_VISIBLE | style, x, y, w, h, dlg, nullptr, st->hInst, nullptr);
				SendMessageW(s, WM_SETFONT, reinterpret_cast<WPARAM>(f ? f : st->font), TRUE);
				return s;
			};

			// Header: judul bold + deskripsi + baris info transaksi.
			mk_static(split ? L"Split transaction" : (setAcc ? L"Set account" : L"Set category"),
				14, 12, 540, 22, SS_LEFT, st->fontBold);
			int y = 38;
			if (split) {
				mk_static(utf8_to_wide(st->orig.description).c_str(),
					14, y, 540, 20, SS_ENDELLIPSIS);
				y += 22;
				std::wstring info = L"Total: " + format_cents_w(st->orig.amountCents)
					+ L" " + utf8_to_wide(st->orig.currency)
					+ L"   |   " + format_date_w(st->orig.date)
					+ L"   |   " + (st->orig.account.empty() ? std::wstring(L"-")
						: utf8_to_wide(st->orig.account));
				mk_static(info.c_str(), 14, y, 540, 18, SS_ENDELLIPSIS);
				y += 24;
				// Header kolom
				mk_static(L"Category", 40, y, 260, 16);
				mk_static(L"Amount", 330, y, 200, 16);
				y += 22;
			}
			else {
				wchar_t sub[96]{};
				swprintf_s(sub, setAcc ? L"Apply to %zu selected row(s) - pick or type an account"
					: L"Apply to %zu selected row(s)", st->selCount);
				mk_static(sub, 14, y, 540, 20, SS_ENDELLIPSIS);
				y += 30;
			}

			const wchar_t* const* cats = st->isIncome ? kIncomeCategories : kCategories;
			const int catCount = st->isIncome ? static_cast<int>(std::size(kIncomeCategories))
				: static_cast<int>(std::size(kCategories));
			st->catNames = cats;
			st->catCount = catCount;
			for (int i = 0; i < rows; ++i) {
				if (split) {
					wchar_t partLbl[32]{};
					swprintf_s(partLbl, L"%d.", i + 1);
					mk_static(partLbl, 14, y + 3, 22, 18);
				}
				const int cbX = split ? 40 : 16;
				const int cbW = split ? 270 : 430;
				const DWORD cbStyle = setAcc
					? (WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP)
					: (WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP);
				HWND cb = CreateWindowExW(0, L"COMBOBOX", nullptr, cbStyle,
					cbX, y, cbW, 200, dlg,
					reinterpret_cast<HMENU>(static_cast<INT_PTR>(AUX_ID_COMBO_BASE + i)), st->hInst, nullptr);
				if (setAcc) {
					for (const auto& n : st->acctNames) {
						SendMessageW(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(n.c_str()));
					}
					SendMessageW(cb, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"type or pick account..."));
				}
				else {
					for (int c = 0; c < catCount; ++c) {
						SendMessageW(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(cats[c]));
					}
					SendMessageW(cb, CB_SETCURSEL, 0, 0);
				}
				SendMessageW(cb, WM_SETFONT, reinterpret_cast<WPARAM>(st->font), TRUE);
				st->combos[i] = cb;

				if (split) {
					HWND ed = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
						WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_RIGHT,
						330, y, 200, 23, dlg,
						reinterpret_cast<HMENU>(static_cast<INT_PTR>(AUX_ID_EDIT_BASE + i)), st->hInst, nullptr);
					SendMessageW(ed, WM_SETFONT, reinterpret_cast<WPARAM>(st->font), TRUE);
					SendMessageW(ed, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"0.00"));
					st->edits[i] = ed;
				}
				y += 30;
			}

			st->sumLbl = mk_static(L"", 16, y + 2, split ? 544 : 330, 20);
			// Mode Split: status/error di baris sendiri full-width agar tidak
			// pernah terpotong; mode lain tetap satu baris footer.
			st->statusLbl = split
				? mk_static(L"", 16, y + 24, 544, 18)
				: mk_static(L"", 350, y + 2, 200, 20);
			y += split ? 48 : 32;

			const int btnY = y + 6;
			if (split) {
				HWND btnFill = CreateWindowExW(0, L"BUTTON", L"Fill rest",
					WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					204, btnY, 110, 28, dlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(AUX_ID_FILL)), st->hInst, nullptr);
				SendMessageW(btnFill, WM_SETFONT, reinterpret_cast<WPARAM>(st->font), TRUE);
			}
			HWND btnCancel = CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
				split ? 366 : 266, btnY, 92, 28, dlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(AUX_ID_CANCEL)), st->hInst, nullptr);
			HWND btnOk = CreateWindowExW(0, L"BUTTON", split ? L"Split" : L"Apply",
				WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
				split ? 466 : 366, btnY, 92, 28, dlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(AUX_ID_OK)), st->hInst, nullptr);
			SendMessageW(btnOk, WM_SETFONT, reinterpret_cast<WPARAM>(st->fontBold), TRUE);
			SendMessageW(btnCancel, WM_SETFONT, reinterpret_cast<WPARAM>(st->font), TRUE);
			aux_dlg_update_sum(*st);
			return 0;
		}
		case WM_COMMAND: {
			const int id = LOWORD(wParam);
			const int code = HIWORD(wParam);
			if (st && code == EN_CHANGE && id >= AUX_ID_EDIT_BASE && id < AUX_ID_EDIT_BASE + 4) {
				const int i = id - AUX_ID_EDIT_BASE;
				if (st->mode == AuxDlgMode::Split && st->edits[i]) {
					regroup_edit_live(st->edits[i]);
					aux_dlg_update_sum(*st);
				}
				return 0;
			}
			if (st && code == CBN_SELCHANGE && st->mode == AuxDlgMode::SetCategory) {
				aux_dlg_update_sum(*st);
				return 0;
			}
			if (st && (code == CBN_SELCHANGE || code == CBN_EDITUPDATE)
				&& st->mode == AuxDlgMode::SetAccount) {
				aux_dlg_update_sum(*st);
				return 0;
			}
			if (id == AUX_ID_FILL) { aux_dlg_fill_rest(*st); return 0; }
			if (id == AUX_ID_OK) { aux_dlg_ok(*st, dlg); return 0; }
			if (id == AUX_ID_CANCEL) { DestroyWindow(dlg); return 0; }
			return 0;
		}
		case WM_CLOSE:
			DestroyWindow(dlg);
			return 0;
		case WM_DESTROY:
			if (st && st->font) { DeleteObject(st->font); st->font = nullptr; }
			if (st && st->fontBold) { DeleteObject(st->fontBold); st->fontBold = nullptr; }
			// Bangunkan modal loop tanpa mematikan app (WM_NULL diabaikan dispatcher).
			PostThreadMessageW(GetCurrentThreadId(), WM_NULL, 0, 0);
			return 0;
		}
		return DefWindowProcW(dlg, msg, wParam, lParam);
	}

	bool ensure_aux_dlg_class(HINSTANCE hInst) {
		static bool done = false;
		if (done) return true;
		WNDCLASSEXW wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = aux_dlg_proc;
		wc.hInstance = hInst;
		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
		wc.lpszClassName = L"SenMoneyAuxDlg";
		done = (RegisterClassExW(&wc) != 0);
		return done;
	}

	void center_on_parent(HWND dlg, HWND parent, int w, int h) {
		RECT pr{};
		GetWindowRect(parent, &pr);
		const int x = pr.left + ((pr.right - pr.left) - w) / 2;
		const int y = pr.top + ((pr.bottom - pr.top) - h) / 2;
		SetWindowPos(dlg, nullptr, x, y, w, h, SWP_NOZORDER);
	}

	// Jalankan modal loop sederhana sampai window ditutup.
	void run_modal_dlg(HWND dlg) {
		ShowWindow(dlg, SW_SHOW);
		UpdateWindow(dlg);
		MSG m{};
		while (IsWindow(dlg) && GetMessageW(&m, nullptr, 0, 0)) {
			// IsDialogMessage memberi navigasi Tab + Enter=default button
			// hanya untuk pesan milik dialog ini (bukan window utama).
			if ((m.hwnd == dlg || IsChild(dlg, m.hwnd)) && IsDialogMessageW(dlg, &m)) continue;
			TranslateMessage(&m);
			DispatchMessageW(&m);
		}
	}

	std::optional<std::vector<Expense>> show_split_dialog(HWND parent, const Expense& orig) {
		HINSTANCE hInst = GetModuleHandleW(nullptr);
		if (!ensure_aux_dlg_class(hInst)) return std::nullopt;
		AuxDlgState st{};
		st.mode = AuxDlgMode::Split;
		st.orig = orig;
		st.isIncome = is_income(orig);
		st.hInst = hInst;
		HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, L"SenMoneyAuxDlg",
			L"Split transaction", WS_POPUP | WS_CAPTION | WS_SYSMENU,
			CW_USEDEFAULT, CW_USEDEFAULT, 580, 362, parent, nullptr, hInst, &st);
		if (!dlg) return std::nullopt;
		EnableWindow(parent, FALSE);
		center_on_parent(dlg, parent, 580, 362);
		run_modal_dlg(dlg);
		EnableWindow(parent, TRUE);
		SetFocus(parent);
		if (st.splitResult.size() >= 2) return st.splitResult;
		return std::nullopt;
	}

	int show_category_dialog(HWND parent, bool isIncome, std::size_t selCount) {
		HINSTANCE hInst = GetModuleHandleW(nullptr);
		if (!ensure_aux_dlg_class(hInst)) return -1;
		AuxDlgState st{};
		st.mode = AuxDlgMode::SetCategory;
		st.isIncome = isIncome;
		st.selCount = selCount;
		st.hInst = hInst;
		HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, L"SenMoneyAuxDlg",
			L"Set category", WS_POPUP | WS_CAPTION | WS_SYSMENU,
			CW_USEDEFAULT, CW_USEDEFAULT, 480, 210, parent, nullptr, hInst, &st);
		if (!dlg) return -1;
		EnableWindow(parent, FALSE);
		center_on_parent(dlg, parent, 480, 210);
		run_modal_dlg(dlg);
		EnableWindow(parent, TRUE);
		SetFocus(parent);
		return st.catResult;
	}

	// Dialog bulk "Set Account": combo editable berisi nama akun yang sudah ada,
	// user boleh mengetik nama baru.
	std::optional<std::wstring> show_setaccount_dialog(
		HWND parent, const std::vector<std::wstring>& names, std::size_t selCount) {
		HINSTANCE hInst = GetModuleHandleW(nullptr);
		if (!ensure_aux_dlg_class(hInst)) return std::nullopt;
		AuxDlgState st{};
		st.mode = AuxDlgMode::SetAccount;
		st.selCount = selCount;
		st.acctNames = names;
		st.hInst = hInst;
		HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, L"SenMoneyAuxDlg",
			L"Set account", WS_POPUP | WS_CAPTION | WS_SYSMENU,
			CW_USEDEFAULT, CW_USEDEFAULT, 480, 210, parent, nullptr, hInst, &st);
		if (!dlg) return std::nullopt;
		EnableWindow(parent, FALSE);
		center_on_parent(dlg, parent, 480, 210);
		run_modal_dlg(dlg);
		EnableWindow(parent, TRUE);
		SetFocus(parent);
		if (!st.strResult.empty()) return st.strResult;
		return std::nullopt;
	}

	void update_chart_tooltip(HWND hWnd, AppRuntime& app, POINT ptClient) {
		if (!app.ui.tooltip || !app.controller) return;
		POINT ptScreen = ptClient;
		ClientToScreen(hWnd, &ptScreen);

		auto hide_tip = [&]() {
			if (app.lastTooltipRow != -1) {
				app.lastTooltipRow = -1;
				SendMessageW(app.ui.tooltip, TTM_TRACKACTIVATE, FALSE, 0);
			}
			};

		if (app.activeTab == 1 && app.ui.chartCategory && IsWindowVisible(app.ui.chartCategory)) {
			RECT rc{};
			GetWindowRect(app.ui.chartCategory, &rc);
			if (!PtInRect(&rc, ptScreen)) { hide_tip(); return; }
			const int rowH = chart_row_height(app.ui.chartCategory);
			const int row = (ptScreen.y - rc.top >= 44) ? ((ptScreen.y - rc.top - 44) / rowH) : -1;
			if (row < 0 || row >= static_cast<int>(std::size(kCategories))) { hide_tip(); return; }
			if (row != app.lastTooltipRow) {
				app.lastTooltipRow = row;
				const auto& metrics = app.snapshot.metrics;
				std::int64_t c = 0; double pct = 0.0;
				for (const auto& m : metrics) {
					if (static_cast<int>(m.ec) == row) { c = m.sumCents; pct = m.sharePct; break; }
				}
				wchar_t tip[160]{};
				swprintf_s(tip, L"%s: %s (%.1f%%)", kCategories[row], format_cents_w(c).c_str(), pct);
				TTTOOLINFOW ti{}; ti.cbSize = sizeof(ti); ti.hwnd = hWnd; ti.uId = ID_PNL_CHART; ti.lpszText = tip;
				SendMessageW(app.ui.tooltip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
				SendMessageW(app.ui.tooltip, TTM_TRACKACTIVATE, TRUE, reinterpret_cast<LPARAM>(&ti));
			}
			TTTOOLINFOW ti{}; ti.cbSize = sizeof(ti); ti.hwnd = hWnd; ti.uId = ID_PNL_CHART;
			SendMessageW(app.ui.tooltip, TTM_TRACKPOSITION, 0, MAKELPARAM(ptScreen.x + 14, ptScreen.y + 14));
			return;
		}
		hide_tip();
	}

} // namespace

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR    lpCmdLine,
	_In_ int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	INITCOMMONCONTROLSEX icc{};
	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_TAB_CLASSES;
	InitCommonControlsEx(&icc);

	Gdiplus::GdiplusStartupInput gdipSi{};
	Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdipSi, nullptr);

	LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadStringW(hInstance, IDC_SENMONEY, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	if (!InitInstance(hInstance, nCmdShow)) {
		g_app.controller.reset();
		return FALSE;
	}

	ACCEL accels[] = {
		{ FVIRTKEY | FCONTROL, static_cast<WORD>('S'), ID_BTN_SAVE },
		{ FVIRTKEY | FCONTROL, static_cast<WORD>('Z'), ID_BTN_UNDO },
		{ FVIRTKEY | FCONTROL, static_cast<WORD>('Y'), ID_BTN_REDO },
		{ FVIRTKEY | FCONTROL, static_cast<WORD>('N'), ID_BTN_ADD },
		{ FVIRTKEY | FALT, static_cast<WORD>('?'), IDM_ABOUT },
		{ FVIRTKEY | FALT, static_cast<WORD>('/'), IDM_ABOUT },
	};
	HACCEL hAccelTable = CreateAcceleratorTableW(accels, static_cast<int>(std::size(accels)));

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0)) {
		if (!TranslateAcceleratorW(g_app.mainHwnd ? g_app.mainHwnd : msg.hwnd, hAccelTable, &msg)) {
			const bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
			if (msg.message == WM_KEYDOWN && ctrlDown && (msg.wParam == 'S' || msg.wParam == 's')) {
				SendMessageW(GetAncestor(msg.hwnd, GA_ROOT), WM_COMMAND, MAKEWPARAM(ID_BTN_SAVE, BN_CLICKED), 0);
				continue;
			}
			if (msg.message == WM_KEYDOWN && ctrlDown && (msg.wParam == 'Z' || msg.wParam == 'z')) {
				SendMessageW(GetAncestor(msg.hwnd, GA_ROOT), WM_COMMAND, MAKEWPARAM(ID_BTN_UNDO, BN_CLICKED), 0);
				continue;
			}
			if (msg.message == WM_KEYDOWN && ctrlDown && (msg.wParam == 'Y' || msg.wParam == 'y')) {
				SendMessageW(GetAncestor(msg.hwnd, GA_ROOT), WM_COMMAND, MAKEWPARAM(ID_BTN_REDO, BN_CLICKED), 0);
				continue;
			}
			if (msg.message == WM_KEYDOWN && ctrlDown && (msg.wParam == 'A' || msg.wParam == 'a')) {
				if (msg.hwnd == g_app.ui.listExpenses) {
					// Ctrl+A di ledger: select semua baris yang sedang terlihat
					// (berguna untuk bulk Set Category/Account/Delete).
					const int n = ListView_GetItemCount(g_app.ui.listExpenses);
					for (int i = 0; i < n; ++i) {
						ListView_SetItemState(g_app.ui.listExpenses, i, LVIS_SELECTED, LVIS_SELECTED);
					}
					continue;
				}
				// Ctrl+A di field EDIT: select semua teks (EDIT standalone tidak
				// punya select-all bawaan — biasanya cuma jalan di dialog).
				wchar_t clsA[32]{};
				GetClassNameW(msg.hwnd, clsA, 32);
				if (_wcsicmp(clsA, L"Edit") == 0) {
					SendMessageW(msg.hwnd, EM_SETSEL, 0, static_cast<LPARAM>(-1));
					continue;
				}
			}
			if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN &&
				(msg.hwnd == g_app.ui.desc || msg.hwnd == g_app.ui.amount ||
					msg.hwnd == g_app.ui.account || msg.hwnd == g_app.ui.toAccount ||
					msg.hwnd == g_app.ui.date ||
					msg.hwnd == g_app.ui.currency)) {
				const int cmd = g_app.editingIndex.has_value() ? ID_BTN_UPDATE : ID_BTN_ADD;
				SendMessageW(GetAncestor(msg.hwnd, GA_ROOT), WM_COMMAND, MAKEWPARAM(cmd, BN_CLICKED), 0);
				continue;
			}
			if (msg.message == WM_KEYDOWN && msg.wParam == VK_DELETE && msg.hwnd == g_app.ui.listExpenses) {
				SendMessageW(GetParent(msg.hwnd), WM_COMMAND, MAKEWPARAM(ID_BTN_DELETE, BN_CLICKED), 0);
				continue;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
	}

	if (g_app.ui.tooltip) DestroyWindow(g_app.ui.tooltip);
	if (g_app.ui.fontBody) DeleteObject(g_app.ui.fontBody);
	if (g_app.ui.fontBold) DeleteObject(g_app.ui.fontBold);
	if (g_app.ui.fontKpi)  DeleteObject(g_app.ui.fontKpi);
	if (g_app.ui.theme.brApp)  DeleteObject(g_app.ui.theme.brApp);
	if (g_app.ui.theme.brCard) DeleteObject(g_app.ui.theme.brCard);
	if (g_app.ui.theme.brEdit) DeleteObject(g_app.ui.theme.brEdit);
	g_app.controller.reset();
	Gdiplus::GdiplusShutdown(g_gdiplusToken);
	return static_cast<int>(msg.wParam);
}

ATOM MyRegisterClass(HINSTANCE hInstance) {
	WNDCLASSEXW wcex{};
	wcex.cbSize = sizeof(WNDCLASSEXW);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_SENMONEY));
	wcex.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wcex.hbrBackground = nullptr;
	wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_SENMONEY);
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIconW(wcex.hInstance, MAKEINTRESOURCEW(IDI_SMALL));
	return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
	hInst = hInstance;
	g_app.controller = std::make_unique<AppController>(default_csv_path());

	HWND hWnd = CreateWindowW(
		szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, 1440, 780,
		nullptr, nullptr, hInstance, &g_app);
	if (!hWnd) return FALSE;

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
	case WM_NCCREATE: {
		auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
		auto* app = static_cast<AppRuntime*>(cs->lpCreateParams);
		SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
		return TRUE;
	}
	case WM_CREATE: {
		auto* app = get_runtime(hWnd);
		if (!app || !app->controller) return -1;
		app->mainHwnd = hWnd;
		app->hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hWnd, GWLP_HINSTANCE));
		app->controller->loadExpenses();
		load_budgets_csv(*app);
		load_fx_rates(*app);
		load_accounts_csv(*app);
		load_goals_csv(*app);
		app->lastCsvMtime = read_mtime(app->controller->csvPath());
		app->lastSavedSnapshot = take_snapshot(*app->controller);
		app->dirty = false;

		if (!run_cents_self_check()) {
			append_audit_log(app->controller->csvPath(), "WARN_CENTS_SELF_CHECK", "integrity check failed");
		}

		app->ui.theme.apply();

		const UINT dpi = GetDpiForWindow(hWnd);
		const int sBody = -MulDiv(10, static_cast<int>(dpi), 96);
		const int sKpi = -MulDiv(15, static_cast<int>(dpi), 96);

		app->ui.fontBody = CreateFontW(sBody, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
		app->ui.fontBold = CreateFontW(sBody, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
		app->ui.fontKpi = CreateFontW(sKpi, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

		auto& ui = app->ui;
		const DWORD editStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
		const DWORD comboStyle = WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL;
		const DWORD editableComboStyle = WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP;

		ui.kpiPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_KPI, hInst);

		ui.lblFilter = make_ctl(hWnd, L"STATIC", L"Category", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.filter = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_FILTER, hInst);
		SendMessageW(ui.filter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"All"));
		for (const wchar_t* c : kCategories) SendMessageW(ui.filter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c));
		SendMessageW(ui.filter, CB_SETCURSEL, 0, 0);

		ui.lblMonth = make_ctl(hWnd, L"STATIC", L"Month", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.month = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_MONTH, hInst);

		ui.lblPreset = make_ctl(hWnd, L"STATIC", L"Preset", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.preset = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_PRESET, hInst);
		SendMessageW(ui.preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"None"));
		SendMessageW(ui.preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Last 7 Days"));
		SendMessageW(ui.preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Outliers Only"));
		SendMessageW(ui.preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Over Budget"));
		SendMessageW(ui.preset, CB_SETCURSEL, 0, 0);

		ui.lblSearch = make_ctl(hWnd, L"STATIC", L"Search", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.search = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_SEARCH, hInst);
		SendMessageW(ui.search, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"desc... or category..."));

		ui.lblDateFrom = make_ctl(hWnd, L"STATIC", L"From", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtFrom = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_DATE_FROM, hInst);
		SendMessageW(ui.edtFrom, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"YYYY-MM-DD"));
		ui.lblDateTo = make_ctl(hWnd, L"STATIC", L"To", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtTo = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_DATE_TO, hInst);
		SendMessageW(ui.edtTo, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"YYYY-MM-DD"));

		ui.lblKind = make_ctl(hWnd, L"STATIC", L"Type", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.kind = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_KIND, hInst);
		SendMessageW(ui.kind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Expense"));
		SendMessageW(ui.kind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Income"));
		SendMessageW(ui.kind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Transfer"));
		SendMessageW(ui.kind, CB_SETCURSEL, 0, 0);

		ui.lblCategory = make_ctl(hWnd, L"STATIC", L"Category", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.category = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_CATEGORY, hInst);
		for (const wchar_t* c : kCategories) SendMessageW(ui.category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c));
		SendMessageW(ui.category, CB_SETCURSEL, 0, 0);

		ui.lblInCat = make_ctl(hWnd, L"STATIC", L"Income Cat", WS_CHILD, 0, hInst);
		ui.inCat = make_ctl(hWnd, L"COMBOBOX", nullptr, (comboStyle & ~static_cast<DWORD>(WS_VISIBLE)), ID_CMB_INCAT, hInst);
		for (const wchar_t* c : kIncomeCategories) SendMessageW(ui.inCat, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c));
		SendMessageW(ui.inCat, CB_SETCURSEL, 0, 0);

		ui.lblCurrency = make_ctl(hWnd, L"STATIC", L"Ccy", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.currency = make_ctl(hWnd, L"EDIT", L"IDR", editStyle, ID_EDT_CURRENCY, hInst);
		SendMessageW(ui.currency, EM_SETLIMITTEXT, 8, 0);

		ui.lblAccount = make_ctl(hWnd, L"STATIC", L"Account", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.account = make_ctl(hWnd, L"COMBOBOX", nullptr, editableComboStyle, ID_EDT_ACCOUNT, hInst);
		SendMessageW(ui.account, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"e.g. BCA, Cash"));

		ui.lblToAcc = make_ctl(hWnd, L"STATIC", L"To", WS_CHILD, 0, hInst);
		ui.toAccount = make_ctl(hWnd, L"COMBOBOX", nullptr, (editableComboStyle & ~static_cast<DWORD>(WS_VISIBLE)), ID_EDT_ACCOUNT_TO, hInst);
		SendMessageW(ui.toAccount, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"destination account"));

		ui.lblAmount = make_ctl(hWnd, L"STATIC", L"Amount", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.amount = make_ctl(hWnd, L"EDIT", L"25000", editStyle, ID_EDT_AMOUNT, hInst);

		ui.lblDate = make_ctl(hWnd, L"STATIC", L"Date", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.date = make_ctl(hWnd, L"EDIT", L"2026-12-25", editStyle, ID_EDT_DATE, hInst);

		ui.lblDesc = make_ctl(hWnd, L"STATIC", L"Description", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.desc = make_ctl(hWnd, L"COMBOBOX", nullptr, editableComboStyle, ID_EDT_DESC, hInst);
		SendMessageW(ui.desc, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"type or pick history..."));

		ui.btnAdd = make_ctl(hWnd, L"BUTTON", L"Add", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_ADD, hInst);
		ui.btnUpdate = make_ctl(hWnd, L"BUTTON", L"Update", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_UPDATE, hInst);
		ui.btnCancel = make_ctl(hWnd, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_CANCEL, hInst);
		ui.btnDelete = make_ctl(hWnd, L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_DELETE, hInst);
		ui.btnUndo = make_ctl(hWnd, L"BUTTON", L"Undo", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_UNDO, hInst);
		ui.btnRedo = make_ctl(hWnd, L"BUTTON", L"Redo", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_REDO, hInst);
		ui.btnSave = make_ctl(hWnd, L"BUTTON", L"Save", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_SAVE, hInst);
		ui.btnReload = make_ctl(hWnd, L"BUTTON", L"Reload", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_RELOAD, hInst);
		ui.btnExport = make_ctl(hWnd, L"BUTTON", L"Export", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_EXPORT, hInst);
		ui.btnImport = make_ctl(hWnd, L"BUTTON", L"Import", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_IMPORT, hInst);
		ui.btnReset = make_ctl(hWnd, L"BUTTON", L"Reset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_RESET, hInst);
		ui.btnSplit = make_ctl(hWnd, L"BUTTON", L"Split", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_SPLIT, hInst);
		ui.btnPdf = make_ctl(hWnd, L"BUTTON", L"PDF", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_PDF, hInst);

		ui.tab = make_ctl(hWnd, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, ID_TAB_MAIN, hInst);
		const wchar_t* tabs[] = {
			L"Home", L"Ledger & Chart", L"Trend & Anomaly", L"Breakdown & Pareto",
			L"Budget & What-If", L"Insights", L"Net Worth", L"Planning"
		};
		for (int i = 0; i < 8; ++i) {
			TCITEMW ti{}; ti.mask = TCIF_TEXT; ti.pszText = const_cast<wchar_t*>(tabs[i]);
			TabCtrl_InsertItem(ui.tab, i, &ti);
		}

		ui.chartFiltered = make_ctl(hWnd, L"BUTTON", L"Scope: Filtered", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, ID_CHK_CHART_F, hInst);
		SendMessageW(ui.chartFiltered, BM_SETCHECK, BST_CHECKED, 0);

		const DWORD lvStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SHOWSELALWAYS;
		ui.listExpenses = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_EXPENSES, hInst);
		ListView_SetExtendedListViewStyle(ui.listExpenses, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		const wchar_t* expHdr[] = { L"Date", L"Type", L"Category", L"Amount", L"Ccy", L"Account", L"Description" };
		const int expW[] = { 105, 80, 130, 115, 55, 90, 460 };
		for (int i = 0; i < 7; ++i) {
			LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
			col.pszText = const_cast<wchar_t*>(expHdr[i]); col.cx = expW[i];
			col.fmt = (i == 2) ? LVCFMT_RIGHT : LVCFMT_LEFT;
			ListView_InsertColumn(ui.listExpenses, i, &col);
		}
		ui.chartCategory = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, ID_PNL_CHART, hInst);

		ui.lblAnomaly = make_ctl(hWnd, L"STATIC", L"Method", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.anomalyMode = make_ctl(hWnd, L"COMBOBOX", nullptr, comboStyle, ID_CMB_ANOMALY, hInst);
		SendMessageW(ui.anomalyMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Z-Score"));
		SendMessageW(ui.anomalyMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"IQR Fence"));
		SendMessageW(ui.anomalyMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Modified Z-Score"));
		SendMessageW(ui.anomalyMode, CB_SETCURSEL, 0, 0);

		ui.trendChart = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_TREND, hInst);
		ui.listOutliers = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_OUTLIERS, hInst);
		ListView_SetExtendedListViewStyle(ui.listOutliers, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		const wchar_t* outHdr[] = { L"Date", L"Category", L"Amount", L"Score", L"Description" };
		const int outW[] = { 115, 145, 130, 90, 560 };
		for (int i = 0; i < 5; ++i) {
			LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
			col.pszText = const_cast<wchar_t*>(outHdr[i]); col.cx = outW[i];
			col.fmt = (i == 2 || i == 3) ? LVCFMT_RIGHT : LVCFMT_LEFT;
			ListView_InsertColumn(ui.listOutliers, i, &col);
		}

		ui.listMetrics = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_METRICS, hInst);
		ListView_SetExtendedListViewStyle(ui.listMetrics, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		const wchar_t* metHdr[] = { L"Category", L"Cnt", L"Total", L"Share %", L"Cum. %", L"Max", L"MoM Δ" };
		const int metW[] = { 140, 70, 130, 80, 80, 120, 90 };
		for (int i = 0; i < 7; ++i) {
			LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
			col.pszText = const_cast<wchar_t*>(metHdr[i]); col.cx = metW[i];
			col.fmt = (i >= 1) ? LVCFMT_RIGHT : LVCFMT_LEFT;
			ListView_InsertColumn(ui.listMetrics, i, &col);
		}
		ui.paretoChart = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_PARETO, hInst);

		ui.insightsPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_INSIGHTS, hInst);
		ui.lblRecRules = make_ctl(hWnd, L"STATIC", L"Recurring Patterns", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listRecurring = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_RECURRING, hInst);
		ListView_SetExtendedListViewStyle(ui.listRecurring, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* rh[] = { L"Merchant", L"Category", L"Avg", L"Interval (days)", L"Cnt", L"Last seen", L"Next due" };
			const int rw[] = { 130, 100, 100, 90, 50, 90, 90 };
			for (int i = 0; i < 7; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(rh[i]); col.cx = rw[i];
				col.fmt = (i >= 2) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listRecurring, i, &col);
			}
		}
		ui.lblDecompOut = make_ctl(hWnd, L"STATIC", L"Outlier Split", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listDecomp = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_DECOMP, hInst);
		ListView_SetExtendedListViewStyle(ui.listDecomp, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* dh[] = { L"Date", L"Description", L"Score", L"Type" };
			const int dw[] = { 100, 240, 70, 110 };
			for (int i = 0; i < 4; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(dh[i]); col.cx = dw[i];
				col.fmt = (i == 2) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listDecomp, i, &col);
			}
		}
		ui.lblTagDrift = make_ctl(hWnd, L"STATIC", L"Tag / Merchant Drift", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listTags = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_TAGS, hInst);
		ListView_SetExtendedListViewStyle(ui.listTags, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* th[] = { L"Label", L"Total", L"Count" };
			const int tw[] = { 200, 130, 70 };
			for (int i = 0; i < 3; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(th[i]); col.cx = tw[i];
				col.fmt = (i >= 1) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listTags, i, &col);
			}
		}

		ui.budgetPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_BUDGET, hInst);
		ui.heatmapPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_HEATMAP, hInst);
		ui.lblBudget = make_ctl(hWnd, L"STATIC", L"Budget Cat.", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtBudget = make_ctl(hWnd, L"EDIT", L"150000.00", editStyle, ID_EDT_BUDGET, hInst);
		ui.btnSaveBudget = make_ctl(hWnd, L"BUTTON", L"Save Budget", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_SAVE_BGT, hInst);
		ui.lblCutPct = make_ctl(hWnd, L"STATIC", L"Cut %", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtCutPct = make_ctl(hWnd, L"EDIT", L"15", editStyle, ID_EDT_CUT_PCT, hInst);
		ui.lblRecurring = make_ctl(hWnd, L"STATIC", L"Fixed/mo", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtRecurring = make_ctl(hWnd, L"EDIT", L"0", editStyle, ID_EDT_RECURRING, hInst);
		ui.btnSimApply = make_ctl(hWnd, L"BUTTON", L"Toggle Sim", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_SIM_APPLY, hInst);

		// Tab 0: Home — dashboard panel + recent transactions
		ui.dashboardPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_DASH, hInst);
		ui.lblRecent = make_ctl(hWnd, L"STATIC", L"Recent Transactions", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listRecent = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_RECENT, hInst);
		ListView_SetExtendedListViewStyle(ui.listRecent, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* rh[] = { L"Date", L"Type", L"Category", L"Amount", L"Account", L"Description" };
			const int rw[] = { 105, 80, 130, 115, 100, 500 };
			for (int i = 0; i < 6; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(rh[i]); col.cx = rw[i];
				col.fmt = (i == 3) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listRecent, i, &col);
			}
		}

		// Tab 5: Net Worth
		ui.netWorthPanel = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_NETWORTH, hInst);
		ui.chartNetWorth = make_ctl(hWnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, ID_PNL_CHART_NW, hInst);
		ui.listAccounts = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_ACCOUNTS, hInst);
		ListView_SetExtendedListViewStyle(ui.listAccounts, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* ah[] = { L"Account", L"Ccy", L"Opening (IDR)", L"Balance (IDR)", L"Cnt" };
			const int aw[] = { 200, 60, 160, 160, 60 };
			for (int i = 0; i < 5; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(ah[i]); col.cx = aw[i];
				col.fmt = (i >= 2) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listAccounts, i, &col);
			}
		}
		ui.lblAccName = make_ctl(hWnd, L"STATIC", L"Name", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtAccName = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_ACC_NAME, hInst);
		ui.lblAccOpen = make_ctl(hWnd, L"STATIC", L"Opening", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtAccOpen = make_ctl(hWnd, L"EDIT", L"0", editStyle, ID_EDT_ACC_OPEN, hInst);
		ui.lblAccCur = make_ctl(hWnd, L"STATIC", L"Current", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtAccCur = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_ACC_CUR, hInst);
		ui.lblAccCcy = make_ctl(hWnd, L"STATIC", L"Ccy", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtAccCcy = make_ctl(hWnd, L"EDIT", L"IDR", editStyle, ID_EDT_ACC_CCY, hInst);
		SendMessageW(ui.edtAccCcy, EM_SETLIMITTEXT, 8, 0);
		ui.btnAccAdd = make_ctl(hWnd, L"BUTTON", L"Add/Update", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_ACC_ADD, hInst);
		ui.btnAccEdit = make_ctl(hWnd, L"BUTTON", L"Edit", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_ACC_EDIT, hInst);
		ui.btnAccDel = make_ctl(hWnd, L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_ACC_DEL, hInst);

		// Tab 6: Planning
		ui.lblGoalHdr = make_ctl(hWnd, L"STATIC", L"Savings Goals", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listGoals = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_GOALS, hInst);
		ListView_SetExtendedListViewStyle(ui.listGoals, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* gh[] = { L"Goal", L"Target (IDR)", L"Saved", L"Save/mo", L"Progress", L"Deadline", L"Projected", L"Status" };
			const int gw[] = { 130, 125, 115, 105, 70, 100, 100, 160 };
			for (int i = 0; i < 8; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(gh[i]); col.cx = gw[i];
				col.fmt = (i >= 1 && i <= 4) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listGoals, i, &col);
			}
		}
		ui.lblGoalName = make_ctl(hWnd, L"STATIC", L"Name", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtGoalName = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_GOAL_NAME, hInst);
		ui.lblGoalTarget = make_ctl(hWnd, L"STATIC", L"Target", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtGoalTarget = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_GOAL_TARGET, hInst);
		SendMessageW(ui.edtGoalTarget, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"amount IDR"));
		ui.lblGoalSaved = make_ctl(hWnd, L"STATIC", L"Saved", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtGoalSaved = make_ctl(hWnd, L"EDIT", L"0", editStyle, ID_EDT_GOAL_SAVED, hInst);
		ui.lblGoalDeadline = make_ctl(hWnd, L"STATIC", L"Deadline", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtGoalDeadline = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_GOAL_DEADLINE, hInst);
		SendMessageW(ui.edtGoalDeadline, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"YYYY-MM-DD"));
		ui.lblGoalSaveMo = make_ctl(hWnd, L"STATIC", L"Save/mo", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.edtGoalSaveMo = make_ctl(hWnd, L"EDIT", L"", editStyle, ID_EDT_GOAL_SAVEMO, hInst);
		SendMessageW(ui.edtGoalSaveMo, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"IDR/mo, 0=auto"));
		ui.btnGoalAdd = make_ctl(hWnd, L"BUTTON", L"Add/Update", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_GOAL_ADD, hInst);
		ui.btnGoalEdit = make_ctl(hWnd, L"BUTTON", L"Edit", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_GOAL_EDIT, hInst);
		ui.btnGoalDel = make_ctl(hWnd, L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ID_BTN_GOAL_DEL, hInst);
		ui.lblCfHdr = make_ctl(hWnd, L"STATIC", L"Cash-Flow Forecast - 6 months (all data, IDR)", WS_CHILD | WS_VISIBLE, 0, hInst);
		ui.listCashflow = make_ctl(hWnd, WC_LISTVIEWW, L"", lvStyle, ID_LV_CASHFLOW, hInst);
		ListView_SetExtendedListViewStyle(ui.listCashflow, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
		{
			const wchar_t* ch[] = { L"Month", L"Forecast In", L"Forecast Out", L"Net Forecast", L"Net 80% Range (IDR)" };
			const int cw[] = { 90, 150, 150, 150, 340 };
			for (int i = 0; i < 5; ++i) {
				LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
				col.pszText = const_cast<wchar_t*>(ch[i]); col.cx = cw[i];
				col.fmt = (i >= 1) ? LVCFMT_RIGHT : LVCFMT_LEFT;
				ListView_InsertColumn(ui.listCashflow, i, &col);
			}
		}

		ui.status = make_ctl(hWnd, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE, ID_STATUS_BAR, hInst);

		ui.tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP,
			CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, hWnd, nullptr, hInst, nullptr);
		if (ui.tooltip) {
			TTTOOLINFOW ti{}; ti.cbSize = sizeof(ti); ti.uFlags = TTF_IDISHWND | TTF_TRACK | TTF_ABSOLUTE;
			ti.hwnd = hWnd; ti.uId = ID_PNL_CHART; ti.lpszText = const_cast<wchar_t*>(L"");
			SendMessageW(ui.tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
		}

		EnumChildWindows(hWnd, [](HWND child, LPARAM lp) -> BOOL {
			auto* appPtr = reinterpret_cast<AppRuntime*>(lp);
			if (child != appPtr->ui.kpiPanel && child != appPtr->ui.chartCategory &&
				child != appPtr->ui.trendChart && child != appPtr->ui.paretoChart &&
				child != appPtr->ui.budgetPanel && child != appPtr->ui.heatmapPanel &&
				child != appPtr->ui.insightsPanel) {
				SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(appPtr->ui.fontBody), TRUE);
			}
			return TRUE;
			}, reinterpret_cast<LPARAM>(app));

		for (HWND lbl : {ui.lblFilter, ui.lblMonth, ui.lblPreset, ui.lblSearch, ui.lblDateFrom, ui.lblDateTo, ui.lblKind, ui.lblCategory, ui.lblInCat, ui.lblCurrency, ui.lblAccount, ui.lblToAcc, ui.lblAmount, ui.lblDate, ui.lblDesc, ui.lblAnomaly, ui.lblRecRules, ui.lblDecompOut, ui.lblTagDrift, ui.lblBudget, ui.lblCutPct, ui.lblRecurring, ui.lblAccName, ui.lblAccOpen, ui.lblAccCur, ui.lblAccCcy, ui.lblGoalName, ui.lblGoalTarget, ui.lblGoalSaved, ui.lblGoalDeadline, ui.lblGoalSaveMo, ui.lblGoalHdr, ui.lblCfHdr, ui.lblRecent}) {
			SendMessageW(lbl, WM_SETFONT, reinterpret_cast<WPARAM>(ui.fontBold), TRUE);
		}

		{
			wchar_t buf[32]{};
			swprintf_s(buf, L"%.2f", cents_to_double(app->budgetsCents[0]));
			SetWindowTextW(ui.edtBudget, buf);
		}

		sync_month_combo(*app);
		layout_controls(hWnd, *app);
		rebuild_workbench(*app);
		return 0;
	}
	case WM_TIMER: {
		if (wParam == IDT_SEARCH_DEBOUNCE) {
			KillTimer(hWnd, IDT_SEARCH_DEBOUNCE);
			auto* app = get_runtime(hWnd);
			if (app && app->controller) {
				app->searchQuery = get_window_text_w(app->ui.search);
				const auto f = parse_date_w(get_window_text_w(app->ui.edtFrom));
				const auto t = parse_date_w(get_window_text_w(app->ui.edtTo));
				app->dateFrom = f;
				app->dateTo = t;
				rebuild_workbench(*app);
			}
		}
		return 0;
	}
	case WM_MOUSEMOVE: {
		if (auto* app = get_runtime(hWnd)) {
			POINT pt{ static_cast<SHORT>(LOWORD(lParam)), static_cast<SHORT>(HIWORD(lParam)) };
			update_chart_tooltip(hWnd, *app, pt);
		}
		return 0;
	}
	case WM_ERASEBKGND: {
		auto* app = get_runtime(hWnd);
		if (app && app->ui.theme.brApp) {
			RECT rc{}; GetClientRect(hWnd, &rc);
			FillRect(reinterpret_cast<HDC>(wParam), &rc, app->ui.theme.brApp);
			return 1;
		}
		break;
	}
	case WM_CTLCOLORSTATIC: {
		auto* app = get_runtime(hWnd);
		if (app) {
			HDC hdc = reinterpret_cast<HDC>(wParam);
			SetBkColor(hdc, app->ui.theme.bgApp);
			SetTextColor(hdc, app->ui.theme.textMain);
			return reinterpret_cast<LRESULT>(app->ui.theme.brApp);
		}
		break;
	}
	case WM_DRAWITEM: {
		auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
		auto* app = get_runtime(hWnd);
		if (app && dis) {
			switch (dis->CtlID) {
			case ID_PNL_KPI:     draw_kpi_cards(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_CHART:   draw_category_chart(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_TREND:   draw_trend_ema_chart(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_PARETO:  draw_pareto_chart(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_BUDGET:  draw_budget_burn_panel(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_HEATMAP: draw_heatmap_and_split(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_INSIGHTS: draw_insights_panel(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_NETWORTH: draw_networth_header(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_CHART_NW: draw_networth_chart(dis->hwndItem, dis->hDC, *app); return TRUE;
			case ID_PNL_DASH:    draw_dashboard_panel(dis->hwndItem, dis->hDC, *app); return TRUE;
			default: break;
			}
		}
		break;
	}
	case WM_SIZE: {
		if (auto* app = get_runtime(hWnd)) layout_controls(hWnd, *app);
		return 0;
	}
	case WM_NOTIFY: {
		auto* app = get_runtime(hWnd);
		auto* hdr = reinterpret_cast<NMHDR*>(lParam);
		if (!app || !app->controller || !hdr) break;

		if (hdr->idFrom == ID_TAB_MAIN && hdr->code == TCN_SELCHANGE) {
			app->activeTab = TabCtrl_GetCurSel(app->ui.tab);
			apply_tab_visibility(*app);
			rebuild_workbench(*app);
			return 0;
		}
		if (hdr->idFrom == ID_LV_EXPENSES) {
			if (hdr->code == LVN_COLUMNCLICK) {
				auto* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
				if (app->sortCol == nmlv->iSubItem) app->sortAsc = !app->sortAsc;
				else { app->sortCol = nmlv->iSubItem; app->sortAsc = (app->sortCol != 3); }
				rebuild_workbench(*app);
			}
			else if (hdr->code == NM_DBLCLK) {
				const int selRow = ListView_GetNextItem(app->ui.listExpenses, -1, LVNI_SELECTED);
				if (selRow >= 0 && static_cast<std::size_t>(selRow) < app->visibleIndices.size()) {
					begin_edit_row(*app, app->visibleIndices[static_cast<std::size_t>(selRow)]);
					set_status(*app, L"Editing row - Enter/Update to save, Cancel to abort.");
				}
			}
		}
		if (hdr->idFrom == ID_LV_GOALS && hdr->code == NM_DBLCLK) {
			const int selRow = ListView_GetNextItem(app->ui.listGoals, -1, LVNI_SELECTED);
			if (selRow >= 0 && static_cast<std::size_t>(selRow) < app->goals.size()) {
				load_goal_into_form(*app, static_cast<std::size_t>(selRow));
			}
		}
		if (hdr->idFrom == ID_LV_ACCOUNTS && hdr->code == NM_DBLCLK) {
			const int selRow = ListView_GetNextItem(app->ui.listAccounts, -1, LVNI_SELECTED);
			if (selRow >= 0 && static_cast<std::size_t>(selRow) < app->accounts.size()) {
				load_account_into_form(*app, static_cast<std::size_t>(selRow));
			}
		}
		// Drill-down: klik outlier -> filter ledger ke tanggal transaksi tsb.
		if (hdr->idFrom == ID_LV_OUTLIERS && hdr->code == NM_CLICK) {
			const int row = ListView_GetNextItem(app->ui.listOutliers, -1, LVNI_SELECTED);
			if (row >= 0 && static_cast<std::size_t>(row) < app->outliers.size()) {
				const auto& o = app->outliers[static_cast<std::size_t>(row)];
				if (o.expense.date.ok()) {
					const auto ymd = std::chrono::year_month_day{ o.expense.date };
					app->dateFrom = ymd;
					app->dateTo = ymd;
					SetWindowTextW(app->ui.edtFrom, format_date_w(ymd).c_str());
					SetWindowTextW(app->ui.edtTo, format_date_w(ymd).c_str());
					app->activeTab = 1; // Ledger
					TabCtrl_SetCurSel(app->ui.tab, 1);
					apply_tab_visibility(*app);
					rebuild_workbench(*app);
					set_status(*app, L"Ledger filtered to outlier date - clear date fields to reset.");
				}
			}
		}
		return 0;
	}
	case WM_CONTEXTMENU: {
		auto* app = get_runtime(hWnd);
		if (app && app->controller && reinterpret_cast<HWND>(wParam) == app->ui.listExpenses) {
			POINT ptScreen{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			if (ptScreen.x == -1 && ptScreen.y == -1) GetCursorPos(&ptScreen);
			POINT ptClient = ptScreen;
			ScreenToClient(app->ui.listExpenses, &ptClient);
			LVHITTESTINFO hti{};
			hti.pt = ptClient;
			const int hit = static_cast<int>(SendMessageW(app->ui.listExpenses, LVM_HITTEST, 0, reinterpret_cast<LPARAM>(&hti)));
			if (hit >= 0) {
				ListView_SetItemState(app->ui.listExpenses, hit, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
			}
			HMENU m = CreatePopupMenu();
			AppendMenuW(m, MF_STRING, IDM_CTX_EDIT, L"Edit\tEnter");
			AppendMenuW(m, MF_STRING, IDM_CTX_DUP, L"Duplicate");
			AppendMenuW(m, MF_STRING, IDM_CTX_SETCAT, L"Set Category...");
			AppendMenuW(m, MF_STRING, IDM_CTX_SETACC, L"Set Account...");
			AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
			AppendMenuW(m, MF_STRING, IDM_CTX_DEL, L"Delete\tDel");
			const int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY, ptScreen.x, ptScreen.y, 0, hWnd, nullptr);
			DestroyMenu(m);
			if (cmd) SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
		}
		return 0;
	}
	case WM_COMMAND: {
		auto* app = get_runtime(hWnd);
		const int wmId = LOWORD(wParam);
		const int wmCode = HIWORD(wParam);

		if (app && app->controller) {
			if (wmId == ID_PNL_CHART && wmCode == STN_CLICKED) {
				POINT pt{}; GetCursorPos(&pt); ScreenToClient(app->ui.chartCategory, &pt);
				const int rowH = chart_row_height(app->ui.chartCategory);
				const int row = (pt.y >= 44) ? ((pt.y - 44) / rowH) : -1;
				if (row >= 0 && row < static_cast<int>(std::size(kCategories))) {
					const int nextFilter = (app->filterSel == row + 1) ? 0 : (row + 1);
					app->filterSel = nextFilter;
					SendMessageW(app->ui.filter, CB_SETCURSEL, static_cast<WPARAM>(app->filterSel), 0);
					rebuild_workbench(*app);
				}
				return 0;
			}
			if (wmId == ID_CMB_FILTER && wmCode == CBN_SELCHANGE) {
				app->filterSel = static_cast<int>(SendMessageW(app->ui.filter, CB_GETCURSEL, 0, 0));
				rebuild_workbench(*app); return 0;
			}
			if (wmId == ID_CMB_MONTH && wmCode == CBN_SELCHANGE) {
				app->monthSel = static_cast<int>(SendMessageW(app->ui.month, CB_GETCURSEL, 0, 0));
				rebuild_workbench(*app); return 0;
			}
			if (wmId == ID_CMB_PRESET && wmCode == CBN_SELCHANGE) {
				const int s = static_cast<int>(SendMessageW(app->ui.preset, CB_GETCURSEL, 0, 0));
				app->filterPreset = (s == 1) ? FilterPreset::Last7Days
					: ((s == 2) ? FilterPreset::OutliersOnly
						: ((s == 3) ? FilterPreset::OverBudget : FilterPreset::None));
				rebuild_workbench(*app); return 0;
			}
			if (wmId == ID_CMB_KIND && wmCode == CBN_SELCHANGE) {
				const int s = static_cast<int>(SendMessageW(app->ui.kind, CB_GETCURSEL, 0, 0));
				set_form_kind_visibility(*app, s);
				return 0;
			}
			if (wmId == ID_CMB_CATEGORY && wmCode == CBN_SELCHANGE) {
				const int sel = static_cast<int>(SendMessageW(app->ui.category, CB_GETCURSEL, 0, 0));
				if (sel >= 0 && sel < static_cast<int>(std::size(kCategories))) {
					app->simTargetCat = static_cast<ExpenseCategory>(sel);
					wchar_t buf[32]{};
					swprintf_s(buf, L"%.2f", cents_to_double(app->budgetsCents[sel]));
					SetWindowTextW(app->ui.edtBudget, buf);
					InvalidateRect(app->ui.heatmapPanel, nullptr, TRUE);
				}
				return 0;
			}
			if (wmId == ID_CMB_ANOMALY && wmCode == CBN_SELCHANGE) {
				const int s = static_cast<int>(SendMessageW(app->ui.anomalyMode, CB_GETCURSEL, 0, 0));
				app->anomalyMode = (s == 1) ? AnomalyMode::IqrFence : ((s == 2) ? AnomalyMode::ModifiedZ : AnomalyMode::ZScore);
				rebuild_workbench(*app); return 0;
			}
			if (wmId == ID_CHK_CHART_F) {
				app->chartUseFiltered = (SendMessageW(app->ui.chartFiltered, BM_GETCHECK, 0, 0) == BST_CHECKED);
				rebuild_workbench(*app); return 0;
			}
			if (wmId == ID_EDT_SEARCH && wmCode == EN_CHANGE) {
				SetTimer(hWnd, IDT_SEARCH_DEBOUNCE, 250, nullptr);
				return 0;
			}
			if ((wmId == ID_EDT_DATE_FROM || wmId == ID_EDT_DATE_TO) && wmCode == EN_CHANGE) {
				SetTimer(hWnd, IDT_SEARCH_DEBOUNCE, 250, nullptr);
				return 0;
			}
			if (wmId == ID_EDT_AMOUNT && wmCode == EN_CHANGE) {
				// Reformat ribuan live hanya untuk input murni digit (caret-preserving).
				const std::wstring cur = get_window_text_w(app->ui.amount);
				if (auto rg = regroup_digits_w(cur); rg && *rg != cur) {
					const DWORD sel = static_cast<DWORD>(SendMessageW(app->ui.amount, EM_GETSEL, 0, 0));
					const int caret = static_cast<int>(LOWORD(sel));
					int digitsBefore = 0;
					for (int i = 0; i < caret && i < static_cast<int>(cur.size()); ++i) {
						if (cur[static_cast<std::size_t>(i)] >= L'0' && cur[static_cast<std::size_t>(i)] <= L'9') ++digitsBefore;
					}
					SetWindowTextW(app->ui.amount, rg->c_str());
					int pos = 0, seen = 0;
					while (pos < static_cast<int>(rg->size()) && seen < digitsBefore) {
						if ((*rg)[static_cast<std::size_t>(pos)] >= L'0' && (*rg)[static_cast<std::size_t>(pos)] <= L'9') ++seen;
						++pos;
					}
					SendMessageW(app->ui.amount, EM_SETSEL, pos, pos);
				}
				return 0;
			}
			if (wmId == ID_BTN_ADD) {
				auto res = read_form_input(*app);
				if (!res.fi) {
					if (!res.error.empty()) {
						set_status(*app, res.error.c_str());
						if (res.focusCtl) { SetFocus(res.focusCtl); MessageBeep(MB_ICONWARNING); }
					}
					return 0;
				}
				Expense e = form_to_expense(*res.fi);

				auto candidateList = take_snapshot(*app->controller);
				candidateList.push_back(e);
				const auto alerts = detect_duplicates(candidateList);
				if (!alerts.empty() && alerts.back().exactDuplicate) {
					if (MessageBoxW(hWnd, L"Possible duplicate entry (same date, category, amount). Add anyway?",
						L"Duplicate Guard", MB_YESNO | MB_ICONWARNING) != IDYES) {
						return 0;
					}
				}

				push_undo_snapshot(*app);
				if (app->controller->addExpense(e)) {
					app->dirty = true; app->editingIndex.reset();
					SetWindowTextW(app->ui.desc, L"");
					append_audit_log(app->controller->csvPath(), is_income(e) ? "ADD_INCOME" : "ADD", e.description);
					sync_month_combo(*app); rebuild_workbench(*app);
					const std::wstring ok = L"Added: " + utf8_to_wide(e.description);
					set_status(*app, ok.c_str());
					notify_toast(*app, ok);
				}
				return 0;
			}
			if (wmId == ID_BTN_UPDATE) {
				if (!app->editingIndex || *app->editingIndex >= app->controller->items().size()) {
					set_status(*app, L"Double-click a table row to edit it.");
					return 0;
				}
				auto res = read_form_input(*app);
				if (!res.fi) {
					if (!res.error.empty()) {
						set_status(*app, res.error.c_str());
						if (res.focusCtl) { SetFocus(res.focusCtl); MessageBeep(MB_ICONWARNING); }
					}
					return 0;
				}
				push_undo_snapshot(*app);
				Expense updated = form_to_expense(*res.fi);
				if (app->controller->updateAt(*app->editingIndex, std::move(updated))) {
					app->dirty = true; app->editingIndex.reset();
					SetWindowTextW(app->ui.desc, L"");
					append_audit_log(app->controller->csvPath(), "UPDATE", updated.description);
					sync_month_combo(*app); rebuild_workbench(*app);
					const std::wstring ok = L"Updated: " + utf8_to_wide(updated.description);
					set_status(*app, ok.c_str());
					notify_toast(*app, ok);
				}
				return 0;
			}
			if (wmId == ID_BTN_CANCEL) {
				app->editingIndex.reset(); SetWindowTextW(app->ui.desc, L"");
				set_status(*app, L"Edit cancelled."); return 0;
			}
			if (wmId == ID_BTN_DELETE) {
				delete_selected_expenses(*app);
				return 0;
			}
			if (wmId == ID_BTN_SPLIT) {
				const auto idxs = selected_real_indices(*app);
				if (idxs.empty()) {
					set_status(*app, L"Select a table row first.");
					return 0;
				}
				const std::size_t realIdx = idxs.front();
				const Expense orig = app->controller->items()[realIdx];
				if (orig.kind == EntryKind::Transfer) {
					set_status(*app, L"Transfers cannot be split - edit the row instead.");
					return 0;
				}
				auto parts = show_split_dialog(hWnd, orig);
				if (parts && parts->size() >= 2) {
					push_undo_snapshot(*app);
					if (app->controller->replaceAt(realIdx, std::move(*parts))) {
						app->dirty = true; app->editingIndex.reset();
						append_audit_log(app->controller->csvPath(), "SPLIT", orig.description);
						sync_month_combo(*app); rebuild_workbench(*app);
						set_status(*app, L"Transaction split into parts.");
						notify_toast(*app, L"Transaction split into parts.");
					}
				}
				return 0;
			}
			if (wmId == ID_BTN_PDF) {
				if (export_report_pdf(hWnd, *app)) {
					set_status(*app, L"PDF report exported.");
					notify_toast(*app, L"PDF report exported.");
				}
				return 0;
			}
			if (wmId == IDM_CTX_SETCAT) {
				const auto idxs = selected_real_indices(*app);
				if (idxs.empty()) return 0;
				const bool inc = app->controller->items()[idxs.front()].kind == EntryKind::Income;
				const int ci = show_category_dialog(hWnd, inc, idxs.size());
				if (ci < 0) return 0;
				push_undo_snapshot(*app);
				std::size_t changed = 0;
				for (const auto idx : idxs) {
					Expense e = app->controller->items()[idx];
					// hanya baris sejenis — transfer tidak punya kategori expense/income
					if ((inc && e.kind != EntryKind::Income) || (!inc && e.kind != EntryKind::Expense)) continue;
					if (inc) {
						e.ic = static_cast<IncomeCategory>(std::clamp(ci, 0, static_cast<int>(std::size(kIncomeCategories)) - 1));
						e.ec = ExpenseCategory::Miscellaneous;
					}
					else {
						e.ec = static_cast<ExpenseCategory>(std::clamp(ci, 0, static_cast<int>(std::size(kCategories)) - 1));
					}
					if (app->controller->updateAt(idx, std::move(e))) ++changed;
				}
				if (changed > 0) {
					app->dirty = true; app->editingIndex.reset();
					append_audit_log(app->controller->csvPath(), "SETCAT", "rows=" + std::to_string(changed));
					sync_month_combo(*app); rebuild_workbench(*app);
					wchar_t tmsg[96]{};
					swprintf_s(tmsg, changed > 1 ? L"Category updated on %zu rows." : L"Category updated.", changed);
					notify_toast(*app, tmsg);
				}
				return 0;
			}
			if (wmId == IDM_CTX_SETACC) {
				const auto idxs = selected_real_indices(*app);
				if (idxs.empty()) return 0;
				// Kumpulkan nama akun unik dari accounts.csv + field account transaksi.
				std::vector<std::wstring> names;
				auto pushName = [&](const std::string& u8) {
					std::wstring w = utf8_to_wide(u8);
					const auto b = w.find_first_not_of(L" \t");
					if (b == std::wstring::npos) return;
					w = w.substr(b, w.find_last_not_of(L" \t") - b + 1);
					if (std::find(names.begin(), names.end(), w) == names.end()) names.push_back(w);
				};
				for (const auto& a : app->accounts) pushName(a.name);
				for (const auto& e : app->controller->items()) { pushName(e.account); pushName(e.accountTo); }
				std::sort(names.begin(), names.end(),
					[](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
				auto res = show_setaccount_dialog(hWnd, names, idxs.size());
				if (!res) return 0;
				const std::string accU8 = wide_to_utf8(*res);
				push_undo_snapshot(*app);
				std::size_t changed = 0;
				for (const auto idx : idxs) {
					Expense e = app->controller->items()[idx];
					e.account = accU8;
					if (app->controller->updateAt(idx, std::move(e))) ++changed;
				}
				if (changed > 0) {
					app->dirty = true; app->editingIndex.reset();
					append_audit_log(app->controller->csvPath(), "SETACC",
						accU8 + " rows=" + std::to_string(changed));
					sync_month_combo(*app); rebuild_workbench(*app);
					set_status(*app, L"Account updated on selected rows.");
					notify_toast(*app, L"Account updated on selected rows.");
				}
				return 0;
			}
			if (wmId == IDM_CTX_EDIT) {
				const int selRow = ListView_GetNextItem(app->ui.listExpenses, -1, LVNI_SELECTED);
				if (selRow >= 0 && static_cast<std::size_t>(selRow) < app->visibleIndices.size()) {
					begin_edit_row(*app, app->visibleIndices[static_cast<std::size_t>(selRow)]);
					set_status(*app, L"Editing row - Enter/Update to save, Cancel to abort.");
				}
				return 0;
			}
			if (wmId == IDM_CTX_DUP) {
				const int selRow = ListView_GetNextItem(app->ui.listExpenses, -1, LVNI_SELECTED);
				if (selRow < 0 || static_cast<std::size_t>(selRow) >= app->visibleIndices.size()) return 0;
				const std::size_t realIdx = app->visibleIndices[static_cast<std::size_t>(selRow)];
				Expense copy = app->controller->items()[realIdx];
				push_undo_snapshot(*app);
				if (app->controller->addExpense(copy)) {
					app->dirty = true;
					append_audit_log(app->controller->csvPath(), "DUPLICATE", copy.description);
					sync_month_combo(*app); rebuild_workbench(*app);
				}
				return 0;
			}
			if (wmId == IDM_CTX_DEL) {
				delete_selected_expenses(*app);
				return 0;
			}
			if (wmId == ID_BTN_UNDO) {
				if (app->undoStack.empty()) {
					set_status(*app, L"Nothing to undo.");
					return 0;
				}
				app->redoStack.push_back(take_snapshot(*app->controller));
				auto snap = std::move(app->undoStack.back());
				app->undoStack.pop_back();
				restore_snapshot(*app->controller, snap);
				app->dirty = true; app->editingIndex.reset();
				append_audit_log(app->controller->csvPath(), "UNDO", "rows=" + std::to_string(snap.size()));
				sync_month_combo(*app); rebuild_workbench(*app);
				return 0;
			}
			if (wmId == ID_BTN_REDO) {
				if (app->redoStack.empty()) {
					set_status(*app, L"Nothing to redo.");
					return 0;
				}
				app->undoStack.push_back(take_snapshot(*app->controller));
				auto snap = std::move(app->redoStack.back());
				app->redoStack.pop_back();
				restore_snapshot(*app->controller, snap);
				app->dirty = true; app->editingIndex.reset();
				append_audit_log(app->controller->csvPath(), "REDO", "rows=" + std::to_string(snap.size()));
				sync_month_combo(*app); rebuild_workbench(*app);
				return 0;
			}
			if (wmId == ID_BTN_SAVE) {
				const auto diskMtime = read_mtime(app->controller->csvPath());
				if (app->lastCsvMtime && diskMtime && *diskMtime != *app->lastCsvMtime) {
					if (MessageBoxW(hWnd, L"expenses.csv changed outside the app. Overwrite anyway (.bak backup still created)?",
						L"Sen-Money", MB_YESNO | MB_ICONWARNING) != IDYES) {
						return 0;
					}
				}
				const bool ok = save_with_backup(*app);
				if (ok) { app->dirty = false; rebuild_workbench(*app); }
				MessageBoxW(hWnd, ok ? L"Saved (atomic + .bak) to expenses.csv" : L"Failed to save CSV",
					L"Sen-Money", ok ? (MB_OK | MB_ICONINFORMATION) : (MB_OK | MB_ICONERROR));
				if (ok) notify_toast(*app, L"Saved to expenses.csv");
				return 0;
			}
			if (wmId == ID_BTN_RESET) {
				if (MessageBoxW(hWnd,
					L"Reset ALL app data?\n\nThis clears transactions, budgets, accounts, goals and FX rates.\n"
					L"expenses.csv is backed up to .bak first. Transactions can still be restored with Ctrl+Z.",
					L"Sen-Money", MB_YESNO | MB_ICONWARNING) != IDYES) {
					return 0;
				}
				push_undo_snapshot(*app);
				app->controller->clearItems();
				constexpr std::int64_t kDefaultBudgets[7]{ 15000000, 8000000, 5000000, 10000000, 7500000, 9000000, 5000000 };
				for (int i = 0; i < 7; ++i) app->budgetsCents[i] = kDefaultBudgets[i];
				app->cashBufferCents = 250000000;
				app->simActive = false;
				app->simCutPct = 15.0;
				app->simRecurringCents = 0;
				app->accounts.clear();
				app->goals.clear();
				app->fxMicros.clear();
				std::error_code ecFx;
				std::filesystem::remove(fxrates_csv_path(app->controller->csvPath()), ecFx);
				app->editingIndex.reset();
				app->filterSel = 0;
				SendMessageW(app->ui.filter, CB_SETCURSEL, 0, 0);
				app->searchQuery.clear();
				SetWindowTextW(app->ui.search, L"");
				app->dateFrom.reset();
				app->dateTo.reset();
				SetWindowTextW(app->ui.edtFrom, L"");
				SetWindowTextW(app->ui.edtTo, L"");

				save_with_backup(*app);
				save_budgets_csv(*app);
				save_accounts_csv(*app);
				save_goals_csv(*app);
				++app->auxRevision;
				app->lastCsvMtime = read_mtime(app->controller->csvPath());
				app->dirty = false;
				sync_month_combo(*app);
				rebuild_workbench(*app);
				append_audit_log(app->controller->csvPath(), "RESET", "all data cleared");
				set_status(*app, L"All data reset - expenses.csv backed up to .bak.");
				return 0;
			}
			if (wmId == ID_BTN_RELOAD) {
				if (app->dirty && MessageBoxW(hWnd, L"Unsaved changes. Reload anyway?", L"Sen-Money", MB_YESNO | MB_ICONQUESTION) != IDYES) {
					return 0;
				}
				app->controller->loadExpenses();
				load_budgets_csv(*app);
				load_fx_rates(*app);
				load_accounts_csv(*app);
				load_goals_csv(*app);
				++app->auxRevision;
				app->lastCsvMtime = read_mtime(app->controller->csvPath());
				app->lastSavedSnapshot = take_snapshot(*app->controller);
				app->dirty = false; app->editingIndex.reset(); app->editingGoal.reset(); app->editingAccount.reset();
				app->undoStack.clear(); app->redoStack.clear();
				append_audit_log(app->controller->csvPath(), "RELOAD", "rows=" + std::to_string(app->lastSavedSnapshot.size()));
				sync_month_combo(*app); rebuild_workbench(*app);
				return 0;
			}
			if (wmId == ID_BTN_EXPORT) {
				if (export_transactions_file(hWnd, *app->controller)) {
					set_status(*app, L"Transactions exported.");
					notify_toast(*app, L"Transactions exported.");
				}
				return 0;
			}
			if (wmId == ID_BTN_IMPORT) {
				wchar_t fileBuf[MAX_PATH]{};
				OPENFILENAMEW ofn{};
				ofn.lStructSize = sizeof(ofn);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
				ofn.lpstrFile = fileBuf;
				ofn.nMaxFile = MAX_PATH;
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
				if (!GetOpenFileNameW(&ofn)) return 0;
				const int n = app->controller->importExpenses(fileBuf);
				if (n < 0) {
					MessageBoxW(hWnd, L"Failed to open CSV file.", L"Sen-Money", MB_OK | MB_ICONERROR);
				}
				else if (n == 0) {
					set_status(*app, L"Import: no valid rows found.");
				}
				else {
					app->dirty = true;
					append_audit_log(app->controller->csvPath(), "IMPORT", "rows=" + std::to_string(n));
					sync_month_combo(*app); rebuild_workbench(*app);
					wchar_t msg[96]{};
					swprintf_s(msg, L"Import done: %d rows added.", n);
					set_status(*app, msg);
					notify_toast(*app, msg);
				}
				return 0;
			}
			if (wmId == ID_BTN_SAVE_BGT) {
				const int sel = static_cast<int>(SendMessageW(app->ui.category, CB_GETCURSEL, 0, 0));
				if (sel >= 0 && sel < 7) {
					const std::wstring bW = get_window_text_w(app->ui.edtBudget);
					wchar_t* bEnd = nullptr;
					const double b = std::wcstod(bW.c_str(), &bEnd);
					if (bW.empty() || bEnd == bW.c_str() || *bEnd != L'\0' || !std::isfinite(b) || b < 0.0) {
						MessageBoxW(hWnd, L"Invalid budget (must be a number >= 0).", L"Sen-Money", MB_OK | MB_ICONWARNING);
						return 0;
					}
					app->budgetsCents[sel] = double_to_cents(b);
					save_budgets_csv(*app);
					rebuild_workbench(*app);
					set_status(*app, L"Category budgets saved to budgets.csv.");
					notify_toast(*app, L"Category budgets saved.");
				}
				return 0;
			}
			if (wmId == ID_BTN_SIM_APPLY) {
				const int sel = static_cast<int>(SendMessageW(app->ui.category, CB_GETCURSEL, 0, 0));
				if (sel >= 0 && sel < static_cast<int>(std::size(kCategories))) {
					app->simTargetCat = static_cast<ExpenseCategory>(sel);
				}
				const std::wstring cutW = get_window_text_w(app->ui.edtCutPct);
				const double cut = std::wcstod(cutW.c_str(), nullptr);
				if (!cutW.empty() && std::isfinite(cut)) {
					app->simCutPct = std::clamp(cut, -100.0, 200.0);
				}
				const std::wstring recW = get_window_text_w(app->ui.edtRecurring);
				const double rec = std::wcstod(recW.c_str(), nullptr);
				if (std::isfinite(rec)) {
					app->simRecurringCents = double_to_cents(rec);
				}
				app->simActive = !app->simActive;
				rebuild_workbench(*app);
				return 0;
			}
			if (wmId == ID_BTN_ACC_ADD) {
				const std::wstring nW = get_window_text_w(app->ui.edtAccName);
				const std::size_t fb = nW.find_first_not_of(L" \t");
				const std::wstring name = (fb == std::wstring::npos) ? L"" : nW.substr(fb, nW.find_last_not_of(L" \t") - fb + 1);
				if (name.empty()) {
					MessageBoxW(hWnd, L"Account name is empty.", L"Sen-Money", MB_OK | MB_ICONWARNING);
					return 0;
				}
				// Opening balance boleh negatif (overdraft) — parse_amount_user
				// tidak menerima tanda minus, jadi tangani manual.
				std::wstring oW = get_window_text_w(app->ui.edtAccOpen);
				const auto ot = oW.find_first_not_of(L" \t");
				if (ot != std::wstring::npos) oW = oW.substr(ot, oW.find_last_not_of(L" \t") - ot + 1);
				double ov = 0.0;
				bool oOk = false;
				if (!oW.empty() && (oW.front() == L'-' || oW.front() == L'+')) {
					const double mag = parse_amount_user(std::wstring_view(oW).substr(1)).value_or(-1.0);
					if (mag >= 0.0) { ov = (oW.front() == L'-') ? -mag : mag; oOk = true; }
				}
				else if (const auto pv = parse_amount_user(oW)) { ov = *pv; oOk = true; }
				if (!oOk || !std::isfinite(ov)) {
					MessageBoxW(hWnd, L"Invalid opening balance.", L"Sen-Money", MB_OK | MB_ICONWARNING);
					return 0;
				}
				std::wstring cW = get_window_text_w(app->ui.edtAccCcy);
				for (wchar_t& c : cW) c = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(c)));
				if (cW.empty()) cW = L"IDR";
				std::string nameU = wide_to_utf8(name);
				std::string ccyU = wide_to_utf8(cW);

				// Field "Current": saldo aktual rekening. Bila diisi, opening
				// balance dihitung mundur = current - total arus kas akun tsb
				// (dalam currency akun). Kosong = pakai field Opening langsung.
				std::wstring curW = get_window_text_w(app->ui.edtAccCur);
				const auto ct = curW.find_first_not_of(L" \t");
				std::optional<double> curVal;
				if (ct != std::wstring::npos) {
					curW = curW.substr(ct, curW.find_last_not_of(L" \t") - ct + 1);
					double cv = 0.0;
					bool cOk = false;
					if (curW.front() == L'-' || curW.front() == L'+') {
						const double mag = parse_amount_user(std::wstring_view(curW).substr(1)).value_or(-1.0);
						if (mag >= 0.0) { cv = (curW.front() == L'-') ? -mag : mag; cOk = true; }
					}
					else if (const auto pv = parse_amount_user(curW)) { cv = *pv; cOk = true; }
					if (!cOk || !std::isfinite(cv)) {
						MessageBoxW(hWnd, L"Invalid current balance.", L"Sen-Money", MB_OK | MB_ICONWARNING);
						return 0;
					}
					curVal = cv;
				}
				bool usedCurrent = false;
				auto resolveOpening = [&](const std::string& effName) -> std::int64_t {
					if (!curVal) return double_to_cents(ov);
					usedCurrent = true;
					return double_to_cents(*curVal) - account_flow_cents(*app, effName, ccyU);
				};

				// Mode edit: update akun yang sedang dimuat (rename aman).
				if (app->editingAccount && *app->editingAccount < app->accounts.size()) {
					auto& a = app->accounts[*app->editingAccount];
					// Baris nama kosong = bucket "Unassigned" — nama tidak bisa
					// diganti ("(Unassigned)" di form diabaikan).
					if (a.name.find_first_not_of(" \t") != std::string::npos) a.name = nameU;
					a.openingCents = resolveOpening(a.name);
					a.currency = ccyU;
					app->editingAccount.reset();
					save_accounts_csv(*app);
					++app->auxRevision;
					SetWindowTextW(app->ui.edtAccName, L"");
					SetWindowTextW(app->ui.edtAccCur, L"");
					rebuild_workbench(*app);
					set_status(*app, usedCurrent
						? L"Account updated (opening back-computed from current balance)."
						: L"Account updated.");
					notify_toast(*app, L"Account updated.");
					return 0;
				}
				app->editingAccount.reset();

				bool found = false;
				for (auto& a : app->accounts) {
					if (_stricmp(a.name.c_str(), nameU.c_str()) == 0) {
						a.openingCents = resolveOpening(a.name);
						a.currency = ccyU;
						found = true;
						break;
					}
				}
				if (!found) {
					// Sisipkan SEBELUM baris pseudo (nama kosong) agar invariant
					// "pseudo selalu terakhir" terjaga — index listview == app.accounts.
					const auto pseudoIt = std::find_if(app->accounts.begin(), app->accounts.end(),
						[](const Account& a) { return a.name.find_first_not_of(" \t") == std::string::npos; });
					const auto ins = pseudoIt == app->accounts.end() ? app->accounts.end() : pseudoIt;
					const auto insIdx = static_cast<std::size_t>(std::distance(app->accounts.begin(), ins));
					if (app->editingAccount && *app->editingAccount >= insIdx) ++(*app->editingAccount);
					const std::int64_t openCents = resolveOpening(nameU);
					app->accounts.insert(ins, Account{ nameU, ccyU, openCents });
				}
				save_accounts_csv(*app);
				++app->auxRevision;
				SetWindowTextW(app->ui.edtAccName, L"");
				SetWindowTextW(app->ui.edtAccCur, L"");
				rebuild_workbench(*app);
				set_status(*app, usedCurrent
					? L"Account saved (opening back-computed from current balance)."
					: L"Account saved.");
				notify_toast(*app, L"Account saved.");
				return 0;
			}
			if (wmId == ID_BTN_ACC_EDIT) {
				const int row = ListView_GetNextItem(app->ui.listAccounts, -1, LVNI_SELECTED);
				if (row < 0) {
					MessageBoxW(hWnd, L"Select an account row first.", L"Sen-Money", MB_OK | MB_ICONINFORMATION);
					return 0;
				}
				std::size_t idx = static_cast<std::size_t>(row);
				// Baris "Unassigned" terakhir: kalau config-nya belum ada
				// (belum ada akun bernama kosong), buat dulu agar bisa diedit.
				if (idx >= app->accounts.size()) {
					app->accounts.push_back(Account{});
					save_accounts_csv(*app);
					++app->auxRevision;
				}
				load_account_into_form(*app, idx);
				return 0;
			}
			if (wmId == ID_BTN_ACC_DEL) {
				const int row = ListView_GetNextItem(app->ui.listAccounts, -1, LVNI_SELECTED);
				if (row < 0 || row >= static_cast<int>(app->accounts.size())
					|| app->accounts[static_cast<std::size_t>(row)].name.find_first_not_of(" \t") == std::string::npos) {
					MessageBoxW(hWnd, L"Select a real account row first ('Unassigned' cannot be deleted).", L"Sen-Money", MB_OK | MB_ICONINFORMATION);
					return 0;
				}
				app->accounts.erase(app->accounts.begin() + row);
				// Jaga index editingAccount tetap menunjuk akun yang sama.
				if (app->editingAccount) {
					if (*app->editingAccount == static_cast<std::size_t>(row)) app->editingAccount.reset();
					else if (*app->editingAccount > static_cast<std::size_t>(row)) --(*app->editingAccount);
				}
				save_accounts_csv(*app);
				++app->auxRevision;
				rebuild_workbench(*app);
				return 0;
			}
			if (wmId == ID_BTN_GOAL_ADD) {
				const std::wstring nW = get_window_text_w(app->ui.edtGoalName);
				const std::size_t fb = nW.find_first_not_of(L" \t");
				const std::wstring name = (fb == std::wstring::npos) ? L"" : nW.substr(fb, nW.find_last_not_of(L" \t") - fb + 1);
				if (name.empty()) {
					MessageBoxW(hWnd, L"Goal name is empty.", L"Sen-Money", MB_OK | MB_ICONWARNING);
					return 0;
				}
				const auto tv = parse_amount_user(get_window_text_w(app->ui.edtGoalTarget));
				if (!tv || *tv <= 0.0) {
					MessageBoxW(hWnd, L"Target must be a number > 0 (IDR).", L"Sen-Money", MB_OK | MB_ICONWARNING);
					return 0;
				}
				const std::wstring sW = get_window_text_w(app->ui.edtGoalSaved);
				double sv = 0.0;
				if (!sW.empty()) {
					const auto pv = parse_amount_user(sW);
					if (!pv || *pv < 0.0) {
						MessageBoxW(hWnd, L"Invalid saved amount.", L"Sen-Money", MB_OK | MB_ICONWARNING);
						return 0;
					}
					sv = *pv;
				}
				const auto dl = parse_date_w(get_window_text_w(app->ui.edtGoalDeadline));
				// Save/mo opsional: kosong/0 = auto (rata-rata net bulanan).
				std::int64_t saveMoCents = 0;
				const std::wstring smoW = get_window_text_w(app->ui.edtGoalSaveMo);
				if (!smoW.empty()) {
					const auto mv = parse_amount_user(smoW);
					if (!mv || *mv < 0.0) {
						MessageBoxW(hWnd, L"Invalid Save/mo amount (IDR/month, 0 or empty = auto).", L"Sen-Money", MB_OK | MB_ICONWARNING);
						return 0;
					}
					saveMoCents = double_to_cents(*mv);
				}
				std::string nameU = wide_to_utf8(name);

				// Mode edit: update goal yang sedang dimuat di form (rename aman).
				if (app->editingGoal && *app->editingGoal < app->goals.size()) {
					auto& g = app->goals[*app->editingGoal];
					g.name = nameU;
					g.targetCents = double_to_cents(*tv);
					g.savedCents = double_to_cents(sv);
					g.deadline = dl.value_or(std::chrono::year_month_day{});
					g.monthlySaveCents = saveMoCents;
					app->editingGoal.reset();
					save_goals_csv(*app);
					++app->auxRevision;
					SetWindowTextW(app->ui.edtGoalName, L"");
					SetWindowTextW(app->ui.edtGoalSaveMo, L"");
					rebuild_workbench(*app);
					set_status(*app, L"Goal updated.");
					notify_toast(*app, L"Goal updated.");
					return 0;
				}
				app->editingGoal.reset();

				bool found = false;
				for (auto& g : app->goals) {
					if (_stricmp(g.name.c_str(), nameU.c_str()) == 0) {
						g.targetCents = double_to_cents(*tv);
						g.savedCents = double_to_cents(sv);
						g.deadline = dl.value_or(std::chrono::year_month_day{});
						g.monthlySaveCents = saveMoCents;
						found = true;
						break;
					}
				}
				if (!found) {
					SavingsGoal g{};
					g.name = nameU;
					g.targetCents = double_to_cents(*tv);
					g.savedCents = double_to_cents(sv);
					g.monthlySaveCents = saveMoCents;
					if (dl) g.deadline = *dl;
					app->goals.push_back(std::move(g));
				}
				save_goals_csv(*app);
				++app->auxRevision;
				SetWindowTextW(app->ui.edtGoalName, L"");
				SetWindowTextW(app->ui.edtGoalSaveMo, L"");
				rebuild_workbench(*app);
				notify_toast(*app, L"Goal saved.");
				return 0;
			}
			if (wmId == ID_BTN_GOAL_EDIT) {
				const int row = ListView_GetNextItem(app->ui.listGoals, -1, LVNI_SELECTED);
				if (row < 0 || row >= static_cast<int>(app->goals.size())) {
					MessageBoxW(hWnd, L"Select a goal row first.", L"Sen-Money", MB_OK | MB_ICONINFORMATION);
					return 0;
				}
				load_goal_into_form(*app, static_cast<std::size_t>(row));
				return 0;
			}
			if (wmId == ID_BTN_GOAL_DEL) {
				const int row = ListView_GetNextItem(app->ui.listGoals, -1, LVNI_SELECTED);
				if (row < 0 || row >= static_cast<int>(app->goals.size())) {
					MessageBoxW(hWnd, L"Select a goal row first.", L"Sen-Money", MB_OK | MB_ICONINFORMATION);
					return 0;
				}
				app->goals.erase(app->goals.begin() + row);
				// Jaga index editingGoal tetap menunjuk goal yang sama.
				if (app->editingGoal) {
					if (*app->editingGoal == static_cast<std::size_t>(row)) app->editingGoal.reset();
					else if (*app->editingGoal > static_cast<std::size_t>(row)) --(*app->editingGoal);
				}
				save_goals_csv(*app);
				++app->auxRevision;
				rebuild_workbench(*app);
				return 0;
			}
		}

		switch (wmId) {
		case IDM_ABOUT: DialogBoxW(hInst, MAKEINTRESOURCEW(IDD_ABOUTBOX), hWnd, About); break;
		case IDM_EXIT:  SendMessageW(hWnd, WM_CLOSE, 0, 0); break;
		default:        return DefWindowProcW(hWnd, message, wParam, lParam);
		}
		break;
	}
	case WM_CLOSE: {
		auto* app = get_runtime(hWnd);
		if (app && app->dirty) {
			const int res = MessageBoxW(hWnd, L"Save changes to expenses.csv before exiting?", L"Sen-Money", MB_YESNOCANCEL | MB_ICONWARNING);
			if (res == IDCANCEL) return 0;
			if (res == IDYES && app->controller) save_with_backup(*app);
		}
		DestroyWindow(hWnd);
		return 0;
	}
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	default:
		return DefWindowProcW(hWnd, message, wParam, lParam);
	}
	return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	switch (message) {
	case WM_INITDIALOG: return TRUE;
	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
			EndDialog(hDlg, LOWORD(wParam));
			return TRUE;
		}
		break;
	}
	return FALSE;
}