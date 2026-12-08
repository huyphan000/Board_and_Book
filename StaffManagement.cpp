#ifndef STAFF_MANAGEMENT_CPP
#define STAFF_MANAGEMENT_CPP

// =============================================================================
//  StaffManagement.cpp - MODULE QUẢN LÝ NHÂN VIÊN CỬA HÀNG (toàn bộ class trong 1 file)
//
//                                Staff (abstract)
//                                      |
//         +----------------+-----------+------------+------------------+
//         |                |                        |                  |
//      Cashier       InventoryClerk            StoreManager      SalesAssistant
//      (thu ngân)    (nhân viên kho)         (quản lý cửa hàng)  (nhân viên bán hàng)
//
//  Lớp hỗ trợ : StaffRoster (danh sách nhân sự), StaffException, StaffDate,
//               StaffStatus / ShiftType / StoreArea (enum)
//
//  -----------------------------------------------------------------------------
//  4 TÍNH CHẤT HƯỚNG ĐỐI TƯỢNG - tìm nhanh bằng các thẻ trong code:
//
//    [ĐÓNG GÓI]    Dữ liệu để private; chỉ truy cập qua getter / setter có kiểm tra hợp lệ.
//                  Lớp con chỉ dùng được phần protected của Staff (hàm dựng, assignId,
//                  calculateSeniorityBonus, requireActive), KHÔNG chạm được dữ liệu private.
//    [KẾ THỪA]     Cashier, InventoryClerk, StoreManager, SalesAssistant : public Staff
//                  -> dùng lại toàn bộ dữ liệu và hàm chung (mã, họ tên, lương cơ bản, thâm niên...).
//    [ĐA HÌNH]     Hàm ảo + override (lương, chức vụ, quyền hạn, điểm đánh giá, hiển thị...).
//                  StaffRoster giữ Staff* / unique_ptr<Staff> và gọi hàm của đúng loại nhân viên.
//                  Ngoài ra: nạp chồng hàm (processPayment, recordSale, toString, hàm dựng)
//                  và nạp chồng toán tử (operator<<, operator<).
//    [TRỪU TƯỢNG]  Staff có 6 hàm thuần ảo (= 0) nên KHÔNG thể tạo đối tượng Staff; chỉ nêu
//                  "nhân viên phải làm được gì", còn "làm như thế nào" do từng chức vụ quyết định.
//  -----------------------------------------------------------------------------
//
//  CÁCH DÙNG
//    - File có sẵn hàm main() demo. Biên dịch & chạy thử:   g++ -std=c++11 StaffManagement.cpp -o staff
//    - Khi ghép vào project chung (đã có main khác), thêm cờ  -DSTAFF_NO_MAIN  hoặc
//      viết  #define STAFF_NO_MAIN  trước dòng  #include "StaffManagement.cpp".
//    - File chỉ cần thư viện chuẩn, không phụ thuộc module khác của nhóm.
//      Muốn nối với module giao dịch:
//          cashier->processPayment(pt.getTransactionId(), pt.calculateTotal());
// =============================================================================

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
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

// #############################################################################
//  PHẦN 0 / 6 : KIỂU DỮ LIỆU HỖ TRỢ  (StaffException, enum, StaffDate)
// #############################################################################

// Lỗi nghiệp vụ của module nhân viên: dữ liệu sai, thao tác không hợp lệ...
// Dùng:  try { ... } catch (const StaffException& e) { std::cout << e.what(); }
class StaffException : public std::runtime_error {
public:
    explicit StaffException(const std::string& message) : std::runtime_error(message) {}
};

enum class StaffStatus {
    Active,    // Đang làm việc
    OnLeave,   // Nghỉ phép (không lương)
    Resigned   // Đã nghỉ việc (không thể đổi sang trạng thái khác nữa)
};

enum class ShiftType {
    Morning,    // Ca sáng  7h - 12h
    Afternoon,  // Ca chiều 12h - 17h
    Evening     // Ca tối   17h - 22h
};

enum class StoreArea {
    Comics,      // Khu truyện tranh
    Boardgames,  // Khu boardgame
    General      // Tổng hợp
};

// [ĐA HÌNH - nạp chồng hàm] cùng tên toString nhưng nhận 3 kiểu enum khác nhau.
inline std::string toString(StaffStatus status) {
    switch (status) {
        case StaffStatus::Active:   return "Đang làm việc";
        case StaffStatus::OnLeave:  return "Nghỉ phép";
        case StaffStatus::Resigned: return "Đã nghỉ việc";
    }
    return "Không xác định";
}

inline std::string toString(ShiftType shift) {
    switch (shift) {
        case ShiftType::Morning:   return "Ca sáng (7h-12h)";
        case ShiftType::Afternoon: return "Ca chiều (12h-17h)";
        case ShiftType::Evening:   return "Ca tối (17h-22h)";
    }
    return "Không xác định";
}

inline std::string toString(StoreArea area) {
    switch (area) {
        case StoreArea::Comics:     return "Truyện tranh";
        case StoreArea::Boardgames: return "Boardgame";
        case StoreArea::General:    return "Tổng hợp";
    }
    return "Không xác định";
}

// ---------------------------------------------------------------- StaffDate
// Ngày dương lịch hợp lệ (dd/mm/yyyy), dùng cho ngày vào làm và tính thâm niên.
class StaffDate {
public:
    // Ném StaffException nếu ngày không tồn tại (vd 31/02/2024).
    StaffDate(int day, int month, int year);

    static StaffDate today();

    int getDay() const { return day_; }
    int getMonth() const { return month_; }
    int getYear() const { return year_; }

    std::string format() const;                     // "dd/mm/yyyy"
    int yearsUntil(const StaffDate& later) const;   // số NĂM TRÒN từ ngày này đến `later` (không âm)

    // [ĐA HÌNH - nạp chồng toán tử] so sánh hai ngày
    bool operator<(const StaffDate& other) const;
    bool operator==(const StaffDate& other) const;

private:
    static bool isLeap(int year);
    static int daysInMonth(int month, int year);

    int day_;    // [ĐÓNG GÓI] dữ liệu private, chỉ đọc qua getter
    int month_;
    int year_;
};

namespace {
const int STAFF_MIN_YEAR = 1900;
const int STAFF_MAX_YEAR = 2100;
}  // namespace

StaffDate::StaffDate(int day, int month, int year) : day_(day), month_(month), year_(year) {
    if (year < STAFF_MIN_YEAR || year > STAFF_MAX_YEAR) {
        throw StaffException("Năm không hợp lệ (chỉ nhận từ 1900 đến 2100)");
    }
    if (month < 1 || month > 12) {
        throw StaffException("Tháng không hợp lệ (phải từ 1 đến 12)");
    }
    if (day < 1 || day > daysInMonth(month, year)) {
        throw StaffException("Ngày không hợp lệ: tháng này không có ngày " + std::to_string(day));
    }
}

bool StaffDate::isLeap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int StaffDate::daysInMonth(int month, int year) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (month == 2 && isLeap(year)) ? 29 : days[month - 1];
}

