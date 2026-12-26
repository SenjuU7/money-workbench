
<img width="2688" height="1512" alt="Gemini_Generated_Image_b8925ec1cfc9d95f" src="https://github.com/user-attachments/assets/10160d51-19bb-4c43-bcea-4fabb1c37062" />


# Sen-Money

Personal Expense & Income Analytics Workbench — Win32/GDI desktop app dengan C++20 Modules.

## Features

- **Ledger**: expense + income tracking (kind, category, amount, currency, account, description, date)
- **Analytics engine** (C++20 modules):
  - Category metrics, Pareto 80/20, distribution stats
  - Outlier detection (Z-Score / IQR Fence / Modified Z) + decomposition (recurring vs true anomaly)
  - Recurring expense detection + next-due projection, duplicate detection (near O(n log n))
  - Split transaction (≤4 parts, total-preserving) & multi-select ledger (bulk delete / set category)
  - PDF report export (KPI, scope, categories, monthly totals, net worth & goals)
  - EMA trend, rolling drift / regime-shift detection, weekday-vs-weekend effect (Welch t-test p-value)
  - Burn rate, budget pacing (SPI), monthly comparison (MoM)
  - Monte Carlo runway (block bootstrap, regime-stress aware)
  - VaR95/VaR99 historical + Cornish-Fisher adjusted, CVaR, HHI concentration
  - Holt linear forecast 30-day dengan interval kepercayaan 80%/95%
  - Seasonal indices (day-of-week & day-of-month), bootstrap confidence intervals
- **What-if simulator**: skenario pemangkasan kategori + recurring tambahan
- **Net worth**: `accounts.csv` + chart ekuitas harian (IDR), saldo per akun, bucket Unassigned
- **Goals tracker**: `goals.csv` + proyeksi tanggal tercapai dari rata-rata net savings, status on-track vs deadline
- **Cash-flow forecast**: proyeksi income/expense/net per bulan 6 bulan ke depan (Holt + CI 80%)
- **Custom date range**: filter From/To YYYY-MM-DD global (berlaku ke semua tab & KPI)
- **Multi-currency**: `fxrates.csv` untuk konversi ke IDR pada semua agregasi
- **Import/Export**: CSV fleksibel (header-name mapping) + JSON export
- **Data safety**: atomic save (.tmp → rename), `.bak` backup, audit log, conflict detection, undo/redo (30 levels)

## Data files (%APPDATA%/Sen-Money/)

| File | Isi |
|---|---|
| `expenses.csv` | `date,kind,category,amount,currency,account,description` |
| `budgets.csv` | `category,monthly_budget` per kategori expense |
| `fxrates.csv` | `code,microsPerIdr` — mis. `USD,16200000000` |
| `accounts.csv` | `name,currency,opening_balance` — saldo awal per rekening (dalam currency akun) |
| `goals.csv` | `name,target,saved,deadline` — target tabungan (deadline `YYYY-MM-DD` atau kosong) |
| `audit.log` | jejak SAVE/ADD/UPDATE/DELETE/IMPORT/dll |

Format lama (4 kolom `date,category,amount,description`) tetap terbaca sebagai expense IDR.

Catatan:
- **Net worth** = Σ opening balance (dikonversi IDR) + kumulatif (income − expense) per akun. Matching `account` di transaksi vs `name` di accounts.csv case-insensitive; transaksi tanpa akun cocok masuk bucket **Unassigned**. Opening diasumsikan saldo sebelum transaksi pertama.
- **Cash-flow forecast & Goals** memakai *all-items* scope (tidak terpengaruh filter aktif) dalam IDR — untuk horizon planning yang stabil.
- **Date range** From/To berlaku untuk income & expense; field kosong/invalid = tanpa batas.

Contoh `fxrates.csv`:
```
code,microsPerIdr
USD,16200000000
SGD,12100000000
```

## Build

Visual Studio 2022/18+ (MSVC, C++20 modules):

```
MSBuild Sen-Money.slnx -p:Configuration=Debug -p:Platform=x64
```

Output: `x64/Debug/Sen-Money.exe`

## Shortcuts

- `Ctrl+S` save, `Ctrl+Z`/`Ctrl+Y` undo/redo, `Ctrl+N` add entry
- `Enter` in any form field = add/update, `Del` = delete selected
- **Amount** accepts `25000`, `25,000`, `25,000.50`, `25.000,50` — plain digits auto-group with thousand separators while typing
- **Description** & **Account** have autocomplete from transaction history (dropdown, free typing allowed)
- Form validation shows inline in the status bar (focus jumps to the bad field), no popups
- Double-click baris ledger / right-click → context menu (Edit, Duplicate, Delete, Set Category…)
- **Split** button splits the selected transaction into up to 4 category/amount parts (undoable)
- Ledger supports multi-select (Ctrl/Shift+click): Delete removes all selected, Set Category applies to all same-kind rows
- Klik baris chart kategori untuk filter
- Field **From**/**To** di bar filter untuk rentang tanggal custom (YYYY-MM-DD)
- Tab **Net Worth**: bottom form to add/update/delete accounts; **Planning**: form to add/update/delete goals

## Project layout

```
Sen-Money/
  Sen-Money.cpp      Win32 UI, GDI owner-draw charts, message loop
  expense.ixx        Expense model (kind, category, currency, account)
  appController.*    CSV persistence, import/export, revision counter
  analytic.*         statistik deskriptif, EMA, outlier, drift, dow
  risk_guard.*       recurring, duplicates, runway, MC, tail risk, tags
  forecast.*         Holt forecast, block-bootstrap MC, VaR-CF, seasonal, bootstrap CI, cash-flow bulanan
  planning.*         net worth series, saldo akun, evaluasi goal
  audit_ops.*        snapshot orkestrasi, diff, audit log, self-check
```
