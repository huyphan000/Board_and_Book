#ifndef STAFF_MANAGEMENT_CPP
#define STAFF_MANAGEMENT_CPP

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// ==================== HỖ TRỢ ====================
class StaffException : public std::runtime_error {
public:
    explicit StaffException(const std::string& msg) : std::runtime_error(msg) {}
};

enum class StaffStatus { Active, OnLeave, Resigned };
enum class ShiftType { Morning, Afternoon, Evening };
enum class StoreArea { Comics, Boardgames, General };

// [ĐA HÌNH - nạp chồng hàm]
inline std::string toString(StaffStatus s) {
    return s == StaffStatus::Active ? "Đang làm việc" : (s == StaffStatus::OnLeave ? "Nghỉ phép" : "Đã nghỉ việc");
}
inline std::string toString(ShiftType s) {
    return s == ShiftType::Morning ? "Ca sáng (7h-12h)" : (s == ShiftType::Afternoon ? "Ca chiều (12h-17h)" : "Ca tối (17h-22h)");
}
inline std::string toString(StoreArea a) {
    return a == StoreArea::Comics ? "Truyện tranh" : (a == StoreArea::Boardgames ? "Boardgame" : "Tổng hợp");
}

class StaffDate {
public:
    StaffDate(int d, int m, int y) : day_(d), month_(m), year_(y) {
        if (y < 1900 || y > 2100) throw StaffException("Năm không hợp lệ (1900..2100)");
        if (m < 1 || m > 12) throw StaffException("Tháng không hợp lệ (1..12)");
        if (d < 1 || d > daysInMonth(m, y)) throw StaffException("Ngày không hợp lệ");
    }
    static StaffDate today() {
        std::time_t now = std::time(nullptr);
        std::tm t = *std::localtime(&now);
        return StaffDate(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    }
    int getDay() const { return day_; }
    int getMonth() const { return month_; }
    int getYear() const { return year_; }

    std::string format() const {
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(2) << day_ << '/' << std::setw(2) << month_ << '/' << std::setw(4) << year_;
        return oss.str();
    }
    int yearsUntil(const StaffDate& later) const {
        int y = later.year_ - year_;
        if (later.month_ < month_ || (later.month_ == month_ && later.day_ < day_)) --y;
        return std::max(0, y);
    }
    bool operator<(const StaffDate& o) const {
        return year_ != o.year_ ? year_ < o.year_ : (month_ != o.month_ ? month_ < o.month_ : day_ < o.day_);
    }
    bool operator==(const StaffDate& o) const { return day_ == o.day_ && month_ == o.month_ && year_ == o.year_; }

private:
    static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
    static int daysInMonth(int m, int y) {
        static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
    }
    int day_, month_, year_; // [ĐÓNG GÓI]
};

namespace {
std::map<std::string, int> g_idCounters;

std::string trimStr(const std::string& s) {
    const std::string blanks = " \t\r\n";
    auto a = s.find_first_not_of(blanks);
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(blanks) - a + 1);
}
std::string fmtNum(double v, int dec) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(dec) << v;
    return oss.str();
}
std::string lowerStr(std::string s) {
    for (char& ch : s) {
        unsigned char uc = static_cast<unsigned char>(ch);
        if (uc < 128) ch = static_cast<char>(std::tolower(uc));
    }
    return s;
}
} // namespace

// ==================== [TRỪU TƯỢNG] LỚP CHA STAFF ====================
class Staff {
public:
    virtual ~Staff() = default;
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    // 6 hàm thuần ảo bắt buộc lớp con cài đặt
    virtual std::string getRole() const = 0;
    virtual double calculateSalary() const = 0;
    virtual std::string getDuties() const = 0;
    virtual std::vector<std::string> getPermissions() const = 0;
    virtual double getPerformanceScore() const = 0;
    virtual void resetMonthlyStats() = 0;