StaffDate StaffDate::today() {
    const std::time_t now = std::time(nullptr);
    std::tm t = std::tm();
#if defined(_MSC_VER)
    localtime_s(&t, &now);
#else
    const std::tm* p = std::localtime(&now);
    if (p != nullptr) {
        t = *p;
    }
#endif
    return StaffDate(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
}

std::string StaffDate::format() const {
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << day_ << '/' << std::setw(2) << month_ << '/' << std::setw(4) << year_;
    return oss.str();
}

int StaffDate::yearsUntil(const StaffDate& later) const {
    int years = later.year_ - year_;
    if (later.month_ < month_ || (later.month_ == month_ && later.day_ < day_)) {
        --years;  // chưa đến sinh nhật / ngày kỷ niệm của năm nay
    }
    return years > 0 ? years : 0;
}

bool StaffDate::operator<(const StaffDate& other) const {
    if (year_ != other.year_) return year_ < other.year_;
    if (month_ != other.month_) return month_ < other.month_;
    return day_ < other.day_;
}

bool StaffDate::operator==(const StaffDate& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

// #############################################################################
//  PHẦN 1 / 6 : Staff  (LỚP CHA TRỪU TƯỢNG)
// #############################################################################

// -----------------------------------------------------------------------------
//  1a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Staff giữ thông tin CHUNG của mọi nhân viên: mã, họ tên, điện thoại, ngày vào làm,
//  lương cơ bản, trạng thái. Phần RIÊNG của từng chức vụ do lớp con cài đặt.
//
//  Vòng đời trạng thái:   Active <--> OnLeave --> Resigned (kết thúc, không đổi lại được)
// -----------------------------------------------------------------------------
class Staff {
public:
    // [ĐA HÌNH] destructor ảo: delete qua con trỏ Staff* vẫn gọi đúng destructor của lớp con.
    virtual ~Staff() {}

    // Mỗi nhân viên có MỘT mã duy nhất nên không cho phép sao chép.
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    // ===== [TRỪU TƯỢNG] 6 hàm THUẦN ẢO (= 0): lớp con BẮT BUỘC phải cài đặt =====
    // Vì có hàm thuần ảo nên Staff là lớp trừu tượng: không thể viết  Staff s;  hay  new Staff(...)

    virtual std::string getRole() const = 0;                          // tên chức vụ
    virtual double calculateSalary() const = 0;                       // lương tháng (VND) - mỗi chức vụ tính một kiểu
    virtual std::string getDuties() const = 0;                        // mô tả nhiệm vụ
    virtual std::vector<std::string> getPermissions() const = 0;      // quyền hạn
    virtual double getPerformanceScore() const = 0;                   // điểm đánh giá 0..100
    virtual void resetMonthlyStats() = 0;                             // sang tháng mới: xóa số liệu của tháng

    // ===== [ĐA HÌNH] hàm ảo CÓ cài đặt mặc định: lớp con ghi đè và gọi lại Staff::display() =====
    virtual void display(std::ostream& os) const;

    // ===== Getter (chỉ đọc) =====
    const std::string& getId() const { return staffId_; }
    const std::string& getName() const { return name_; }
    const std::string& getPhone() const { return phone_; }
    const StaffDate& getHireDate() const { return hireDate_; }
    double getBaseSalary() const { return baseSalary_; }
    StaffStatus getStatus() const { return status_; }

    // ===== [ĐÓNG GÓI] Setter: kiểm tra dữ liệu hợp lệ trước khi ghi vào thuộc tính private =====
    void setName(const std::string& name);        // không rỗng, tối đa 100 byte
    void setPhone(const std::string& phone);      // đúng 10 chữ số, bắt đầu bằng 0
    void setBaseSalary(double baseSalary);        // trong khoảng lương cơ bản cho phép
    void changeStatus(StaffStatus newStatus);     // đã nghỉ việc thì không đổi được nữa

    // ===== Hàm dùng chung (lớp con kế thừa nguyên xi) =====
    bool isActive() const { return status_ == StaffStatus::Active; }
    bool hasPermission(const std::string& permission) const;          // gọi hàm ảo getPermissions()
    int getYearsOfService(const StaffDate& atDate = StaffDate::today()) const;
    std::string getPerformanceRating() const;                         // xếp loại theo getPerformanceScore()

    static std::string formatMoney(double amount);                    // 1250000 -> "1.250.000 VND"
    static double roundMoney(double amount);                          // làm tròn đến 1 đồng

    // [ĐA HÌNH - nạp chồng toán tử] std::cout << *staff  -> gọi display() của ĐÚNG loại nhân viên
    friend std::ostream& operator<<(std::ostream& os, const Staff& staff) {
        staff.display(os);
        return os;
    }

    // [ĐA HÌNH - nạp chồng toán tử] so sánh theo lương
    bool operator<(const Staff& other) const { return calculateSalary() < other.calculateSalary(); }

protected:
    // [ĐÓNG GÓI] hàm dựng protected: chỉ lớp con mới gọi được. Ném StaffException nếu dữ liệu sai.
    Staff(const std::string& name, const std::string& phone, const StaffDate& hireDate, double baseSalary);

    // Cấp mã nhân viên dạng "CA-0001". Lớp con gọi ở CUỐI hàm dựng, sau khi mọi kiểm tra đã qua,
    // nên tạo nhân viên thất bại không làm mã bị "mất số".
    void assignId(const std::string& prefix);

    double calculateSeniorityBonus() const;                           // thưởng thâm niên (dùng chung)
    void requireActive(const std::string& action) const;              // ném lỗi nếu nhân viên không còn Active

private:
    std::string staffId_;     // [ĐÓNG GÓI] toàn bộ dữ liệu của nhân viên để private:
    std::string name_;        // lớp con và code bên ngoài chỉ đọc qua getter, ghi qua setter.
    std::string phone_;
    StaffDate hireDate_;
    double baseSalary_;
    StaffStatus status_;
};

// -----------------------------------------------------------------------------
//  1b. CÀI ĐẶT
// -----------------------------------------------------------------------------

// ----------------------------- CHÍNH SÁCH CHUNG (giả lập) ---------------------
// Muốn đổi quy định chỉ cần sửa các hằng số này.
namespace {
const double STAFF_MIN_BASE_SALARY = 4000000;      // lương cơ bản tối thiểu (VND/tháng)
const double STAFF_MAX_BASE_SALARY = 100000000;    // lương cơ bản tối đa
const double SENIORITY_RATE_PER_YEAR = 0.02;       // mỗi năm thâm niên +2% lương cơ bản
const double SENIORITY_RATE_MAX = 0.20;            // thưởng thâm niên tối đa +20%
const std::size_t STAFF_MAX_NAME_BYTES = 100;      // độ dài tối đa của họ tên (tính theo byte UTF-8)
const std::size_t STAFF_PHONE_LENGTH = 10;         // số điện thoại gồm 10 chữ số
const double RATING_EXCELLENT = 90;                // điểm >= 90: Xuất sắc
const double RATING_GOOD = 75;                     // điểm >= 75: Tốt
const double RATING_FAIR = 50;                     // điểm >= 50: Đạt, thấp hơn: Cần cải thiện

std::map<std::string, int> g_staffCounters;        // số thứ tự đã cấp cho từng tiền tố mã (CA, IC, SM, SA)

std::string trimmed(const std::string& s) {
    const std::string blanks = " \t\r\n";
    const std::size_t first = s.find_first_not_of(blanks);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = s.find_last_not_of(blanks);
    return s.substr(first, last - first + 1);
}

bool allDigits(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    return true;
}

std::string formatNumber(double value, int decimals) {  // 83.333 -> "83.3" (không đổi định dạng của std::cout)
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(decimals) << value;
    return oss.str();
}
}  // namespace

Staff::Staff(const std::string& name, const std::string& phone, const StaffDate& hireDate, double baseSalary)
    : staffId_(), name_(), phone_(), hireDate_(hireDate), baseSalary_(STAFF_MIN_BASE_SALARY),
      status_(StaffStatus::Active) {
    setName(name);
    setPhone(phone);
    setBaseSalary(baseSalary);
    if (StaffDate::today() < hireDate_) {
        throw StaffException("Ngày vào làm (" + hireDate_.format() + ") không được ở tương lai");
    }
}

void Staff::assignId(const std::string& prefix) {
    std::ostringstream oss;
    oss << prefix << '-' << std::setfill('0') << std::setw(4) << ++g_staffCounters[prefix];
    staffId_ = oss.str();
}

// ------------------------------------------------------------------ setter có kiểm tra
void Staff::setName(const std::string& name) {
    const std::string value = trimmed(name);
    if (value.empty()) {
        throw StaffException("Họ tên không được để trống");
    }
    if (value.size() > STAFF_MAX_NAME_BYTES) {
        throw StaffException("Họ tên quá dài (tối đa 100 byte)");
    }
    name_ = value;
}

void Staff::setPhone(const std::string& phone) {
    if (phone.size() != STAFF_PHONE_LENGTH || phone[0] != '0' || !allDigits(phone)) {
        throw StaffException("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0");
    }
    phone_ = phone;
}

void Staff::setBaseSalary(double baseSalary) {
    if (!(baseSalary >= STAFF_MIN_BASE_SALARY && baseSalary <= STAFF_MAX_BASE_SALARY)) {  // viết dạng này để loại cả NaN
        throw StaffException("Lương cơ bản phải từ " + formatMoney(STAFF_MIN_BASE_SALARY) + " đến " +
                             formatMoney(STAFF_MAX_BASE_SALARY));
    }
    baseSalary_ = baseSalary;
}

void Staff::changeStatus(StaffStatus newStatus) {
    if (status_ == StaffStatus::Resigned) {
        throw StaffException("Nhân viên " + staffId_ + " đã nghỉ việc, không thể đổi trạng thái");
    }
    status_ = newStatus;
}

// ------------------------------------------------------------------ hàm dùng chung
bool Staff::hasPermission(const std::string& permission) const {
    const std::vector<std::string> list = getPermissions();  // [ĐA HÌNH] gọi hàm ảo của lớp con
    return std::find(list.begin(), list.end(), permission) != list.end();
}

int Staff::getYearsOfService(const StaffDate& atDate) const {
    return hireDate_.yearsUntil(atDate);
}

double Staff::calculateSeniorityBonus() const {
    const double rate = std::min(SENIORITY_RATE_MAX, getYearsOfService() * SENIORITY_RATE_PER_YEAR);
    return roundMoney(baseSalary_ * rate);
}

void Staff::requireActive(const std::string& action) const {
    if (status_ != StaffStatus::Active) {
        throw StaffException("Không thể " + action + ": nhân viên " + staffId_ + " đang ở trạng thái \"" +
                             toString(status_) + "\"");
    }
}

std::string Staff::getPerformanceRating() const {
    const double score = getPerformanceScore();  // [ĐA HÌNH] mỗi chức vụ có cách chấm điểm riêng
    if (score >= RATING_EXCELLENT) return "Xuất sắc";
    if (score >= RATING_GOOD) return "Tốt";
    if (score >= RATING_FAIR) return "Đạt";
    return "Cần cải thiện";
}

double Staff::roundMoney(double amount) {
    return std::floor(amount + 0.5);
}

std::string Staff::formatMoney(double amount) {
    long long value = static_cast<long long>(roundMoney(amount));
    const bool negative = value < 0;
    if (negative) {
        value = -value;
    }
    std::ostringstream oss;
    oss << value;
    const std::string digits = oss.str();

    std::string result;
    int count = 0;
    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        result.insert(result.begin(), digits[static_cast<std::size_t>(i)]);
        if (++count % 3 == 0 && i > 0) {
            result.insert(result.begin(), '.');  // dấu chấm ngăn cách hàng nghìn
        }
    }
    return (negative ? "-" : "") + result + " VND";
}

void Staff::display(std::ostream& os) const {
    os << "Mã nhân viên : " << staffId_ << "\n"
       << "Họ tên       : " << name_ << "\n"
       << "Chức vụ      : " << getRole() << "\n"          // [ĐA HÌNH] hàm ảo ngay trong hàm của lớp cha
       << "Điện thoại   : " << phone_ << "\n"
       << "Ngày vào làm : " << hireDate_.format() << " (thâm niên " << getYearsOfService() << " năm)\n"
       << "Trạng thái   : " << toString(status_) << "\n"
       << "Lương cơ bản : " << formatMoney(baseSalary_) << "\n";
}

// #############################################################################
//  PHẦN 2 / 6 : Cashier  (THU NGÂN)
// #############################################################################

// -----------------------------------------------------------------------------
//  2a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Thu ngân: mở ca -> thanh toán các giao dịch (mua / thuê) -> đóng ca.
//  Cách dùng:
//      Cashier* c = roster.hire<Cashier>("Nguyễn Văn An", "0901234567", StaffDate(15, 3, 2021),
//                                        7000000.0, 1, ShiftType::Afternoon);
//      c->openShift();
//      c->processPayment("PT-0001", 250000);                  // thu đủ tiền
//      double change = c->processPayment("RT-0001", 120000, 150000);   // khách đưa 150.000 -> thối 30.000
//      c->closeShift();
// -----------------------------------------------------------------------------
class Cashier : public Staff {                                  // [KẾ THỪA] Cashier là một Staff
public:
    Cashier(const std::string& name, const std::string& phone, const StaffDate& hireDate,
            double baseSalary, int counterNumber, ShiftType shift);

    // ----- Nghiệp vụ riêng của thu ngân -----
    void openShift();                                           // phải mở ca trước khi thu tiền
    double closeShift();                                        // trả về số tiền đã thu trong ca
    void processPayment(const std::string& transactionId, double amount);
    // [ĐA HÌNH - nạp chồng hàm] cùng tên, thêm tham số tiền khách đưa -> trả về tiền thối
    double processPayment(const std::string& transactionId, double amount, double cashGiven);

    // ----- Getter / setter -----
    int getCounterNumber() const { return counterNumber_; }
    ShiftType getShift() const { return shift_; }
    bool isShiftOpen() const { return shiftOpen_; }
    int getTransactionsHandled() const { return transactionsHandled_; }
    double getTotalCollected() const { return totalCollected_; }
    void setCounterNumber(int counterNumber);                   // không đổi quầy khi đang mở ca
    void changeShift(ShiftType shift);                          // không đổi ca khi đang mở ca

    // ----- [ĐA HÌNH] ghi đè (override) các hàm thuần ảo / hàm ảo của Staff -----
    std::string getRole() const override;
    double calculateSalary() const override;
    std::string getDuties() const override;
    std::vector<std::string> getPermissions() const override;
    double getPerformanceScore() const override;
    void resetMonthlyStats() override;
    void display(std::ostream& os) const override;

private:
    double shiftAllowance() const;                              // phụ cấp theo ca
    double commission() const;                                  // hoa hồng theo tiền đã thu

    int counterNumber_;
    ShiftType shift_;
    bool shiftOpen_;
    double shiftCollected_;       // tiền đã thu trong ca hiện tại
    int transactionsHandled_;     // số giao dịch đã xử lý trong tháng
    double totalCollected_;       // tổng tiền đã thu trong tháng
};

// -----------------------------------------------------------------------------
//  2b. CÀI ĐẶT
// -----------------------------------------------------------------------------
namespace {
// ----------------------------- CHÍNH SÁCH THU NGÂN (giả lập) ------------------
const int CASHIER_MAX_COUNTER = 10;                 // cửa hàng có tối đa 10 quầy
const double CASHIER_COMMISSION_RATE = 0.002;       // hoa hồng 0,2% tổng tiền đã thu trong tháng
const double CASHIER_AFTERNOON_ALLOWANCE = 100000;  // phụ cấp ca chiều
const double CASHIER_EVENING_ALLOWANCE = 300000;    // phụ cấp ca tối
const double CASHIER_TXN_TARGET = 300;              // chỉ tiêu 300 giao dịch / tháng (chấm điểm)
}  // namespace

Cashier::Cashier(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                 double baseSalary, int counterNumber, ShiftType shift)
    : Staff(name, phone, hireDate, baseSalary),
      counterNumber_(1), shift_(shift), shiftOpen_(false), shiftCollected_(0),
      transactionsHandled_(0), totalCollected_(0) {
    setCounterNumber(counterNumber);
    assignId("CA");                                             // cấp mã CUỐI CÙNG, sau mọi kiểm tra
}

void Cashier::setCounterNumber(int counterNumber) {
    if (shiftOpen_) {
        throw StaffException("Không thể đổi quầy khi đang mở ca");
    }
    if (counterNumber < 1 || counterNumber > CASHIER_MAX_COUNTER) {
        std::ostringstream msg;
        msg << "Số quầy phải từ 1 đến " << CASHIER_MAX_COUNTER;
        throw StaffException(msg.str());
    }
    counterNumber_ = counterNumber;
}

void Cashier::changeShift(ShiftType shift) {
    if (shiftOpen_) {
        throw StaffException("Không thể đổi ca làm việc khi đang mở ca");
    }
    shift_ = shift;
}

void Cashier::openShift() {
    requireActive("mở ca");
    if (shiftOpen_) {
        throw StaffException("Ca làm việc đã được mở trước đó");
    }
    shiftOpen_ = true;
    shiftCollected_ = 0;
}

double Cashier::closeShift() {
    if (!shiftOpen_) {
        throw StaffException("Chưa mở ca nên không thể đóng ca");
    }
    shiftOpen_ = false;
    const double collected = shiftCollected_;
    shiftCollected_ = 0;
    return collected;
}

void Cashier::processPayment(const std::string& transactionId, double amount) {
    requireActive("thanh toán");
    if (!shiftOpen_) {
        throw StaffException("Chưa mở ca - không thể thanh toán");
    }
    if (transactionId.empty()) {
        throw StaffException("Mã giao dịch không được để trống");
    }
    if (!(amount > 0)) {
        throw StaffException("Số tiền thanh toán phải lớn hơn 0");
    }
    shiftCollected_ += amount;
    totalCollected_ += amount;
    ++transactionsHandled_;
}

double Cashier::processPayment(const std::string& transactionId, double amount, double cashGiven) {
    if (!(cashGiven >= amount)) {
        throw StaffException("Khách đưa thiếu tiền: cần " + formatMoney(amount) + ", nhận " + formatMoney(cashGiven));
    }
    processPayment(transactionId, amount);                      // dùng lại hàm cùng tên (nạp chồng)
    return roundMoney(cashGiven - amount);
}

double Cashier::shiftAllowance() const {
    switch (shift_) {
        case ShiftType::Morning:   return 0;
        case ShiftType::Afternoon: return CASHIER_AFTERNOON_ALLOWANCE;
        case ShiftType::Evening:   return CASHIER_EVENING_ALLOWANCE;
    }
    return 0;
}

double Cashier::commission() const {
    return roundMoney(totalCollected_ * CASHIER_COMMISSION_RATE);
}

std::string Cashier::getRole() const {
    return "Thu ngân (Cashier)";
}

// Lương = lương cơ bản + thâm niên + phụ cấp ca + hoa hồng thu tiền
double Cashier::calculateSalary() const {
    return getBaseSalary() + calculateSeniorityBonus() + shiftAllowance() + commission();
}

std::string Cashier::getDuties() const {
    return "Thanh toán các giao dịch mua / thuê tại quầy, mở - đóng ca, đối soát tiền thu cuối ca.";
}

std::vector<std::string> Cashier::getPermissions() const {
    std::vector<std::string> list;
    list.push_back("Thanh toán");
    list.push_back("Mở/đóng ca");
    list.push_back("In hóa đơn");
    return list;
}

double Cashier::getPerformanceScore() const {
    return std::min(100.0, transactionsHandled_ / CASHIER_TXN_TARGET * 100.0);
}

void Cashier::resetMonthlyStats() {
    if (shiftOpen_) {
        throw StaffException("Thu ngân " + getId() + " đang mở ca - hãy đóng ca trước khi chốt tháng");
    }
    transactionsHandled_ = 0;
    totalCollected_ = 0;
}

void Cashier::display(std::ostream& os) const {
    os << "=============== THU NGÂN (CASHIER) ===============\n";
    Staff::display(os);                                         // phần chung của lớp cha
    os << "--------------------------------------------------\n"
       << "Quầy số          : " << counterNumber_ << "\n"
       << "Ca làm việc      : " << toString(shift_) << "\n"
       << "Trạng thái ca    : " << (shiftOpen_ ? "Đang mở ca" : "Chưa mở ca") << "\n"
       << "Số giao dịch     : " << transactionsHandled_ << "\n"
       << "Tổng tiền đã thu : " << formatMoney(totalCollected_) << "\n"
       << "Điểm đánh giá    : " << formatNumber(getPerformanceScore(), 1) << "/100 - " << getPerformanceRating() << "\n"
       << "--------------------------------------------------\n"
       << "  + Thâm niên    : " << formatMoney(calculateSeniorityBonus()) << "\n"
       << "  + Phụ cấp ca   : " << formatMoney(shiftAllowance()) << "\n"
       << "  + Hoa hồng thu : " << formatMoney(commission()) << "\n"
       << "LƯƠNG THÁNG NÀY  : " << formatMoney(calculateSalary()) << "\n"
       << "==================================================\n";
}

// #############################################################################
//  PHẦN 3 / 6 : InventoryClerk  (NHÂN VIÊN KHO)
// #############################################################################

// -----------------------------------------------------------------------------
//  3a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Nhân viên kho: nhập kho, xuất kho, kiểm kê. Chỉ ghi nhận số lượng theo mã sản phẩm
//  (không phụ thuộc class Product của module khác).
//  Cách dùng:
//      InventoryClerk* k = roster.hire<InventoryClerk>("Lê Quốc Bảo", "0987654321",
//                                                      StaffDate(10, 9, 2022), 6500000.0, StoreArea::Comics);
//      k->receiveStock("P-001", 50);
//      k->dispatchStock("P-001", 12);
//      int diff = k->auditStock("P-001", 38, 37);           // thực tế ít hơn hệ thống 1 cuốn -> diff = -1
// -----------------------------------------------------------------------------
class InventoryClerk : public Staff {                           // [KẾ THỪA]
public:
    InventoryClerk(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                   double baseSalary, StoreArea zone);

    // ----- Nghiệp vụ riêng của nhân viên kho -----
    void receiveStock(const std::string& productId, int quantity);     // nhập kho
    void dispatchStock(const std::string& productId, int quantity);    // xuất kho
    // Kiểm kê: trả về chênh lệch (thực tế - hệ thống); khác 0 thì tính là một lần kiểm kê lệch.
    int auditStock(const std::string& productId, int systemQuantity, int actualQuantity);

    // ----- Getter / setter -----
    StoreArea getZone() const { return zone_; }
    void setZone(StoreArea zone) { zone_ = zone; }
    int getItemsReceived() const { return itemsReceived_; }
    int getItemsDispatched() const { return itemsDispatched_; }
    int getAuditsDone() const { return auditsDone_; }
    int getDiscrepancies() const { return discrepancies_; }

    // ----- [ĐA HÌNH] ghi đè -----
    std::string getRole() const override;
    double calculateSalary() const override;
    std::string getDuties() const override;
    std::vector<std::string> getPermissions() const override;
    double getPerformanceScore() const override;
    void resetMonthlyStats() override;
    void display(std::ostream& os) const override;

private:
    double handlingBonus() const;          // thưởng theo số sản phẩm nhập / xuất
    double discrepancyPenalty() const;     // phạt kiểm kê lệch

    StoreArea zone_;
    int itemsReceived_;
    int itemsDispatched_;
    int auditsDone_;
    int discrepancies_;
};

// -----------------------------------------------------------------------------
//  3b. CÀI ĐẶT
// -----------------------------------------------------------------------------
namespace {
// ----------------------------- CHÍNH SÁCH NHÂN VIÊN KHO (giả lập) -------------
const double CLERK_BONUS_PER_ITEM = 500;           // thưởng 500đ cho mỗi sản phẩm nhập / xuất
const double CLERK_BONUS_MAX = 1500000;            // trần thưởng mỗi tháng
const double CLERK_DISCREPANCY_PENALTY = 100000;   // phạt 100.000đ mỗi lần kiểm kê lệch
const double CLERK_ITEM_TARGET = 400;              // chỉ tiêu 400 sản phẩm / tháng (chấm điểm)
const double CLERK_SCORE_PENALTY = 10;             // mỗi lần kiểm kê lệch trừ 10 điểm
const int CLERK_MAX_QUANTITY = 100000;             // tối đa mỗi lần nhập / xuất

void checkProductAndQuantity(const std::string& productId, int quantity) {
    if (productId.empty()) {
        throw StaffException("Mã sản phẩm không được để trống");
    }
    if (quantity <= 0 || quantity > CLERK_MAX_QUANTITY) {
        throw StaffException("Số lượng phải từ 1 đến 100000");
    }
}

void addCount(int& counter, int delta) {
    if (counter > std::numeric_limits<int>::max() - delta) {
        throw StaffException("Số liệu vượt quá giới hạn lưu trữ");   // tránh tràn số nguyên
    }
    counter += delta;
}
}  // namespace

InventoryClerk::InventoryClerk(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                               double baseSalary, StoreArea zone)
    : Staff(name, phone, hireDate, baseSalary),
      zone_(zone), itemsReceived_(0), itemsDispatched_(0), auditsDone_(0), discrepancies_(0) {
    assignId("IC");
}

void InventoryClerk::receiveStock(const std::string& productId, int quantity) {
    requireActive("nhập kho");
    checkProductAndQuantity(productId, quantity);
    addCount(itemsReceived_, quantity);
}

void InventoryClerk::dispatchStock(const std::string& productId, int quantity) {
    requireActive("xuất kho");
    checkProductAndQuantity(productId, quantity);
    addCount(itemsDispatched_, quantity);
}

int InventoryClerk::auditStock(const std::string& productId, int systemQuantity, int actualQuantity) {
    requireActive("kiểm kê");
    if (productId.empty()) {
        throw StaffException("Mã sản phẩm không được để trống");
    }
    if (systemQuantity < 0 || actualQuantity < 0) {
        throw StaffException("Số lượng kiểm kê không được âm");
    }
    ++auditsDone_;
    const int difference = actualQuantity - systemQuantity;
    if (difference != 0) {
        ++discrepancies_;
    }
    return difference;
}

double InventoryClerk::handlingBonus() const {
    const double handled = static_cast<double>(itemsReceived_) + static_cast<double>(itemsDispatched_);
    return std::min(CLERK_BONUS_MAX, handled * CLERK_BONUS_PER_ITEM);
}

double InventoryClerk::discrepancyPenalty() const {
    return discrepancies_ * CLERK_DISCREPANCY_PENALTY;
}

std::string InventoryClerk::getRole() const {
    return "Nhân viên kho (InventoryClerk)";
}

// Lương = lương cơ bản + thâm niên + thưởng nhập/xuất - phạt kiểm kê lệch (không âm)
double InventoryClerk::calculateSalary() const {
    const double total = getBaseSalary() + calculateSeniorityBonus() + handlingBonus() - discrepancyPenalty();
    return std::max(0.0, total);
}

std::string InventoryClerk::getDuties() const {
    return "Nhập kho, xuất kho, kiểm kê tồn kho và báo cáo hàng hư hỏng.";
}

std::vector<std::string> InventoryClerk::getPermissions() const {
    std::vector<std::string> list;
    list.push_back("Nhập kho");
    list.push_back("Xuất kho");
    list.push_back("Kiểm kê");
    return list;
}

double InventoryClerk::getPerformanceScore() const {
    const double handled = static_cast<double>(itemsReceived_) + static_cast<double>(itemsDispatched_);
    const double score = std::min(100.0, handled / CLERK_ITEM_TARGET * 100.0) - discrepancies_ * CLERK_SCORE_PENALTY;
    return std::max(0.0, score);
}

void InventoryClerk::resetMonthlyStats() {
    itemsReceived_ = 0;
    itemsDispatched_ = 0;
    auditsDone_ = 0;
    discrepancies_ = 0;
}

void InventoryClerk::display(std::ostream& os) const {
    os << "========== NHÂN VIÊN KHO (INVENTORY CLERK) ==========\n";
    Staff::display(os);
    os << "-----------------------------------------------------\n"
       << "Khu vực phụ trách : " << toString(zone_) << "\n"
       << "Đã nhập kho       : " << itemsReceived_ << " sản phẩm\n"
       << "Đã xuất kho       : " << itemsDispatched_ << " sản phẩm\n"
       << "Kiểm kê           : " << auditsDone_ << " lần (lệch " << discrepancies_ << " lần)\n"
       << "Điểm đánh giá     : " << formatNumber(getPerformanceScore(), 1) << "/100 - " << getPerformanceRating() << "\n"
       << "-----------------------------------------------------\n"
       << "  + Thâm niên       : " << formatMoney(calculateSeniorityBonus()) << "\n"
       << "  + Thưởng xử lý    : " << formatMoney(handlingBonus()) << "\n"
       << "  - Phạt kiểm kê lệch: " << formatMoney(discrepancyPenalty()) << "\n"
       << "LƯƠNG THÁNG NÀY   : " << formatMoney(calculateSalary()) << "\n"
       << "=====================================================\n";
}

// #############################################################################
//  PHẦN 4 / 6 : StoreManager  (QUẢN LÝ CỬA HÀNG)
// #############################################################################

// -----------------------------------------------------------------------------
//  4a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Quản lý: phân công nhóm nhân viên, duyệt giảm giá vượt quyền nhân viên bán hàng,
//  đánh giá nhân viên, theo dõi doanh thu cửa hàng.
//  Nhóm chỉ lưu MÃ nhân viên (không giữ con trỏ) nên không bao giờ bị con trỏ treo.
//  Cách dùng:
//      StoreManager* m = roster.hire<StoreManager>("Trần Thị Mai", "0912345678",
//                                                  StaffDate(1, 6, 2018), 15000000.0, 200000000.0);
//      m->assignToTeam(*cashier);
//      bool ok = m->approveDiscount(20);                 // true: trong hạn mức 30%
//      std::string rating = m->evaluate(*cashier);
// -----------------------------------------------------------------------------
class StoreManager : public Staff {                             // [KẾ THỪA]
public:
    // [ĐA HÌNH - nạp chồng hàm dựng] bản ngắn dùng hạn mức giảm giá mặc định của cửa hàng
    StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                 double baseSalary, double revenueTarget);
    StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                 double baseSalary, double revenueTarget, double discountLimitPercent);

    // ----- Nghiệp vụ riêng của quản lý -----
    void assignToTeam(const Staff& member);                     // đưa nhân viên vào nhóm quản lý
    bool removeFromTeam(const std::string& staffId);
    bool isInTeam(const std::string& staffId) const;
    std::size_t getTeamSize() const { return teamIds_.size(); }

    bool approveDiscount(double percent);                       // true nếu trong hạn mức, false nếu vượt
    void recordRevenue(double amount);                          // cộng doanh thu cửa hàng trong tháng
    std::string evaluate(const Staff& member) const;            // đánh giá nhân viên trong nhóm

    // ----- Getter -----
    double getDiscountLimit() const { return discountLimit_; }
    double getMonthlyRevenue() const { return monthlyRevenue_; }
    double getRevenueTarget() const { return revenueTarget_; }
    int getApprovedCount() const { return approvedCount_; }
    int getRejectedCount() const { return rejectedCount_; }

    // ----- [ĐA HÌNH] ghi đè -----
    std::string getRole() const override;
    double calculateSalary() const override;
    std::string getDuties() const override;
    std::vector<std::string> getPermissions() const override;
    double getPerformanceScore() const override;
    void resetMonthlyStats() override;
    void display(std::ostream& os) const override;

