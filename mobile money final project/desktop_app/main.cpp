#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <sqlite3.h>
#include <filesystem>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <cwchar>

#pragma comment(lib, "comctl32.lib")

namespace {
constexpr wchar_t CLASS_NAME[] = L"MobileMoneyDesktopWindow";
constexpr COLORREF NAVY = RGB(7, 26, 54);
constexpr COLORREF PANEL = RGB(16, 47, 92);
constexpr COLORREF BLUE = RGB(45, 132, 224);
constexpr COLORREF WHITE = RGB(244, 248, 255);
constexpr COLORREF MUTED = RGB(176, 195, 220);
constexpr int ID_LOGIN = 100, ID_REGISTER_CUSTOMER = 101, ID_REGISTER_ACCOUNT = 102;
constexpr int ID_BACK = 110, ID_SAVE = 111, ID_GO = 112, ID_DEPOSIT = 120, ID_WITHDRAW = 121;
constexpr int ID_TRANSFER = 122, ID_MERCHANT = 123, ID_HISTORY = 124, ID_LOGOUT = 125;
constexpr int ID_TOGGLE_BALANCE = 126;
constexpr int FIELD1 = 201, FIELD2 = 202, FIELD3 = 203, FIELD4 = 204, FIELD5 = 205;

HINSTANCE g_instance{};
HWND g_window{};
HFONT g_font{}, g_titleFont{};
sqlite3* g_db{};
std::vector<HWND> g_controls;
std::vector<HWND> g_fields;
std::string g_contact;
bool g_balanceVisible = true;
long long g_balance = 0;
std::wstring g_screen;
std::chrono::steady_clock::time_point g_loginStart{};
HWND g_sessionLabel{};

std::string utf8(const std::wstring& value) {
    if (value.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(size > 0 ? size : 0, '\0');
    if (size > 0) WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, result.data(), size, nullptr, nullptr);
    if (!result.empty()) result.pop_back();
    return result;
}
std::wstring wide(const unsigned char* value) {
    if (!value) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(value), -1, nullptr, 0);
    std::wstring result(size > 0 ? size : 0, L'\0');
    if (size > 0) MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(value), -1, result.data(), size);
    if (!result.empty()) result.pop_back();
    return result;
}
std::wstring getText(HWND control) {
    int length = GetWindowTextLengthW(control);
    std::wstring result(length + 1, L'\0');
    GetWindowTextW(control, result.data(), length + 1);
    result.resize(length);
    return result;
}
std::wstring formatMoney(long long amount) {
    std::wstring digits = std::to_wstring(amount);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) digits.insert(i, L",");
    return L"UGX " + digits;
}
std::string nowText() {
    auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
    localtime_s(&local, &now);
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}
void message(const std::wstring& text, const std::wstring& title = L"Mobile Money") {
    MessageBoxW(g_window, text.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
}
bool sql(const char* statement) {
    char* error = nullptr;
    int code = sqlite3_exec(g_db, statement, nullptr, nullptr, &error);
    if (code != SQLITE_OK) {
        std::wstring details = L"Database error: ";
        if (error) details += wide(reinterpret_cast<unsigned char*>(error));
        message(details, L"Database error");
        sqlite3_free(error);
        return false;
    }
    return true;
}
struct Statement {
    sqlite3_stmt* value{};
    explicit Statement(const char* query) { sqlite3_prepare_v2(g_db, query, -1, &value, nullptr); }
    ~Statement() { if (value) sqlite3_finalize(value); }
    bool valid() const { return value != nullptr; }
    void text(int index, const std::string& data) { sqlite3_bind_text(value, index, data.c_str(), -1, SQLITE_TRANSIENT); }
    void integer(int index, long long data) { sqlite3_bind_text(value, index, std::to_string(data).c_str(), -1, SQLITE_TRANSIENT); }
    bool step() { return sqlite3_step(value) == SQLITE_DONE; }
    void reset() { if (value) sqlite3_reset(value); }
};
long long readInt(sqlite3_stmt* statement, int column) {
    const unsigned char* value = sqlite3_column_text(statement, column);
    try { return value ? std::stoll(reinterpret_cast<const char*>(value)) : 0; }
    catch (...) { return 0; }
}
std::string nextKey(const char* table, const char* prefix) {
    std::string query = "SELECT COUNT(*) FROM \"" + std::string(table) + "\"";
    Statement statement(query.c_str());
    long long count = 0;
    if (statement.valid() && sqlite3_step(statement.value) == SQLITE_ROW) count = sqlite3_column_int64(statement.value, 0);
    std::ostringstream key;
    key << prefix << ' ' << std::setw(3) << std::setfill('0') << count + 1 << ' ';
    return key.str();
}
bool openDatabase() {
    wchar_t module[MAX_PATH]{};
    GetModuleFileNameW(nullptr, module, MAX_PATH);
    auto folder = std::filesystem::path(module).parent_path();
    std::filesystem::path database = folder / L"mobile_money.db";
    bool found = false;
    for (auto directory = folder; !directory.empty(); directory = directory.parent_path()) {
        auto candidate = directory / L"mobile_money.db";
        if (std::filesystem::exists(candidate)) { database = candidate; found = true; break; }
        if (directory == directory.parent_path()) break;
    }
    if (!found) database = std::filesystem::current_path() / L"mobile_money.db";
    if (sqlite3_open16(database.c_str(), &g_db) != SQLITE_OK) return false;
    sqlite3_busy_timeout(g_db, 30000);
    return sql("CREATE TABLE IF NOT EXISTS customers(record_key TEXT PRIMARY KEY, first_name TEXT, last_name TEXT, date_of_birth TEXT, gender TEXT, address TEXT);"
               "CREATE TABLE IF NOT EXISTS accounts(record_key TEXT PRIMARY KEY, contact TEXT, customer TEXT, pin TEXT, account_balance TEXT);"
               "CREATE TABLE IF NOT EXISTS deposits(record_key TEXT PRIMARY KEY, contact TEXT, deposit_amount TEXT, time TEXT);"
               "CREATE TABLE IF NOT EXISTS withdrawals(record_key TEXT PRIMARY KEY, contact TEXT, withdraw_amount TEXT, time TEXT);"
               "CREATE TABLE IF NOT EXISTS money_transfers(record_key TEXT PRIMARY KEY, send_amount TEXT, receiver TEXT, sender TEXT, time TEXT);"
               "CREATE TABLE IF NOT EXISTS merchant_payments(record_key TEXT PRIMARY KEY, type TEXT, contact TEXT, merchant_code TEXT, amount TEXT, time TEXT);");
}
void clearControls() {
    for (HWND control : g_controls) if (IsWindow(control)) DestroyWindow(control);
    g_controls.clear();
    g_fields.clear();
}
HWND addControl(const wchar_t* className, const std::wstring& text, DWORD style, int x, int y, int w, int h, int id = 0) {
    HWND control = CreateWindowExW(0, className, text.c_str(), WS_CHILD | WS_VISIBLE | style,
        x, y, w, h, g_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_instance, nullptr);
    if (control) {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
        g_controls.push_back(control);
    }
    return control;
}
void label(const std::wstring& text, int x, int y, int w = 600, int h = 26, bool title = false) {
    HWND control = addControl(L"STATIC", text, SS_LEFT, x, y, w, h);
    if (control && title) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);
}
void button(const std::wstring& text, int id, int x, int y, int w = 240, int h = 44) {
    addControl(L"BUTTON", text, BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, x, y, w, h, id);
}
HWND input(const std::wstring& placeholder, int id, int x, int y, int w = 420, bool password = false) {
    DWORD style = WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP;
    if (password) style |= ES_PASSWORD;
    HWND control = addControl(L"EDIT", L"", style, x, y, w, 36, id);
    if (control) {
        SendMessageW(control, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(placeholder.c_str()));
        g_fields.push_back(control);
    }
    return control;
}
std::wstring field(int id) { return getText(GetDlgItem(g_window, id)); }
void header(const std::wstring& title, const std::wstring& subtitle = L"") {
    label(L"MOBILE MONEY", 54, 32, 250, 22);
    label(title, 54, 62, 760, 50, true);
    if (!subtitle.empty()) label(subtitle, 54, 114, 760, 28);
}
void showHome();
void showLogin();
void showCustomerForm();
void showAccountForm();
void showDashboard();
void showTransaction(const std::wstring& kind);
void showHistory();
void showPage(const std::wstring& name) { KillTimer(g_window, 2); clearControls(); g_sessionLabel = nullptr; g_screen = name; }