    virtual void display(std::ostream& os) const {
        os << "Mã NV        : " << id_ << "\n"
           << "Họ tên       : " << name_ << "\n"
           << "Chức vụ      : " << getRole() << "\n"
           << "Điện thoại   : " << phone_ << "\n"
           << "Ngày vào làm : " << hireDate_.format() << " (" << getYearsOfService() << " năm)\n"
           << "Trạng thái   : " << toString(status_) << "\n"
           << "Lương cơ bản : " << formatMoney(baseSalary_) << "\n";
    }

    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getPhone() const { return phone_; }
    const StaffDate& getHireDate() const { return hireDate_; }
    double getBaseSalary() const { return baseSalary_; }
    StaffStatus getStatus() const { return status_; }
    bool isActive() const { return status_ == StaffStatus::Active; }

    // [ĐÓNG GÓI] setter có kiểm tra
    void setName(const std::string& name) {
        std::string v = trimStr(name);
        if (v.empty() || v.size() > 100) throw StaffException("Họ tên rỗng hoặc vượt quá 100 byte");
        name_ = v;
    }
    void setPhone(const std::string& phone) {
        bool ok = phone.size() == 10 && phone[0] == '0' &&
                  std::all_of(phone.begin(), phone.end(), [](char c) { return c >= '0' && c <= '9'; });
        if (!ok) throw StaffException("SĐT phải gồm 10 chữ số và bắt đầu bằng 0");
        phone_ = phone;
    }
    void setBaseSalary(double salary) {
        if (!(salary >= 4000000.0 && salary <= 100000000.0))
            throw StaffException("Lương cơ bản phải từ 4.000.000 đến 100.000.000 VND");
        baseSalary_ = salary;
    }
    void changeStatus(StaffStatus next) {
        if (status_ == StaffStatus::Resigned)
            throw StaffException("Nhân viên " + id_ + " đã nghỉ việc, không thể đổi trạng thái");
        status_ = next;
    }

    bool hasPermission(const std::string& perm) const {
        auto perms = getPermissions();
        return std::find(perms.begin(), perms.end(), perm) != perms.end();
    }
    int getYearsOfService(const StaffDate& at = StaffDate::today()) const { return hireDate_.yearsUntil(at); }
    std::string getPerformanceRating() const {
        double s = getPerformanceScore();
        return s >= 90 ? "Xuất sắc" : (s >= 75 ? "Tốt" : (s >= 50 ? "Đạt" : "Cần cải thiện"));
    }

    static double roundMoney(double v) { return std::floor(v + 0.5); }
    static std::string formatMoney(double amount) {
        long long val = static_cast<long long>(roundMoney(amount));
        bool neg = val < 0;
        if (neg) val = -val;
        std::string digits = std::to_string(val), out;
        for (int i = static_cast<int>(digits.size()) - 1, cnt = 0; i >= 0; --i) {
            out.push_back(digits[static_cast<std::size_t>(i)]);
            if (++cnt % 3 == 0 && i > 0) out.push_back('.');
        }
        std::reverse(out.begin(), out.end());
        return (neg ? "-" : "") + out + " VND";
    }

    // [ĐA HÌNH - nạp chồng toán tử]
    friend std::ostream& operator<<(std::ostream& os, const Staff& s) { s.display(os); return os; }
    bool operator<(const Staff& o) const { return calculateSalary() < o.calculateSalary(); }

protected:
    Staff(const std::string& name, const std::string& phone, const StaffDate& hireDate, double baseSalary)
        : hireDate_(hireDate), baseSalary_(4000000.0), status_(StaffStatus::Active) {
        setName(name);
        setPhone(phone);
        setBaseSalary(baseSalary);
        if (StaffDate::today() < hireDate_)
            throw StaffException("Ngày vào làm không được ở tương lai");
    }
    void assignId(const std::string& prefix) {
        std::ostringstream oss;
        oss << prefix << '-' << std::setfill('0') << std::setw(4) << ++g_idCounters[prefix];
        id_ = oss.str();
    }
    double calculateSeniorityBonus() const {
        return roundMoney(baseSalary_ * std::min(0.20, getYearsOfService() * 0.02));
    }
    void requireActive(const std::string& action) const {
        if (!isActive())
            throw StaffException("Không thể " + action + ": " + id_ + " đang " + toString(status_));
    }

private:
    std::string id_, name_, phone_;
    StaffDate hireDate_;
    double baseSalary_;
    StaffStatus status_;
};