private:
    double teamAllowance() const;          // phụ cấp theo số nhân viên trong nhóm
    double revenueBonus() const;           // thưởng khi đạt chỉ tiêu doanh thu

    std::vector<std::string> teamIds_;     // mã các nhân viên được quản lý
    double discountLimit_;                 // hạn mức duyệt giảm giá (%)
    double revenueTarget_;                 // chỉ tiêu doanh thu tháng
    double monthlyRevenue_;                // doanh thu tháng hiện tại
    int approvedCount_;
    int rejectedCount_;
};

// -----------------------------------------------------------------------------
//  4b. CÀI ĐẶT
// -----------------------------------------------------------------------------
namespace {
// ----------------------------- CHÍNH SÁCH QUẢN LÝ (giả lập) -------------------
const double MANAGER_ALLOWANCE = 3000000;           // phụ cấp chức vụ quản lý
const double MANAGER_TEAM_ALLOWANCE = 200000;       // phụ cấp cho mỗi nhân viên trong nhóm
const double MANAGER_REVENUE_BONUS_RATE = 0.01;     // đạt chỉ tiêu: thưởng 1% doanh thu
const double MANAGER_DEFAULT_DISCOUNT_LIMIT = 30;   // hạn mức duyệt giảm giá mặc định (%) - khớp mức tối đa của đơn mua
const std::size_t MANAGER_MAX_TEAM = 20;            // một quản lý tối đa 20 nhân viên
}  // namespace