void showHome() {
    showPage(L"home");
    header(L"Mobile money, made easy.", L"Manage your money with a secure local account.");
    label(L"Create a customer profile and account, or sign in to continue.", 54, 170, 700, 32);
    button(L"Log in", ID_LOGIN, 54, 240, 260);
    button(L"Register customer", ID_REGISTER_CUSTOMER, 54, 300, 260);
    button(L"Register account", ID_REGISTER_ACCOUNT, 54, 360, 260);
}
void showLogin() {
    showPage(L"login"); header(L"Welcome back", L"Sign in with your account contact and PIN.");
    label(L"Contact", 54, 180); input(L"Enter account contact", FIELD1, 54, 208);
    label(L"PIN", 54, 260); input(L"Enter PIN", FIELD2, 54, 288, 420, true);
    button(L"Log in", ID_GO, 54, 350); button(L"Back", ID_BACK, 314, 350, 160);
}
void showCustomerForm() {
    showPage(L"customer-form"); header(L"Register customer", L"Enter the customer's details.");
    const std::vector<std::pair<std::wstring, int>> fields{{L"First name", FIELD1},{L"Last name", FIELD2},{L"Date of birth (YYYY-MM-DD)", FIELD3},{L"Gender", FIELD4},{L"Address", FIELD5}};
    int y = 165;
    for (const auto& item : fields) { label(item.first, 54, y); input(item.first, item.second, 54, y + 26); y += 75; }
    button(L"Save customer", ID_SAVE, 54, y + 5); button(L"Back", ID_BACK, 314, y + 5, 160);
}
void showAccountForm() {
    showPage(L"account-form"); header(L"Register account", L"Use the same name as your customer profile.");
    label(L"First name", 54, 180); input(L"First name", FIELD1, 54, 208);
    label(L"Last name", 54, 260); input(L"Last name", FIELD2, 54, 288);
    label(L"Contact", 54, 340); input(L"Phone or account contact", FIELD3, 54, 368);
    label(L"Create PIN", 54, 420); input(L"Create a PIN", FIELD4, 54, 448, 420, true);
    button(L"Create account", ID_SAVE, 54, 510); button(L"Back", ID_BACK, 314, 510, 160);
}
void showDashboard() {
    showPage(L"dashboard");
    Statement query("SELECT customer, account_balance FROM accounts WHERE contact = ?");
    if (!query.valid()) { showHome(); return; }
    query.text(1, g_contact);
    if (sqlite3_step(query.value) != SQLITE_ROW) { g_contact.clear(); showHome(); return; }
    std::wstring name = wide(sqlite3_column_text(query.value, 0));
    g_balance = readInt(query.value, 1);
    header(L"Welcome, " + name, L"Account contact: " + wide(reinterpret_cast<const unsigned char*>(g_contact.c_str())));
    g_sessionLabel = addControl(L"STATIC", L"Session time: 00:00:00", SS_LEFT, 54, 142, 320, 24);
    label(L"AVAILABLE BALANCE", 54, 180, 300, 25);
    label(g_balanceVisible ? formatMoney(g_balance) : L"UGX  ******", 54, 210, 600, 58, true);
    button(g_balanceVisible ? L"Hide balance" : L"Show balance", ID_TOGGLE_BALANCE, 650, 212, 170, 42);
    label(L"ACCOUNT SERVICES", 54, 305, 300, 25);
    button(L"Transfer money", ID_TRANSFER, 54, 345, 240);
    button(L"Deposit", ID_DEPOSIT, 314, 345, 240);
    button(L"Withdraw", ID_WITHDRAW, 574, 345, 240);
    button(L"Merchant payment", ID_MERCHANT, 54, 410, 240);
    button(L"Payment history", ID_HISTORY, 314, 410, 240);
    button(L"Log out", ID_LOGOUT, 574, 410, 240);
    SetTimer(g_window, 2, 120, nullptr);
}
void showTransaction(const std::wstring& kind) {
    showPage(kind);
    std::wstring title = kind == L"deposit" ? L"Deposit" : kind == L"withdraw" ? L"Withdraw" : kind == L"transfer" ? L"Transfer money" : L"Merchant payment";
    header(title, L"Enter transaction details to continue.");
    label(L"Amount (UGX)", 54, 180); input(L"Amount", FIELD1, 54, 208);
    if (kind == L"transfer") { label(L"Receiver contact", 54, 260); input(L"Contact to receive funds", FIELD2, 54, 288); label(L"PIN",54,340); input(L"Verify your PIN", FIELD3, 54, 368, 420, true); button(L"Send money", ID_SAVE, 54, 430); }
    else if (kind == L"merchant") { label(L"Merchant code",54,260); input(L"Merchant code",FIELD2,54,288); label(L"PIN",54,340); input(L"Verify your PIN",FIELD3,54,368,420,true); button(L"Pay merchant",ID_SAVE,54,430); }
    else if (kind == L"withdraw") { label(L"PIN",54,260); input(L"Verify your PIN",FIELD2,54,288,420,true); button(L"Withdraw",ID_SAVE,54,350); }
    else button(L"Deposit", ID_SAVE, 54, 280);
    button(L"Back to dashboard", ID_BACK, 314, kind == L"deposit" ? 280 : 430, 220);
}
void showHistory() {
    showPage(L"history"); header(L"Payment history", L"Recent deposits, withdrawals, transfers and merchant payments.");
    HWND list = addControl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER, 54, 165, 820, 420);
    std::wostringstream out;
    out << L"TYPE                         AMOUNT (UGX)             DETAILS / TIME\r\n";
    out << L"--------------------------------------------------------------------------\r\n";
    const char* historyQuery =
        "SELECT kind, amount, details, time FROM ("
        "SELECT 'Deposit' AS kind, deposit_amount AS amount, '' AS details, time FROM deposits WHERE contact=? UNION ALL "
        "SELECT 'Withdrawal', withdraw_amount, '', time FROM withdrawals WHERE contact=? UNION ALL "
        "SELECT 'Transfer', send_amount, receiver, time FROM money_transfers WHERE sender=? UNION ALL "
        "SELECT 'Merchant payment', amount, merchant_code, time FROM merchant_payments WHERE contact=?"
        ") ORDER BY time DESC";
    std::vector<std::wstring> rows;
    Statement history(historyQuery);
    if (history.valid()) {
        for (int index=1; index<=4; ++index) history.text(index,g_contact);
        while (sqlite3_step(history.value) == SQLITE_ROW) {
            std::wstring type = wide(sqlite3_column_text(history.value, 0));
            std::wstring amount = wide(sqlite3_column_text(history.value, 1));
            std::wstring details = wide(sqlite3_column_text(history.value, 2));
            std::wstring time = wide(sqlite3_column_text(history.value, 3));
            rows.push_back(type + L"     UGX " + amount + (details.empty() ? L"" : L"     " + details) + L"     " + time);
        }
    }
    if (rows.empty()) out << L"No transactions yet.\r\n";
    else for (const auto& row : rows) out << row << L"\r\n";
    SetWindowTextW(list, out.str().c_str());
    button(L"Back to dashboard", ID_BACK, 54, 610, 240);
}
void saveCustomer() {
    auto first = utf8(field(FIELD1)), last = utf8(field(FIELD2)), dob = utf8(field(FIELD3)), gender = utf8(field(FIELD4)), address = utf8(field(FIELD5));
    if (first.empty() || last.empty() || dob.empty() || gender.empty() || address.empty()) { message(L"Complete all customer fields."); return; }
    Statement statement("INSERT INTO customers(record_key,first_name,last_name,date_of_birth,gender,address) VALUES(?,?,?,?,?,?)");
    if (!statement.valid()) { message(L"Could not prepare customer registration."); return; }
    statement.text(1,nextKey("customers","Customer_")); statement.text(2,first); statement.text(3,last); statement.text(4,dob); statement.text(5,gender); statement.text(6,address);
    if (statement.step()) { message(L"Customer registered. You can now create an account."); showHome(); }
}
void saveAccount() {
    auto first = utf8(field(FIELD1)), last = utf8(field(FIELD2)), contact = utf8(field(FIELD3)), pin = utf8(field(FIELD4));
    if (first.empty() || last.empty() || contact.empty() || pin.empty()) { message(L"Complete all account fields."); return; }
    Statement customer("SELECT 1 FROM customers WHERE lower(first_name)=lower(?) AND lower(last_name)=lower(?) LIMIT 1");
    customer.text(1,first); customer.text(2,last);
    bool customerExists = sqlite3_step(customer.value) == SQLITE_ROW; customer.reset();
    if (!customerExists) { message(L"Register as a customer first."); return; }
    Statement duplicate("SELECT 1 FROM accounts WHERE contact=? LIMIT 1"); duplicate.text(1,contact);
    bool alreadyExists = sqlite3_step(duplicate.value) == SQLITE_ROW; duplicate.reset();
    if (alreadyExists) { message(L"That contact already has an account."); return; }
    Statement insert("INSERT INTO accounts(record_key,contact,customer,pin,account_balance) VALUES(?,?,?,?,?)");
    insert.text(1,nextKey("accounts","Customer_")); insert.text(2,contact); insert.text(3,last); insert.text(4,pin); insert.integer(5,0);
    if (insert.step()) { message(L"Account created. You can now log in."); showHome(); }
}
void login() {
    auto contact = utf8(field(FIELD1)), pin = utf8(field(FIELD2));
    Statement statement("SELECT contact FROM accounts WHERE contact=? AND pin=? LIMIT 1"); statement.text(1,contact); statement.text(2,pin);
    if (sqlite3_step(statement.value) == SQLITE_ROW) { g_contact = contact; g_balanceVisible = true; g_loginStart = std::chrono::steady_clock::now(); SetTimer(g_window, 1, 1000, nullptr); message(L"Login successful."); showDashboard(); }
    else message(L"Contact or PIN is incorrect.");
}
void processTransaction() {
    long long amount{};
    try { amount = std::stoll(field(FIELD1)); } catch (...) { amount = 0; }
    if (amount <= 0) { message(L"Enter an amount greater than zero."); return; }
    std::string time = nowText();
    if (g_screen == L"deposit") {
        if (!sql("BEGIN IMMEDIATE")) return;
        Statement update("UPDATE accounts SET account_balance = CAST(account_balance AS INTEGER) + ? WHERE contact=?"); update.integer(1,amount); update.text(2,g_contact);
        Statement record("INSERT INTO deposits(record_key,contact,deposit_amount,time) VALUES(?,?,?,?)"); record.text(1,nextKey("deposits","Deposit_")); record.text(2,g_contact); record.integer(3,amount); record.text(4,time);
        if (update.step() && record.step()) { sql("COMMIT"); message(L"Deposit successful."); showDashboard(); } else sql("ROLLBACK");
        return;
    }
    if (g_screen == L"withdraw") {
        auto pin = utf8(field(FIELD2));
        Statement account("SELECT pin, CAST(account_balance AS INTEGER) FROM accounts WHERE contact=?"); account.text(1,g_contact);
        if (sqlite3_step(account.value) != SQLITE_ROW) return;
        std::string savedPin = reinterpret_cast<const char*>(sqlite3_column_text(account.value,0)); long long balance = sqlite3_column_int64(account.value,1);
        account.reset();
        if (pin != savedPin) { message(L"PIN does not match."); return; }
        if (amount > balance) { message(L"Insufficient balance."); return; }
        if (!sql("BEGIN IMMEDIATE")) return;
        Statement update("UPDATE accounts SET account_balance = CAST(account_balance AS INTEGER) - ? WHERE contact=?"); update.integer(1,amount); update.text(2,g_contact);
        Statement record("INSERT INTO withdrawals(record_key,contact,withdraw_amount,time) VALUES(?,?,?,?)"); record.text(1,nextKey("withdrawals","Withdraw_")); record.text(2,g_contact); record.integer(3,amount); record.text(4,time);
        if (update.step() && record.step()) { sql("COMMIT"); message(L"Withdrawal successful."); showDashboard(); } else sql("ROLLBACK");
        return;
    }
    if (g_screen == L"transfer") {
        auto receiver = utf8(field(FIELD2)), pin = utf8(field(FIELD3));
        if (receiver == g_contact) { message(L"You cannot send money to yourself."); return; }
        Statement sender("SELECT pin, CAST(account_balance AS INTEGER) FROM accounts WHERE contact=?"); sender.text(1,g_contact);
        if (sqlite3_step(sender.value) != SQLITE_ROW) return;
        std::string savedPin = reinterpret_cast<const char*>(sqlite3_column_text(sender.value,0)); long long balance = sqlite3_column_int64(sender.value,1);
        sender.reset();
        if (pin != savedPin) { message(L"PIN does not match."); return; }
        Statement recipient("SELECT 1 FROM accounts WHERE contact=?"); recipient.text(1,receiver);
        bool recipientExists = sqlite3_step(recipient.value) == SQLITE_ROW; recipient.reset();
        if (!recipientExists) { message(L"Recipient contact does not exist."); return; }
        if (amount > balance) { message(L"Insufficient balance."); return; }
        if (!sql("BEGIN IMMEDIATE")) return;
        Statement debit("UPDATE accounts SET account_balance=CAST(account_balance AS INTEGER)-? WHERE contact=?"); debit.integer(1,amount); debit.text(2,g_contact);
        Statement credit("UPDATE accounts SET account_balance=CAST(account_balance AS INTEGER)+? WHERE contact=?"); credit.integer(1,amount); credit.text(2,receiver);
        Statement record("INSERT INTO money_transfers(record_key,send_amount,receiver,sender,time) VALUES(?,?,?,?,?)"); record.text(1,nextKey("money_transfers","Money_transfer_")); record.integer(2,amount); record.text(3,receiver); record.text(4,g_contact); record.text(5,time);
        if (debit.step() && credit.step() && record.step()) { sql("COMMIT"); message(L"Transfer successful."); showDashboard(); } else sql("ROLLBACK");
        return;
    }
    if (g_screen == L"merchant") {
        auto code = utf8(field(FIELD2)), pin = utf8(field(FIELD3));
        Statement account("SELECT pin, CAST(account_balance AS INTEGER) FROM accounts WHERE contact=?"); account.text(1,g_contact);
        if (sqlite3_step(account.value) != SQLITE_ROW) return;
        std::string savedPin = reinterpret_cast<const char*>(sqlite3_column_text(account.value,0)); long long balance = sqlite3_column_int64(account.value,1);
        account.reset();
        if (pin != savedPin) { message(L"PIN does not match."); return; }
        if (code.empty()) { message(L"Enter a merchant code."); return; }
        if (amount > balance) { message(L"Insufficient balance."); return; }
        if (!sql("BEGIN IMMEDIATE")) return;
        Statement debit("UPDATE accounts SET account_balance=CAST(account_balance AS INTEGER)-? WHERE contact=?"); debit.integer(1,amount); debit.text(2,g_contact);
        Statement record("INSERT INTO merchant_payments(record_key,type,contact,merchant_code,amount,time) VALUES(?,?,?,?,?,?)"); record.text(1,nextKey("merchant_payments","Merchant_payment_")); record.text(2,"merchant"); record.text(3,g_contact); record.text(4,code); record.integer(5,amount); record.text(6,time);
        if (debit.step() && record.step()) { sql("COMMIT"); message(L"Merchant payment successful."); showDashboard(); } else sql("ROLLBACK");
    }
}
LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_GETMINMAXINFO: {
        auto limits=reinterpret_cast<MINMAXINFO*>(lParam);
        limits->ptMinTrackSize.x=900;
        limits->ptMinTrackSize.y=700;
        return 0;
    }
    case WM_CREATE:
        g_window = hwnd;
        g_font = CreateFontW(18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        g_titleFont = CreateFontW(30,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        showHome(); return 0;
    case WM_ERASEBKGND: {
        RECT rc; GetClientRect(hwnd,&rc); HBRUSH brush=CreateSolidBrush(NAVY); FillRect(reinterpret_cast<HDC>(wParam),&rc,brush); DeleteObject(brush); return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc=reinterpret_cast<HDC>(wParam); SetTextColor(dc,WHITE); SetBkColor(dc,NAVY); return reinterpret_cast<LRESULT>(GetStockObject(NULL_BRUSH));
    }
    case WM_CTLCOLOREDIT: {
        HDC dc=reinterpret_cast<HDC>(wParam); SetTextColor(dc,RGB(20,35,55)); SetBkColor(dc,RGB(245,248,252)); return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
    }
    case WM_DRAWITEM: {
        auto item=reinterpret_cast<DRAWITEMSTRUCT*>(lParam); if (!item) break;
        bool hot=(item->itemState & ODS_HOTLIGHT) != 0;
        RECT rc=item->rcItem; HBRUSH brush=CreateSolidBrush((item->itemState & ODS_SELECTED) ? RGB(30,100,177) : hot ? RGB(67,151,239) : BLUE);
        HBRUSH old=static_cast<HBRUSH>(SelectObject(item->hDC,brush)); HPEN pen=CreatePen(PS_SOLID,hot ? 2 : 1,hot ? RGB(181,220,255) : BLUE); HPEN oldPen=static_cast<HPEN>(SelectObject(item->hDC,pen));
        RoundRect(item->hDC,rc.left,rc.top,rc.right,rc.bottom,12,12); SelectObject(item->hDC,old); SelectObject(item->hDC,oldPen); DeleteObject(brush); DeleteObject(pen);
        wchar_t text[128]{}; GetWindowTextW(item->hwndItem,text,128); SetBkMode(item->hDC,TRANSPARENT); SetTextColor(item->hDC,WHITE);
        if (item->CtlID == ID_TOGGLE_BALANCE) {
            HPEN eyePen=CreatePen(PS_SOLID,2,WHITE); HPEN previous=static_cast<HPEN>(SelectObject(item->hDC,eyePen));
            HBRUSH previousBrush=static_cast<HBRUSH>(SelectObject(item->hDC,GetStockObject(HOLLOW_BRUSH)));
            int centerY=(rc.top+rc.bottom)/2;
            Ellipse(item->hDC,rc.left+14,centerY-8,rc.left+36,centerY+8);
            HBRUSH pupil=CreateSolidBrush(WHITE); HBRUSH priorPupil=static_cast<HBRUSH>(SelectObject(item->hDC,pupil));
            Ellipse(item->hDC,rc.left+22,centerY-4,rc.left+29,centerY+4);
            SelectObject(item->hDC,priorPupil); DeleteObject(pupil);
            if (!g_balanceVisible) { MoveToEx(item->hDC,rc.left+13,centerY-10,nullptr); LineTo(item->hDC,rc.left+37,centerY+10); }
            SelectObject(item->hDC,previousBrush); SelectObject(item->hDC,previous); DeleteObject(eyePen);
            rc.left += 40;
        }
        if (item->CtlID == ID_TRANSFER) {
            int shift = hot ? static_cast<int>((GetTickCount() / 120) % 5) - 2 : 0;
            HPEN iconPen=CreatePen(PS_SOLID,2,WHITE); HPEN previous=static_cast<HPEN>(SelectObject(item->hDC,iconPen)); HBRUSH empty=static_cast<HBRUSH>(SelectObject(item->hDC,GetStockObject(HOLLOW_BRUSH)));
            RoundRect(item->hDC,rc.left+18+shift,rc.top+8,rc.left+34+shift,rc.bottom-8,4,4);
            MoveToEx(item->hDC,rc.left+23+shift,rc.top+12,nullptr); LineTo(item->hDC,rc.left+29+shift,rc.top+12);
            if (hot) { MoveToEx(item->hDC,rc.left+30+shift,rc.top+24,nullptr); LineTo(item->hDC,rc.left+45+shift,rc.top+14); LineTo(item->hDC,rc.left+40+shift,rc.top+14); MoveToEx(item->hDC,rc.left+45+shift,rc.top+14,nullptr); LineTo(item->hDC,rc.left+44+shift,rc.top+19); }
            SelectObject(item->hDC,empty); SelectObject(item->hDC,previous); DeleteObject(iconPen);
            rc.left += 48;
        }
        DrawTextW(item->hDC,text,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE); return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_LOGIN: showLogin(); break;
        case ID_REGISTER_CUSTOMER: showCustomerForm(); break;
        case ID_REGISTER_ACCOUNT: showAccountForm(); break;
        case ID_BACK: if (g_screen == L"login" || g_screen == L"customer-form" || g_screen == L"account-form") showHome(); else showDashboard(); break;
        case ID_GO: login(); break;
        case ID_SAVE: if(g_screen == L"customer-form") saveCustomer(); else if(g_screen == L"account-form") saveAccount(); else processTransaction(); break;
        case ID_DEPOSIT: showTransaction(L"deposit"); break;
        case ID_WITHDRAW: showTransaction(L"withdraw"); break;
        case ID_TRANSFER: showTransaction(L"transfer"); break;
        case ID_MERCHANT: showTransaction(L"merchant"); break;
        case ID_HISTORY: showHistory(); break;
        case ID_LOGOUT: KillTimer(hwnd, 1); g_contact.clear(); showHome(); message(L"You have been logged out."); break;
        case ID_TOGGLE_BALANCE: g_balanceVisible = !g_balanceVisible; showDashboard(); break;
        }
        return 0;
    case WM_TIMER:
        if (wParam == 2) {
            HWND transferButton=GetDlgItem(hwnd,ID_TRANSFER);
            if (transferButton) {
                POINT cursor{}; RECT buttonRect{};
                GetCursorPos(&cursor); GetWindowRect(transferButton,&buttonRect);
                if (PtInRect(&buttonRect,cursor)) InvalidateRect(transferButton,nullptr,TRUE);
            }
            return 0;
        }
        if (wParam == 1 && g_sessionLabel && IsWindow(g_sessionLabel)) {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - g_loginStart).count();
            long long hours = elapsed / 3600, minutes = (elapsed % 3600) / 60, seconds = elapsed % 60;
            wchar_t text[80]{}; swprintf_s(text, 80, L"Session time: %02lld:%02lld:%02lld", hours, minutes, seconds);
            SetWindowTextW(g_sessionLabel, text);
        }
        return 0;
    case WM_DESTROY:
        if (g_db) sqlite3_close(g_db);
        if (g_font) DeleteObject(g_font);
        if (g_titleFont) DeleteObject(g_titleFont);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wParam,lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    g_instance = instance;
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES}; InitCommonControlsEx(&controls);
    if (!openDatabase()) { MessageBoxW(nullptr,L"Could not open mobile_money.db. Install SQLite and check that the database file is available.",L"Mobile Money",MB_OK|MB_ICONERROR); return 1; }
    WNDCLASSW wc{}; wc.lpfnWndProc=windowProc; wc.hInstance=instance; wc.lpszClassName=CLASS_NAME; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=CreateSolidBrush(NAVY);
    RegisterClassW(&wc);
    HWND window=CreateWindowExW(0,CLASS_NAME,L"Mobile Money Desktop",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,980,760,nullptr,nullptr,instance,nullptr);
    if (!window) return 1;
    ShowWindow(window,show); UpdateWindow(window);
    MSG msg{}; while (GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return static_cast<int>(msg.wParam);
}