// ==================== [KẾ THỪA] CASHIER ====================
class Cashier : public Staff {
public:
    Cashier(const std::string& name, const std::string& phone, const StaffDate& hireDate,
            double baseSalary, int counterNumber, ShiftType shift)
        : Staff(name, phone, hireDate, baseSalary), counterNumber_(1), shift_(shift),
          shiftOpen_(false), shiftCollected_(0), txns_(0), totalCollected_(0) {
        setCounterNumber(counterNumber);
        assignId("CA");
    }

    void openShift() {
        requireActive("mở ca");
        if (shiftOpen_) throw StaffException("Ca đã được mở");
        shiftOpen_ = true;
        shiftCollected_ = 0;
    }
    double closeShift() {
        if (!shiftOpen_) throw StaffException("Chưa mở ca");
        shiftOpen_ = false;
        double c = shiftCollected_;
        shiftCollected_ = 0;
        return c;
    }
    void processPayment(const std::string& txnId, double amount) {
        requireActive("thanh toán");
        if (!shiftOpen_) throw StaffException("Chưa mở ca");
        if (txnId.empty() || !(amount > 0)) throw StaffException("Mã GD hoặc số tiền không hợp lệ");
        shiftCollected_ += amount;
        totalCollected_ += amount;
        ++txns_;
    }
    // [ĐA HÌNH - nạp chồng hàm]
    double processPayment(const std::string& txnId, double amount, double cashGiven) {
        if (!(cashGiven >= amount)) throw StaffException("Khách đưa thiếu tiền");
        processPayment(txnId, amount);
        return roundMoney(cashGiven - amount);
    }

    int getCounterNumber() const { return counterNumber_; }
    ShiftType getShift() const { return shift_; }
    bool isShiftOpen() const { return shiftOpen_; }
    int getTransactionsHandled() const { return txns_; }
    double getTotalCollected() const { return totalCollected_; }

    void setCounterNumber(int n) {
        if (shiftOpen_) throw StaffException("Không thể đổi quầy khi đang mở ca");
        if (n < 1 || n > 10) throw StaffException("Số quầy phải từ 1 đến 10");
        counterNumber_ = n;
    }
    void changeShift(ShiftType s) {
        if (shiftOpen_) throw StaffException("Không thể đổi ca khi đang mở ca");
        shift_ = s;
    }

    std::string getRole() const override { return "Thu ngân (Cashier)"; }
    double calculateSalary() const override { return getBaseSalary() + calculateSeniorityBonus() + shiftAllowance() + commission(); }
    std::string getDuties() const override { return "Thanh toán giao dịch, mở/đóng ca, đối soát tiền quầy."; }
    std::vector<std::string> getPermissions() const override { return {"Thanh toán", "Mở/đóng ca", "In hóa đơn"}; }
    double getPerformanceScore() const override { return std::min(100.0, txns_ / 300.0 * 100.0); }
    void resetMonthlyStats() override {
        if (shiftOpen_) throw StaffException(getId() + " đang mở ca");
        txns_ = 0;
        totalCollected_ = 0;
    }
    void display(std::ostream& os) const override {
        os << "=== THU NGÂN ===\n";
        Staff::display(os);
        os << "Quầy: " << counterNumber_ << " | Ca: " << toString(shift_) << " | " << (shiftOpen_ ? "Mở ca" : "Đóng ca") << "\n"
           << "GD/tháng: " << txns_ << " | Đã thu: " << formatMoney(totalCollected_)
           << " | Điểm: " << fmtNum(getPerformanceScore(), 1) << "/100 (" << getPerformanceRating() << ")\n"
           << "Lương tháng: " << formatMoney(calculateSalary()) << "\n";
    }

private:
    double shiftAllowance() const {
        return shift_ == ShiftType::Evening ? 300000.0 : (shift_ == ShiftType::Afternoon ? 100000.0 : 0.0);
    }
    double commission() const { return roundMoney(totalCollected_ * 0.002); }
    int counterNumber_;
    ShiftType shift_;
    bool shiftOpen_;
    double shiftCollected_, totalCollected_;
    int txns_;
};