StoreManager::StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                           double baseSalary, double revenueTarget)
    : StoreManager(name, phone, hireDate, baseSalary, revenueTarget, MANAGER_DEFAULT_DISCOUNT_LIMIT) {}

StoreManager::StoreManager(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                           double baseSalary, double revenueTarget, double discountLimitPercent)
    : Staff(name, phone, hireDate, baseSalary),
      teamIds_(), discountLimit_(discountLimitPercent), revenueTarget_(revenueTarget),
      monthlyRevenue_(0), approvedCount_(0), rejectedCount_(0) {
    if (!(discountLimitPercent > 0 && discountLimitPercent <= 100)) {
        throw StaffException("Hạn mức giảm giá phải trong khoảng (0%, 100%]");
    }
    if (!(revenueTarget > 0)) {
        throw StaffException("Chỉ tiêu doanh thu phải lớn hơn 0");
    }
    assignId("SM");
}

void StoreManager::assignToTeam(const Staff& member) {
    requireActive("phân công nhóm");
    if (member.getId() == getId()) {
        throw StaffException("Quản lý không thể tự đưa mình vào nhóm");
    }
    // [ĐA HÌNH] RTTI: kiểm tra KIỂU THẬT của đối tượng lúc chạy, dù được truyền vào dưới dạng Staff&
    if (dynamic_cast<const StoreManager*>(&member) != nullptr) {
        throw StaffException("Không thể đưa quản lý khác (" + member.getId() + ") vào nhóm");
    }
    if (!member.isActive()) {
        throw StaffException("Nhân viên " + member.getId() + " không còn làm việc nên không thể phân công");
    }
    if (isInTeam(member.getId())) {
        throw StaffException("Nhân viên " + member.getId() + " đã thuộc nhóm này");
    }
    if (teamIds_.size() >= MANAGER_MAX_TEAM) {
        throw StaffException("Nhóm đã đủ số nhân viên tối đa");
    }
    teamIds_.push_back(member.getId());
}