// ==================== [KẾ THỪA] INVENTORY CLERK ====================
class InventoryClerk : public Staff {
public:
    InventoryClerk(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                   double baseSalary, StoreArea zone)
        : Staff(name, phone, hireDate, baseSalary), zone_(zone),
          received_(0), dispatched_(0), audits_(0), discrepancies_(0) {
        assignId("IC");
    }

    void receiveStock(const std::string& pid, int qty) {
        requireActive("nhập kho");
        checkQty(pid, qty);
        received_ += qty;
    }
    void dispatchStock(const std::string& pid, int qty) {
        requireActive("xuất kho");
        checkQty(pid, qty);
        dispatched_ += qty;
    }
    int auditStock(const std::string& pid, int sysQty, int actQty) {
        requireActive("kiểm kê");
        if (pid.empty() || sysQty < 0 || actQty < 0) throw StaffException("Dữ liệu kiểm kê không hợp lệ");
        ++audits_;
        int diff = actQty - sysQty;
        if (diff != 0) ++discrepancies_;
        return diff;
    }

    StoreArea getZone() const { return zone_; }
    void setZone(StoreArea z) { zone_ = z; }
    int getItemsReceived() const { return received_; }
    int getItemsDispatched() const { return dispatched_; }
    int getAuditsDone() const { return audits_; }
    int getDiscrepancies() const { return discrepancies_; }

    std::string getRole() const override { return "Nhân viên kho (InventoryClerk)"; }
    double calculateSalary() const override {
        return std::max(0.0, getBaseSalary() + calculateSeniorityBonus() + handlingBonus() - discrepancies_ * 100000.0);
    }
    std::string getDuties() const override { return "Nhập kho, xuất kho, kiểm kê tồn kho."; }
    std::vector<std::string> getPermissions() const override { return {"Nhập kho", "Xuất kho", "Kiểm kê"}; }
    double getPerformanceScore() const override {
        double handled = static_cast<double>(received_) + dispatched_;
        return std::max(0.0, std::min(100.0, handled / 400.0 * 100.0) - discrepancies_ * 10.0);
    }
    void resetMonthlyStats() override { received_ = dispatched_ = audits_ = discrepancies_ = 0; }
    void display(std::ostream& os) const override {
        os << "=== NHÂN VIÊN KHO ===\n";
        Staff::display(os);
        os << "Khu: " << toString(zone_) << " | Nhập: " << received_ << " | Xuất: " << dispatched_
           << " | Lệch: " << discrepancies_ << "/" << audits_
           << " | Điểm: " << fmtNum(getPerformanceScore(), 1) << "/100 (" << getPerformanceRating() << ")\n"
           << "Lương tháng: " << formatMoney(calculateSalary()) << "\n";
    }

private:
    static void checkQty(const std::string& pid, int qty) {
        if (pid.empty() || qty <= 0 || qty > 100000) throw StaffException("Mã SP rỗng hoặc SL ngoài (1..100000)");
    }
    double handlingBonus() const {
        return std::min(1500000.0, (static_cast<double>(received_) + dispatched_) * 500.0);
    }
    StoreArea zone_;
    int received_, dispatched_, audits_, discrepancies_;
};

// ==================== [KẾ THỪA] STORE MANAGER ====================
class StoreManager : public Staff {
public:
    // [ĐA HÌNH - nạp chồng hàm dựng]
    StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                 double baseSalary, double revenueTarget)
        : StoreManager(name, phone, hireDate, baseSalary, revenueTarget, 30.0) {}

    StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                 double baseSalary, double revenueTarget, double discountLimitPercent)
        : Staff(name, phone, hireDate, baseSalary), discountLimit_(discountLimitPercent),
          revenueTarget_(revenueTarget), monthlyRevenue_(0), approved_(0), rejected_(0) {
        if (!(discountLimitPercent > 0 && discountLimitPercent <= 100) || !(revenueTarget > 0))
            throw StaffException("Hạn mức giảm giá hoặc chỉ tiêu doanh thu không hợp lệ");
        assignId("SM");
    }

    void assignToTeam(const Staff& m) {
        requireActive("phân công nhóm");
        if (m.getId() == getId()) throw StaffException("Không thể tự đưa mình vào nhóm");
        if (dynamic_cast<const StoreManager*>(&m)) throw StaffException("Không thể đưa quản lý khác vào nhóm");
        if (!m.isActive()) throw StaffException("Nhân viên " + m.getId() + " không hoạt động");
        if (isInTeam(m.getId())) throw StaffException("Nhân viên " + m.getId() + " đã ở trong nhóm");
        if (teamIds_.size() >= 20) throw StaffException("Nhóm đã tối đa 20 người");
        teamIds_.push_back(m.getId());
    }
    bool removeFromTeam(const std::string& id) {
        auto it = std::find(teamIds_.begin(), teamIds_.end(), id);
        if (it == teamIds_.end()) return false;
        teamIds_.erase(it);
        return true;
    }
    bool isInTeam(const std::string& id) const {
        return std::find(teamIds_.begin(), teamIds_.end(), id) != teamIds_.end();
    }
    std::size_t getTeamSize() const { return teamIds_.size(); }

    bool approveDiscount(double pct) {
        requireActive("duyệt giảm giá");
        if (!(pct > 0 && pct <= 100)) throw StaffException("% giảm giá phải trong (0, 100]");
        if (pct <= discountLimit_) { ++approved_; return true; }
        ++rejected_;
        return false;
    }
    void recordRevenue(double amt) {
        requireActive("ghi nhận doanh thu");
        if (!(amt > 0)) throw StaffException("Doanh thu phải > 0");
        monthlyRevenue_ += amt;
    }
    std::string evaluate(const Staff& m) const {
        if (!isInTeam(m.getId())) throw StaffException(m.getId() + " không thuộc nhóm của " + getId());
        return m.getName() + " - " + m.getRole() + ": " + fmtNum(m.getPerformanceScore(), 1) + "/100 (" + m.getPerformanceRating() + ")";
    }

    double getDiscountLimit() const { return discountLimit_; }
    double getMonthlyRevenue() const { return monthlyRevenue_; }
    double getRevenueTarget() const { return revenueTarget_; }

    std::string getRole() const override { return "Quản lý cửa hàng (StoreManager)"; }
    double calculateSalary() const override {
        double bonus = monthlyRevenue_ >= revenueTarget_ ? roundMoney(monthlyRevenue_ * 0.01) : 0.0;
        return getBaseSalary() + calculateSeniorityBonus() + 3000000.0 + teamIds_.size() * 200000.0 + bonus;
    }
    std::string getDuties() const override { return "Điều hành cửa hàng, duyệt giảm giá, quản lý nhóm, theo dõi doanh thu."; }
    std::vector<std::string> getPermissions() const override {
        return {"Duyệt giảm giá", "Quản lý nhóm nhân viên", "Đánh giá nhân viên", "Xem báo cáo doanh thu"};
    }
    double getPerformanceScore() const override { return std::min(100.0, monthlyRevenue_ / revenueTarget_ * 100.0); }
    void resetMonthlyStats() override { monthlyRevenue_ = approved_ = rejected_ = 0; }
    void display(std::ostream& os) const override {
        os << "=== QUẢN LÝ ===\n";
        Staff::display(os);
        os << "Nhóm: " << teamIds_.size() << " người | Hạn mức giảm: " << fmtNum(discountLimit_, 0)
           << "% | Duyệt/Từ chối: " << approved_ << "/" << rejected_ << "\n"
           << "Doanh thu: " << formatMoney(monthlyRevenue_) << " / " << formatMoney(revenueTarget_)
           << " | Điểm: " << fmtNum(getPerformanceScore(), 1) << "/100 (" << getPerformanceRating() << ")\n"
           << "Lương tháng: " << formatMoney(calculateSalary()) << "\n";
    }

private:
    std::vector<std::string> teamIds_;
    double discountLimit_, revenueTarget_, monthlyRevenue_;
    int approved_, rejected_;
};