bool StoreManager::removeFromTeam(const std::string& staffId) {
    const std::vector<std::string>::iterator it = std::find(teamIds_.begin(), teamIds_.end(), staffId);
    if (it == teamIds_.end()) {
        return false;
    }
    teamIds_.erase(it);
    return true;
}

bool StoreManager::isInTeam(const std::string& staffId) const {
    return std::find(teamIds_.begin(), teamIds_.end(), staffId) != teamIds_.end();
}

bool StoreManager::approveDiscount(double percent) {
    requireActive("duyệt giảm giá");
    if (!(percent > 0 && percent <= 100)) {
        throw StaffException("Mức giảm giá phải trong khoảng (0%, 100%]");
    }
    if (percent <= discountLimit_) {
        ++approvedCount_;
        return true;
    }
    ++rejectedCount_;
    return false;
}

void StoreManager::recordRevenue(double amount) {
    requireActive("ghi nhận doanh thu");
    if (!(amount > 0)) {
        throw StaffException("Doanh thu phải lớn hơn 0");
    }
    monthlyRevenue_ += amount;
}

std::string StoreManager::evaluate(const Staff& member) const {
    if (!isInTeam(member.getId())) {
        throw StaffException("Nhân viên " + member.getId() + " không thuộc nhóm của quản lý " + getId());
    }
    std::ostringstream oss;
    // [ĐA HÌNH] cùng một đoạn code nhưng mỗi chức vụ tự chấm điểm theo cách riêng
    oss << member.getName() << " - " << member.getRole() << ": "
        << formatNumber(member.getPerformanceScore(), 1) << "/100 - " << member.getPerformanceRating();
    return oss.str();
}

double StoreManager::teamAllowance() const {
    return static_cast<double>(teamIds_.size()) * MANAGER_TEAM_ALLOWANCE;
}

double StoreManager::revenueBonus() const {
    return monthlyRevenue_ >= revenueTarget_ ? roundMoney(monthlyRevenue_ * MANAGER_REVENUE_BONUS_RATE) : 0.0;
}

std::string StoreManager::getRole() const {
    return "Quản lý cửa hàng (StoreManager)";
}

// Lương = lương cơ bản + thâm niên + phụ cấp quản lý + phụ cấp nhóm + thưởng doanh thu
double StoreManager::calculateSalary() const {
    return getBaseSalary() + calculateSeniorityBonus() + MANAGER_ALLOWANCE + teamAllowance() + revenueBonus();
}

std::string StoreManager::getDuties() const {
    return "Điều hành cửa hàng, duyệt giảm giá, phân công và đánh giá nhân viên, theo dõi doanh thu.";
}

std::vector<std::string> StoreManager::getPermissions() const {
    std::vector<std::string> list;
    list.push_back("Duyệt giảm giá");
    list.push_back("Quản lý nhóm nhân viên");
    list.push_back("Đánh giá nhân viên");
    list.push_back("Xem báo cáo doanh thu");
    return list;
}

double StoreManager::getPerformanceScore() const {
    return std::min(100.0, monthlyRevenue_ / revenueTarget_ * 100.0);
}

void StoreManager::resetMonthlyStats() {
    monthlyRevenue_ = 0;
    approvedCount_ = 0;
    rejectedCount_ = 0;
}