// ==================== [KẾ THỪA] SALES ASSISTANT ====================
class SalesAssistant : public Staff {
public:
    SalesAssistant(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                   double baseSalary, StoreArea area, double salesTarget)
        : Staff(name, phone, hireDate, baseSalary), area_(area), salesTarget_(1000000.0), totalSales_(0), customers_(0) {
        setSalesTarget(salesTarget);
        assignId("SA");
    }

    // [ĐA HÌNH - nạp chồng hàm]
    double recordSale(double amount) { return recordSale(amount, 0.0, nullptr); }
    double recordSale(double amount, double discountPct, StoreManager* approver = nullptr) {
        requireActive("ghi nhận bán hàng");
        if (!(amount > 0) || !(discountPct >= 0 && discountPct <= 100))
            throw StaffException("Giá trị đơn hoặc % giảm giá không hợp lệ");
        if (discountPct > 5.0) {
            if (!approver) throw StaffException("Giảm > 5% cần quản lý duyệt");
            if (!approver->approveDiscount(discountPct)) throw StaffException("Quản lý từ chối mức giảm giá");
        }
        double net = roundMoney(amount * (100.0 - discountPct) / 100.0);
        totalSales_ += net;
        ++customers_;
        return net;
    }

    StoreArea getArea() const { return area_; }
    void setArea(StoreArea a) { area_ = a; }
    double getSalesTarget() const { return salesTarget_; }
    void setSalesTarget(double t) {
        if (!(t >= 1000000.0)) throw StaffException("Chỉ tiêu tối thiểu 1.000.000 VND");
        salesTarget_ = t;
    }
    double getTotalSales() const { return totalSales_; }
    int getCustomersServed() const { return customers_; }
    double getSalesProgress() const { return totalSales_ / salesTarget_ * 100.0; }

    std::string getRole() const override { return "Nhân viên bán hàng (SalesAssistant)"; }
    double calculateSalary() const override {
        double bonus = totalSales_ >= salesTarget_ ? 500000.0 : 0.0;
        return getBaseSalary() + calculateSeniorityBonus() + roundMoney(totalSales_ * 0.03) + bonus;
    }
    std::string getDuties() const override { return "Tư vấn sản phẩm, lên đơn bán/thuê, chăm sóc khách hàng."; }
    std::vector<std::string> getPermissions() const override {
        return {"Tư vấn khách hàng", "Lên đơn bán/thuê", "Giảm giá trong hạn mức"};
    }
    double getPerformanceScore() const override { return std::min(100.0, getSalesProgress()); }
    void resetMonthlyStats() override { totalSales_ = 0; customers_ = 0; }
    void display(std::ostream& os) const override {
        os << "=== BÁN HÀNG ===\n";
        Staff::display(os);
        os << "Khu: " << toString(area_) << " | Doanh số: " << formatMoney(totalSales_)
           << "/" << formatMoney(salesTarget_) << " (" << fmtNum(getSalesProgress(), 1) << "%)"
           << " | Khách: " << customers_ << "\n"
           << "Điểm: " << fmtNum(getPerformanceScore(), 1) << "/100 (" << getPerformanceRating() << ")"
           << " | Lương tháng: " << formatMoney(calculateSalary()) << "\n";
    }

private:
    StoreArea area_;
    double salesTarget_, totalSales_;
    int customers_;
};