void StoreManager::display(std::ostream& os) const {
    os << "========== QUẢN LÝ CỬA HÀNG (STORE MANAGER) ==========\n";
    Staff::display(os);
    os << "------------------------------------------------------\n"
       << "Nhân viên trong nhóm : " << teamIds_.size() << "\n"
       << "Hạn mức duyệt giảm   : " << formatNumber(discountLimit_, 0) << "%\n"
       << "Đã duyệt / từ chối   : " << approvedCount_ << " / " << rejectedCount_ << "\n"
       << "Doanh thu tháng      : " << formatMoney(monthlyRevenue_) << " (chỉ tiêu " << formatMoney(revenueTarget_) << ")\n"
       << "Điểm đánh giá        : " << formatNumber(getPerformanceScore(), 1) << "/100 - " << getPerformanceRating() << "\n"
       << "------------------------------------------------------\n"
       << "  + Thâm niên        : " << formatMoney(calculateSeniorityBonus()) << "\n"
       << "  + Phụ cấp quản lý  : " << formatMoney(MANAGER_ALLOWANCE) << "\n"
       << "  + Phụ cấp nhóm     : " << formatMoney(teamAllowance()) << "\n"
       << "  + Thưởng doanh thu : " << formatMoney(revenueBonus()) << "\n"
       << "LƯƠNG THÁNG NÀY      : " << formatMoney(calculateSalary()) << "\n"
       << "======================================================\n";
}

// #############################################################################
//  PHẦN 5 / 6 : SalesAssistant  (NHÂN VIÊN BÁN HÀNG)
// #############################################################################

// -----------------------------------------------------------------------------
//  5a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Nhân viên bán hàng: tư vấn, lên đơn, ghi nhận doanh số. Tự giảm giá được tối đa 5%;
//  giảm nhiều hơn phải có quản lý (StoreManager) duyệt.
//  Cách dùng:
//      SalesAssistant* s = roster.hire<SalesAssistant>("Phạm Thu Hà", "0933445566", StaffDate(5, 1, 2023),
//                                                      6000000.0, StoreArea::Boardgames, 30000000.0);
//      s->recordSale(450000);                         // bán không giảm giá
//      s->recordSale(300000, 3);                      // tự giảm 3%
//      s->recordSale(1000000, 20, manager);           // giảm 20% -> cần quản lý duyệt
// -----------------------------------------------------------------------------
class SalesAssistant : public Staff {                           // [KẾ THỪA]
public:
    SalesAssistant(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                   double baseSalary, StoreArea area, double salesTarget);

    // ----- Nghiệp vụ riêng của nhân viên bán hàng -----
    // [ĐA HÌNH - nạp chồng hàm] trả về doanh số thực thu (sau giảm giá)
    double recordSale(double amount);                                                   // không giảm giá
    double recordSale(double amount, double discountPercent, StoreManager* approver = nullptr);  // có giảm giá

    // ----- Getter / setter -----
    StoreArea getArea() const { return area_; }
    void setArea(StoreArea area) { area_ = area; }
    double getSalesTarget() const { return salesTarget_; }
    void setSalesTarget(double salesTarget);
    double getTotalSales() const { return totalSales_; }
    int getCustomersServed() const { return customersServed_; }
    double getSalesProgress() const;                            // % chỉ tiêu đã đạt

    // ----- [ĐA HÌNH] ghi đè -----
    std::string getRole() const override;
    double calculateSalary() const override;
    std::string getDuties() const override;
    std::vector<std::string> getPermissions() const override;
    double getPerformanceScore() const override;
    void resetMonthlyStats() override;
    void display(std::ostream& os) const override;

private:
    double commission() const;             // hoa hồng theo doanh số
    double targetBonus() const;            // thưởng khi đạt chỉ tiêu

    StoreArea area_;
    double salesTarget_;
    double totalSales_;
    int customersServed_;
};

// -----------------------------------------------------------------------------
//  5b. CÀI ĐẶT
// -----------------------------------------------------------------------------
namespace {
// ----------------------------- CHÍNH SÁCH BÁN HÀNG (giả lập) ------------------
const double SALES_COMMISSION_RATE = 0.03;         // hoa hồng 3% doanh số
const double SALES_TARGET_BONUS = 500000;          // đạt chỉ tiêu: thưởng 500.000đ
const double SALES_SELF_DISCOUNT_LIMIT = 5;        // tự giảm giá tối đa 5% (hơn nữa phải có quản lý duyệt)
const double SALES_MIN_TARGET = 1000000;           // chỉ tiêu doanh số tối thiểu hợp lệ
}  // namespace

SalesAssistant::SalesAssistant(const std::string& name, const std::string& phone, const StaffDate& hireDate,
                               double baseSalary, StoreArea area, double salesTarget)
    : Staff(name, phone, hireDate, baseSalary),
      area_(area), salesTarget_(SALES_MIN_TARGET), totalSales_(0), customersServed_(0) {
    setSalesTarget(salesTarget);
    assignId("SA");
}

void SalesAssistant::setSalesTarget(double salesTarget) {
    if (!(salesTarget >= SALES_MIN_TARGET)) {
        throw StaffException("Chỉ tiêu doanh số tối thiểu là " + formatMoney(SALES_MIN_TARGET));
    }
    salesTarget_ = salesTarget;
}

double SalesAssistant::recordSale(double amount) {
    return recordSale(amount, 0.0, nullptr);
}

double SalesAssistant::recordSale(double amount, double discountPercent, StoreManager* approver) {
    requireActive("ghi nhận bán hàng");
    if (!(amount > 0)) {
        throw StaffException("Giá trị đơn hàng phải lớn hơn 0");
    }
    if (!(discountPercent >= 0 && discountPercent <= 100)) {
        throw StaffException("Mức giảm giá phải từ 0% đến 100%");
    }
    if (discountPercent > SALES_SELF_DISCOUNT_LIMIT) {
        // vượt quyền của nhân viên bán hàng -> cần quản lý duyệt (liên kết giữa 2 lớp con)
        if (approver == nullptr) {
            throw StaffException("Giảm giá " + formatNumber(discountPercent, 0) + "% vượt quyền nhân viên (tối đa " +
                                 formatNumber(SALES_SELF_DISCOUNT_LIMIT, 0) + "%) - cần quản lý duyệt");
        }
        if (!approver->approveDiscount(discountPercent)) {
            throw StaffException("Quản lý " + approver->getId() + " từ chối mức giảm giá " +
                                 formatNumber(discountPercent, 0) + "%");
        }
    }
    const double net = roundMoney(amount * (100.0 - discountPercent) / 100.0);
    totalSales_ += net;
    ++customersServed_;
    return net;
}

double SalesAssistant::getSalesProgress() const {
    return totalSales_ / salesTarget_ * 100.0;
}

double SalesAssistant::commission() const {
    return roundMoney(totalSales_ * SALES_COMMISSION_RATE);
}

double SalesAssistant::targetBonus() const {
    return totalSales_ >= salesTarget_ ? SALES_TARGET_BONUS : 0.0;
}

std::string SalesAssistant::getRole() const {
    return "Nhân viên bán hàng (SalesAssistant)";
}

// Lương = lương cơ bản + thâm niên + hoa hồng doanh số + thưởng đạt chỉ tiêu
double SalesAssistant::calculateSalary() const {
    return getBaseSalary() + calculateSeniorityBonus() + commission() + targetBonus();
}

std::string SalesAssistant::getDuties() const {
    return "Tư vấn truyện / boardgame, lên đơn bán và cho thuê, chăm sóc khách hàng.";
}

std::vector<std::string> SalesAssistant::getPermissions() const {
    std::vector<std::string> list;
    list.push_back("Tư vấn khách hàng");
    list.push_back("Lên đơn bán/thuê");
    list.push_back("Giảm giá trong hạn mức");
    return list;
}

double SalesAssistant::getPerformanceScore() const {
    return std::min(100.0, getSalesProgress());
}

void SalesAssistant::resetMonthlyStats() {
    totalSales_ = 0;
    customersServed_ = 0;
}

void SalesAssistant::display(std::ostream& os) const {
    os << "======== NHÂN VIÊN BÁN HÀNG (SALES ASSISTANT) ========\n";
    Staff::display(os);
    os << "------------------------------------------------------\n"
       << "Khu vực phụ trách : " << toString(area_) << "\n"
       << "Chỉ tiêu doanh số : " << formatMoney(salesTarget_) << "\n"
       << "Doanh số tháng    : " << formatMoney(totalSales_) << " (" << formatNumber(getSalesProgress(), 1) << "%)\n"
       << "Khách đã phục vụ  : " << customersServed_ << "\n"
       << "Điểm đánh giá     : " << formatNumber(getPerformanceScore(), 1) << "/100 - " << getPerformanceRating() << "\n"
       << "------------------------------------------------------\n"
       << "  + Thâm niên       : " << formatMoney(calculateSeniorityBonus()) << "\n"
       << "  + Hoa hồng        : " << formatMoney(commission()) << "\n"
       << "  + Thưởng chỉ tiêu : " << formatMoney(targetBonus()) << "\n"
       << "LƯƠNG THÁNG NÀY   : " << formatMoney(calculateSalary()) << "\n"
       << "======================================================\n";
}

// #############################################################################
//  PHẦN 6 / 6 : StaffRoster  (DANH SÁCH NHÂN SỰ - lớp quản lý tập hợp)
// #############################################################################

// -----------------------------------------------------------------------------
//  6a. KHAI BÁO
// -----------------------------------------------------------------------------
//  Giữ toàn bộ nhân viên trong một vector<unique_ptr<Staff>>: MỘT danh sách chứa đủ 4 loại
//  nhân viên. Đây là nơi thể hiện rõ nhất tính ĐA HÌNH: chỉ cần gọi calculateSalary() /
//  display() qua Staff, đúng hàm của từng chức vụ sẽ được chạy.
//  Roster SỞ HỮU các nhân viên: tự giải phóng bộ nhớ khi hủy (không cần delete).
// -----------------------------------------------------------------------------
class StaffRoster {
public:
    StaffRoster() {}
    StaffRoster(const StaffRoster&) = delete;
    StaffRoster& operator=(const StaffRoster&) = delete;

    // Tạo nhân viên loại T (Cashier, InventoryClerk, ...) ngay trong danh sách và trả về con trỏ
    // đúng kiểu T để gọi hàm riêng của chức vụ đó. T bắt buộc kế thừa Staff.
    template <class T, class... Args>
    T* hire(Args&&... args) {
        static_assert(std::is_base_of<Staff, T>::value, "T phải kế thừa từ Staff");
        static_assert(!std::is_abstract<T>::value, "Không thể tuyển một nhân viên thuộc lớp trừu tượng");
        std::unique_ptr<T> created(new T(std::forward<Args>(args)...));   // hàm dựng ném lỗi -> không thêm gì
        T* raw = created.get();
        staff_.push_back(std::move(created));
        return raw;
    }

    Staff* add(std::unique_ptr<Staff> staff);                  // thêm nhân viên đã tạo sẵn
    bool remove(const std::string& staffId);                   // xóa khỏi danh sách (giải phóng đối tượng)

    // ----- Tìm kiếm -----
    Staff* findById(const std::string& staffId) const;         // nullptr nếu không có
    std::vector<Staff*> getAll() const;                        // toàn bộ nhân viên (theo thứ tự tuyển)
    std::vector<Staff*> findByRole(const std::string& roleKeyword) const;
    std::vector<Staff*> findByName(const std::string& keyword) const;
    std::vector<Staff*> findByPermission(const std::string& permission) const;

    std::size_t size() const { return staff_.size(); }
    bool empty() const { return staff_.empty(); }

    // ----- Báo cáo (đều chạy ĐA HÌNH qua con trỏ Staff) -----
    double calculateTotalPayroll() const;                      // quỹ lương của nhân viên đang làm việc
    void displayAll(std::ostream& os = std::cout) const;
    void printPayrollReport(std::ostream& os = std::cout) const;
    void printPerformanceRanking(std::ostream& os = std::cout) const;

    // Chốt tháng: xóa số liệu tháng của mọi nhân viên. Trả về mã những nhân viên chưa chốt được
    // (vd thu ngân còn đang mở ca).
    std::vector<std::string> resetMonthlyStats();

private:
    std::vector<std::unique_ptr<Staff> > staff_;
};

// -----------------------------------------------------------------------------
//  6b. CÀI ĐẶT
// -----------------------------------------------------------------------------
namespace {
std::string lowerAscii(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(r[i]);
        if (c < 128) {
            r[i] = static_cast<char>(std::tolower(c));
        }
    }
    return r;
}
}  // namespace

Staff* StaffRoster::add(std::unique_ptr<Staff> staff) {
    if (!staff) {
        throw StaffException("Nhân viên không hợp lệ (con trỏ rỗng)");
    }
    if (staff->getId().empty()) {
        throw StaffException("Nhân viên chưa được cấp mã");
    }
    if (findById(staff->getId()) != nullptr) {
        throw StaffException("Mã nhân viên " + staff->getId() + " đã tồn tại trong danh sách");
    }
    Staff* raw = staff.get();
    staff_.push_back(std::move(staff));
    return raw;
}

bool StaffRoster::remove(const std::string& staffId) {
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (staff_[i]->getId() == staffId) {
            staff_.erase(staff_.begin() + static_cast<std::ptrdiff_t>(i));   // unique_ptr tự delete
            return true;
        }
    }
    return false;
}

std::vector<Staff*> StaffRoster::getAll() const {
    std::vector<Staff*> result;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        result.push_back(staff_[i].get());
    }
    return result;
}

Staff* StaffRoster::findById(const std::string& staffId) const {
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (staff_[i]->getId() == staffId) {
            return staff_[i].get();
        }
    }
    return nullptr;
}

std::vector<Staff*> StaffRoster::findByRole(const std::string& roleKeyword) const {
    std::vector<Staff*> result;
    const std::string key = lowerAscii(roleKeyword);
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (lowerAscii(staff_[i]->getRole()).find(key) != std::string::npos) {   // [ĐA HÌNH] getRole() ảo
            result.push_back(staff_[i].get());
        }
    }
    return result;
}

std::vector<Staff*> StaffRoster::findByName(const std::string& keyword) const {
    std::vector<Staff*> result;
    const std::string key = lowerAscii(keyword);
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (lowerAscii(staff_[i]->getName()).find(key) != std::string::npos) {
            result.push_back(staff_[i].get());
        }
    }
    return result;
}

std::vector<Staff*> StaffRoster::findByPermission(const std::string& permission) const {
    std::vector<Staff*> result;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (staff_[i]->hasPermission(permission)) {
            result.push_back(staff_[i].get());
        }
    }
    return result;
}

double StaffRoster::calculateTotalPayroll() const {
    double total = 0;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (staff_[i]->isActive()) {
            total += staff_[i]->calculateSalary();    // [ĐA HÌNH] mỗi chức vụ tính lương một kiểu
        }
    }
    return total;
}

void StaffRoster::displayAll(std::ostream& os) const {
    if (staff_.empty()) {
        os << "(Danh sách nhân viên trống)\n";
        return;
    }
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        os << *staff_[i] << "\n";                      // [ĐA HÌNH] operator<< -> display() của đúng loại
    }
}

void StaffRoster::printPayrollReport(std::ostream& os) const {
    os << "==================== BẢNG LƯƠNG THÁNG ====================\n";
    int paid = 0;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        const Staff& s = *staff_[i];
        os << (i + 1) << ". " << s.getId() << " | " << s.getRole() << " | " << s.getName() << "\n";
        if (s.isActive()) {
            os << "     Lương: " << Staff::formatMoney(s.calculateSalary()) << "\n";
            ++paid;
        } else {
            os << "     (" << toString(s.getStatus()) << " - không tính lương)\n";
        }
    }
    os << "----------------------------------------------------------\n"
       << "TỔNG QUỸ LƯƠNG (" << paid << " nhân viên): " << Staff::formatMoney(calculateTotalPayroll()) << "\n"
       << "==========================================================\n";
}

void StaffRoster::printPerformanceRanking(std::ostream& os) const {
    std::vector<const Staff*> list;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        if (staff_[i]->isActive()) {
            list.push_back(staff_[i].get());
        }
    }
    std::stable_sort(list.begin(), list.end(), [](const Staff* a, const Staff* b) {
        return a->getPerformanceScore() > b->getPerformanceScore();       // [ĐA HÌNH] điểm do từng chức vụ chấm
    });
    os << "============ XẾP HẠNG HIỆU QUẢ LÀM VIỆC ============\n";
    for (std::size_t i = 0; i < list.size(); ++i) {
        os << (i + 1) << ". " << list[i]->getName() << " - " << list[i]->getRole() << ": "
           << formatNumber(list[i]->getPerformanceScore(), 1) << "/100 (" << list[i]->getPerformanceRating() << ")\n";
    }
    os << "====================================================\n";
}

std::vector<std::string> StaffRoster::resetMonthlyStats() {
    std::vector<std::string> failed;
    for (std::size_t i = 0; i < staff_.size(); ++i) {
        try {
            staff_[i]->resetMonthlyStats();            // [ĐA HÌNH] mỗi chức vụ xóa đúng số liệu của mình
        } catch (const StaffException&) {
            failed.push_back(staff_[i]->getId());
        }
    }
    return failed;
}

// #############################################################################
//  DEMO: hàm main() minh họa 4 tính chất OOP  (tắt bằng -DSTAFF_NO_MAIN khi ghép project)
// #############################################################################
#ifndef STAFF_NO_MAIN

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
void section(const std::string& title) {
    std::cout << "\n########## " << title << " ##########\n";
}