// ==================== STAFF ROSTER ====================
class StaffRoster {
public:
    template <class T, class... Args>
    T* hire(Args&&... args) {
        static_assert(std::is_base_of<Staff, T>::value, "T phải kế thừa từ Staff");
        static_assert(!std::is_abstract<T>::value, "Không thể tạo lớp trừu tượng");
        std::unique_ptr<T> ptr(new T(std::forward<Args>(args)...));
        T* raw = ptr.get();
        staff_.push_back(std::move(ptr));
        return raw;
    }
    Staff* add(std::unique_ptr<Staff> s) {
        if (!s || s->getId().empty() || findById(s->getId())) throw StaffException("Nhân viên không hợp lệ hoặc trùng mã");
        Staff* raw = s.get();
        staff_.push_back(std::move(s));
        return raw;
    }
    bool remove(const std::string& id) {
        auto it = std::find_if(staff_.begin(), staff_.end(), [&](const std::unique_ptr<Staff>& p) { return p->getId() == id; });
        if (it == staff_.end()) return false;
        staff_.erase(it);
        return true;
    }
    Staff* findById(const std::string& id) const {
        for (const auto& p : staff_) if (p->getId() == id) return p.get();
        return nullptr;
    }
    std::vector<Staff*> getAll() const {
        std::vector<Staff*> r;
        for (const auto& p : staff_) r.push_back(p.get());
        return r;
    }
    std::vector<Staff*> findByRole(const std::string& kw) const {
        std::vector<Staff*> r;
        std::string k = lowerStr(kw);
        for (const auto& p : staff_) if (lowerStr(p->getRole()).find(k) != std::string::npos) r.push_back(p.get());
        return r;
    }
    std::vector<Staff*> findByName(const std::string& kw) const {
        std::vector<Staff*> r;
        std::string k = lowerStr(kw);
        for (const auto& p : staff_) if (lowerStr(p->getName()).find(k) != std::string::npos) r.push_back(p.get());
        return r;
    }
    std::vector<Staff*> findByPermission(const std::string& perm) const {
        std::vector<Staff*> r;
        for (const auto& p : staff_) if (p->hasPermission(perm)) r.push_back(p.get());
        return r;
    }
    std::size_t size() const { return staff_.size(); }

    double calculateTotalPayroll() const {
        double sum = 0;
        for (const auto& p : staff_) if (p->isActive()) sum += p->calculateSalary(); // [ĐA HÌNH]
        return sum;
    }
    void displayAll(std::ostream& os = std::cout) const {
        if (staff_.empty()) { os << "(Trống)\n"; return; }
        for (const auto& p : staff_) os << *p << "\n";
    }
    void printPayrollReport(std::ostream& os = std::cout) const {
        os << "=== BẢNG LƯƠNG ===\n";
        int paid = 0;
        for (std::size_t i = 0; i < staff_.size(); ++i) {
            const Staff& s = *staff_[i];
            os << (i + 1) << ". " << s.getId() << " | " << s.getRole() << " | " << s.getName() << " -> ";
            if (s.isActive()) { os << Staff::formatMoney(s.calculateSalary()) << "\n"; ++paid; }
            else os << "(" << toString(s.getStatus()) << ")\n";
        }
        os << "Tổng quỹ lương (" << paid << " người): " << Staff::formatMoney(calculateTotalPayroll()) << "\n";
    }
    void printPerformanceRanking(std::ostream& os = std::cout) const {
        std::vector<const Staff*> list;
        for (const auto& p : staff_) if (p->isActive()) list.push_back(p.get());
        std::stable_sort(list.begin(), list.end(), [](const Staff* a, const Staff* b) {
            return a->getPerformanceScore() > b->getPerformanceScore();
        });
        os << "=== XẾP HẠNG HIỆU QUẢ ===\n";
        for (std::size_t i = 0; i < list.size(); ++i)
            os << (i + 1) << ". " << list[i]->getName() << " (" << list[i]->getRole() << "): "
               << fmtNum(list[i]->getPerformanceScore(), 1) << "/100 - " << list[i]->getPerformanceRating() << "\n";
    }
    std::vector<std::string> resetMonthlyStats() {
        std::vector<std::string> failed;
        for (const auto& p : staff_) {
            try { p->resetMonthlyStats(); }
            catch (const StaffException&) { failed.push_back(p->getId()); }
        }
        return failed;
    }

private:
    std::vector<std::unique_ptr<Staff>> staff_;
};

// ==================== DEMO ====================
#ifndef STAFF_NO_MAIN
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

template <class F>
void tryRun(const std::string& label, F fn) {
    try { fn(); std::cout << "  [OK]  " << label << "\n"; }
    catch (const StaffException& e) { std::cout << "  [LỖI] " << label << " -> " << e.what() << "\n"; }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    StaffRoster roster;
    auto* mgr = roster.hire<StoreManager>("Trần Thị Mai", "0912345678", StaffDate(1, 6, 2018), 15000000.0, 200000000.0);
    auto* dep = roster.hire<StoreManager>("Đặng Văn Long", "0966123123", StaffDate(12, 4, 2020), 12000000.0, 100000000.0);
    auto* cash = roster.hire<Cashier>("Nguyễn Văn An", "0901234567", StaffDate(15, 3, 2021), 7000000.0, 1, ShiftType::Afternoon);
    auto* clk = roster.hire<InventoryClerk>("Lê Quốc Bảo", "0987654321", StaffDate(10, 9, 2022), 6500000.0, StoreArea::Comics);
    auto* sel1 = roster.hire<SalesAssistant>("Phạm Thu Hà", "0933445566", StaffDate(5, 1, 2023), 6000000.0, StoreArea::Boardgames, 30000000.0);
    auto* sel2 = roster.hire<SalesAssistant>("Võ Minh Khoa", "0977889900", StaffDate(20, 7, 2024), 5500000.0, StoreArea::Comics, 25000000.0);

    std::cout << "-- Đóng gói & kiểm tra lỗi --\n";
    tryRun("SĐT sai", [&] { cash->setPhone("12345"); });
    tryRun("Ngày 31/02/2023", [&] { roster.hire<Cashier>("Test", "0905050505", StaffDate(31, 2, 2023), 7000000.0, 2, ShiftType::Morning); });
    tryRun("Đổi tên hợp lệ", [&] { cash->setName("  Nguyễn Văn An  "); });

    std::cout << "\n-- Nghiệp vụ & Đa hình --\n";
    cash->openShift();
    cash->processPayment("PT-0001", 250000);
    std::cout << "  Tiền thối: " << Staff::formatMoney(cash->processPayment("RT-0001", 120000, 150000)) << "\n";
    cash->closeShift();

    clk->receiveStock("P-001", 250);
    clk->dispatchStock("P-001", 90);
    std::cout << "  Lệch kiểm kê: " << clk->auditStock("P-001", 160, 159) << "\n";

    sel1->recordSale(450000);
    sel1->recordSale(300000, 3);
    tryRun("Giảm 20% chưa duyệt", [&] { sel1->recordSale(1000000, 20); });
    tryRun("Giảm 20% được duyệt", [&] { std::cout << "    Thực thu: " << Staff::formatMoney(sel1->recordSale(1000000, 20, mgr)) << "\n"; });
    sel2->recordSale(26000000);
    mgr->recordRevenue(210000000);

    for (Staff* s : {static_cast<Staff*>(cash), clk, sel1, mgr}) mgr->assignToTeam(*s);
    tryRun("Đưa quản lý khác vào nhóm", [&] { mgr->assignToTeam(*dep); });
    for (Staff* m : {static_cast<Staff*>(cash), clk, sel1, sel2}) std::cout << "  Đánh giá: " << mgr->evaluate(*m) << "\n";

    std::cout << "\n";
    sel2->changeStatus(StaffStatus::OnLeave);
    roster.printPayrollReport();
    std::cout << "\n";
    roster.printPerformanceRanking();

    cash->openShift();
    std::cout << "\nChưa chốt được khi đang mở ca: " << roster.resetMonthlyStats().size() << "\n";
    cash->closeShift();
    std::cout << "Chưa chốt được sau khi đóng ca: " << roster.resetMonthlyStats().size() << "\n";
    return 0;
}
#endif
#endif
```[cite: 1]

### Những điểm đã rút gọn:
* Gộp phần khai báo và cài đặt của từng lớp lại gọn hơn, bỏ các banner ASCII và comment lặp lại[cite: 1].
* Dùng `std::all_of`, range-based `for` và `std::reverse` để bớt vòng lặp thủ công.
* Rút gọn phần `main()` giữ đủ các tình huống test chính[cite: 1].

Nếu bạn muốn rút gọn sâu hơn nữa (ví dụ: bỏ bớt một số hàm ít dùng, bỏ `StaffDate` và dùng `std::string` ngày tháng, hoặc chỉ giữ phần class để ghép vào project chung), cứ nói mình chỉnh tiếp nhé!