// Chạy một thao tác có thể ném lỗi và in kết quả: dùng để minh họa kiểm tra dữ liệu.
template <class F>
void attempt(const std::string& what, F action) {
    try {
        action();
        std::cout << "  [OK]  " << what << "\n";
    } catch (const StaffException& e) {
        std::cout << "  [LỖI] " << what << "\n        -> " << e.what() << "\n";
    }
}
}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // hiển thị đúng tiếng Việt trên console Windows
#endif

    StaffRoster roster;

    // ------------------------------------------------------------------ 1. KẾ THỪA
    section("1. KẾ THỪA: 4 chức vụ cùng là Staff, dùng chung mã / họ tên / lương cơ bản");
    StoreManager* manager = roster.hire<StoreManager>("Trần Thị Mai", "0912345678", StaffDate(1, 6, 2018), 15000000.0, 200000000.0);
    StoreManager* deputy = roster.hire<StoreManager>("Đặng Văn Long", "0966123123", StaffDate(12, 4, 2020), 12000000.0, 100000000.0);
    Cashier* cashier = roster.hire<Cashier>("Nguyễn Văn An", "0901234567", StaffDate(15, 3, 2021), 7000000.0, 1, ShiftType::Afternoon);
    InventoryClerk* clerk = roster.hire<InventoryClerk>("Lê Quốc Bảo", "0987654321", StaffDate(10, 9, 2022), 6500000.0, StoreArea::Comics);
    SalesAssistant* seller = roster.hire<SalesAssistant>("Phạm Thu Hà", "0933445566", StaffDate(5, 1, 2023), 6000000.0, StoreArea::Boardgames, 30000000.0);
    SalesAssistant* seller2 = roster.hire<SalesAssistant>("Võ Minh Khoa", "0977889900", StaffDate(20, 7, 2024), 5500000.0, StoreArea::Comics, 25000000.0);
    std::cout << "Đã tuyển " << roster.size() << " nhân viên: " << manager->getId() << ", " << deputy->getId() << ", "
              << cashier->getId() << ", " << clerk->getId() << ", " << seller->getId() << ", " << seller2->getId() << "\n";

    // ------------------------------------------------------------------ 2. ĐÓNG GÓI
    section("2. ĐÓNG GÓI: dữ liệu private, chỉ đổi được qua setter có kiểm tra");
    attempt("Đổi số điện thoại sai định dạng", [&] { cashier->setPhone("12345"); });
    attempt("Đặt lương cơ bản 1.000.000 (thấp hơn mức tối thiểu)", [&] { cashier->setBaseSalary(1000000); });
    attempt("Tuyển thu ngân vào quầy số 99", [&] { roster.hire<Cashier>("Hoàng Anh", "0905050505", StaffDate(1, 1, 2024), 7000000.0, 99, ShiftType::Morning); });
    attempt("Tuyển nhân viên có ngày vào làm 31/02/2023", [&] { roster.hire<Cashier>("Hoàng Anh", "0905050505", StaffDate(31, 2, 2023), 7000000.0, 2, ShiftType::Morning); });
    attempt("Đổi họ tên hợp lệ", [&] { cashier->setName("  Nguyễn Văn An  "); });
    std::cout << "  Tên sau khi chuẩn hóa: \"" << cashier->getName() << "\"\n";
    // cashier->totalCollected_ = 1e9;   // LỖI BIÊN DỊCH: totalCollected_ là private, không thể gian lận từ bên ngoài
    // cashier->staffId_ = "CA-9999";    // LỖI BIÊN DỊCH: dữ liệu private của lớp cha cũng không chạm được
    // Hai lần tuyển lỗi ở trên không làm mất số mã (mã được cấp sau khi kiểm tra xong):
    InventoryClerk* clerk2 = roster.hire<InventoryClerk>("Bùi Thanh Tùng", "0944556677", StaffDate(2, 2, 2024), 6200000.0, StoreArea::Boardgames);
    std::cout << "  Nhân viên kho kế tiếp nhận mã " << clerk2->getId() << " (liên tục, không bị nhảy số)\n";

    // ------------------------------------------------------------------ 3. TRỪU TƯỢNG
    section("3. TRỪU TƯỢNG: Staff chỉ nêu 'phải làm gì', từng chức vụ quyết định 'làm thế nào'");
    // Staff s;                 // LỖI BIÊN DỊCH: Staff có hàm thuần ảo nên là lớp trừu tượng
    // Staff* p = new Staff(...) // LỖI BIÊN DỊCH tương tự
    const Staff* roles[] = {manager, cashier, clerk, seller};
    for (std::size_t i = 0; i < 4; ++i) {
        std::cout << "- " << roles[i]->getRole() << "\n    Nhiệm vụ: " << roles[i]->getDuties() << "\n";
    }

    // ------------------------------------------------------------------ 4. ĐA HÌNH
    section("4. ĐA HÌNH: cùng gọi qua Staff*, mỗi chức vụ chạy hàm của riêng mình");
    cashier->openShift();
    attempt("Thu ngân thanh toán PT-0001 (250.000)", [&] { cashier->processPayment("PT-0001", 250000); });
    double change = 0;
    attempt("Thu ngân thanh toán RT-0001 (120.000, khách đưa 150.000)", [&] { change = cashier->processPayment("RT-0001", 120000, 150000); });
    std::cout << "  Tiền thối: " << Staff::formatMoney(change) << "\n";
    attempt("Thu ngân đóng ca", [&] { std::cout << "  Đã thu trong ca: " << Staff::formatMoney(cashier->closeShift()) << "\n"; });
    attempt("Thu ngân thanh toán khi chưa mở ca", [&] { cashier->processPayment("PT-0002", 99000); });

    clerk->receiveStock("P-001", 250);
    clerk->dispatchStock("P-001", 90);
    std::cout << "  Kiểm kê P-001: chênh lệch " << clerk->auditStock("P-001", 160, 159) << "\n";

    seller->recordSale(450000);
    seller->recordSale(300000, 3);
    attempt("Bán hàng giảm 20% khi chưa có quản lý duyệt", [&] { seller->recordSale(1000000, 20); });
    attempt("Bán hàng giảm 20% có quản lý duyệt", [&] { std::cout << "  Doanh số ghi nhận: " << Staff::formatMoney(seller->recordSale(1000000, 20, manager)) << "\n"; });
    attempt("Bán hàng giảm 35% (vượt hạn mức quản lý)", [&] { seller->recordSale(500000, 35, manager); });
    seller2->recordSale(26000000);
    manager->recordRevenue(210000000);

    // MỘT vòng lặp duy nhất qua Staff*, nhưng mỗi chức vụ tính lương theo công thức riêng:
    std::cout << "\n-- Lương tạm tính của từng người (gọi calculateSalary() qua con trỏ Staff*) --\n";
    const std::vector<Staff*> everyone = roster.getAll();
    for (std::size_t i = 0; i < everyone.size(); ++i) {
        std::cout << "  " << everyone[i]->getId() << " | " << everyone[i]->getRole() << " | "
                  << Staff::formatMoney(everyone[i]->calculateSalary()) << "\n";
    }

    // ------------------------------------------------------------------ 5. Phối hợp giữa các lớp
    section("5. Phối hợp: quản lý phân công nhóm và đánh giá nhân viên");
    attempt("Quản lý đưa thu ngân vào nhóm", [&] { manager->assignToTeam(*cashier); });
    attempt("Quản lý đưa nhân viên kho vào nhóm", [&] { manager->assignToTeam(*clerk); });
    attempt("Quản lý đưa 2 nhân viên bán hàng vào nhóm", [&] { manager->assignToTeam(*seller); manager->assignToTeam(*seller2); });
    attempt("Quản lý đưa chính mình vào nhóm", [&] { manager->assignToTeam(*manager); });
    attempt("Quản lý đưa quản lý khác vào nhóm (kiểm tra kiểu bằng dynamic_cast)", [&] { manager->assignToTeam(*deputy); });
    std::cout << "  Nhóm của " << manager->getName() << " hiện có " << manager->getTeamSize() << " nhân viên\n";
    const Staff* team[] = {cashier, clerk, seller, seller2};
    for (std::size_t i = 0; i < 4; ++i) {
        std::cout << "  * " << manager->evaluate(*team[i]) << "\n";
    }

    std::cout << "\n-- Thông tin chi tiết (mỗi loại tự in phần riêng của mình qua operator<<) --\n";
    const Staff* sample[] = {cashier, clerk, seller, manager};
    for (std::size_t i = 0; i < 4; ++i) {
        std::cout << *sample[i] << "\n";
    }

    // ------------------------------------------------------------------ 6. Báo cáo
    section("6. Báo cáo của StaffRoster");
    seller2->changeStatus(StaffStatus::OnLeave);
    std::cout << "(" << seller2->getName() << " chuyển sang nghỉ phép)\n\n";
    roster.printPayrollReport();
    std::cout << "\n";
    roster.printPerformanceRanking();

    std::cout << "\nNhững người có quyền duyệt giảm giá:";
    const std::vector<Staff*> approvers = roster.findByPermission("Duyệt giảm giá");
    for (std::size_t i = 0; i < approvers.size(); ++i) {
        std::cout << " " << approvers[i]->getName();
    }
    std::cout << "\nTìm theo chức vụ \"cashier\": " << roster.findByRole("cashier").size() << " người; "
              << "tìm theo tên \"khoa\": " << roster.findByName("khoa").size() << " người\n";

    // Muốn dùng hàm RIÊNG của một chức vụ khi đang cầm Staff* thì ép kiểu an toàn bằng dynamic_cast
    std::cout << "\nThu ngân trong danh sách:";
    for (std::size_t i = 0; i < everyone.size(); ++i) {
        if (const Cashier* c = dynamic_cast<const Cashier*>(everyone[i])) {
            std::cout << " " << c->getName() << " (quầy " << c->getCounterNumber() << ", đã xử lý " << c->getTransactionsHandled() << " giao dịch)";
        }
    }
    std::cout << "\n";

    // ------------------------------------------------------------------ 7. Chốt tháng
    section("7. Chốt tháng: mỗi chức vụ xóa đúng số liệu của mình");
    cashier->openShift();
    std::vector<std::string> failed = roster.resetMonthlyStats();
    std::cout << "Chưa chốt được: ";
    for (std::size_t i = 0; i < failed.size(); ++i) {
        std::cout << failed[i] << " ";
    }
    std::cout << "(thu ngân còn mở ca)\n";
    cashier->closeShift();
    failed = roster.resetMonthlyStats();
    std::cout << "Sau khi đóng ca, số nhân viên chưa chốt được: " << failed.size() << "\n";
    return 0;
}
#endif  // STAFF_NO_MAIN

#endif  // STAFF_MANAGEMENT_CPP
