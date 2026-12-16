#include "staff.h"
#include <cmath>
#include <ctime>
#include <exception>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>

#if defined(_WIN32) && !defined(STAFF_NO_MAIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

namespace {
    constexpr size_t STAFF_MAX_NAME_BYTES = 100;
    constexpr size_t STAFF_PHONE_LENGTH = 10;
    constexpr int CASHIER_MAX_COUNTER = 10;
    constexpr double SALES_MIN_TARGET = 1000000;

    string trimmed(const string& text) {
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == string::npos) return "";
        return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
    }

    bool validPhone(const string& phone) {
        return phone.size() == STAFF_PHONE_LENGTH && phone[0] == '0'
            && phone.find_first_not_of("0123456789") == string::npos;
    }

    string lowerAscii(string text) {
        for (char& c : text) {
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        }
        return text;
    }

    void checkMoneyValue(double amount) {
        const double limit = static_cast<double>((numeric_limits<long long>::max)());
        if (!isfinite(amount) || amount <= -limit || amount >= limit)
            throw StaffException("Số tiền phải hữu hạn và nằm trong giới hạn lưu trữ");
    }

    void validate(ShiftType shift) {
        if (shift != ShiftType::Morning && shift != ShiftType::Afternoon && shift != ShiftType::Evening)
            throw StaffException("Ca làm việc không hợp lệ");
    }

    void validate(StoreArea area) {
        if (area != StoreArea::Comics && area != StoreArea::Boardgames && area != StoreArea::General)
            throw StaffException("Khu vực làm việc không hợp lệ");
    }
}

string toString(ShiftType shift) {
    switch (shift) {
    case ShiftType::Morning:   return "Ca sáng (7h-12h)";
    case ShiftType::Afternoon: return "Ca chiều (12h-17h)";
    case ShiftType::Evening:   return "Ca tối (17h-22h)";
    }
    return "Không xác định";
}

string toString(StoreArea area) {
    switch (area) {
    case StoreArea::Comics:     return "Truyện tranh";
    case StoreArea::Boardgames: return "Boardgame";
    case StoreArea::General:    return "Tổng hợp";
    }
    return "Không xác định";
}

StaffDate::StaffDate(int day, int month, int year) : day_(day), month_(month), year_(year) {
    if (year < 1900 || year > 2100)
        throw StaffException("Năm không hợp lệ (chỉ nhận từ 1900 đến 2100)");
    if (month < 1 || month > 12)
        throw StaffException("Tháng không hợp lệ (phải từ 1 đến 12)");
    if (day < 1 || day > daysInMonth(month, year))
        throw StaffException("Ngày không hợp lệ: tháng này không có ngày " + to_string(day));
}

bool StaffDate::isLeap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int StaffDate::daysInMonth(int month, int year) {
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return month == 2 && isLeap(year) ? 29 : days[month - 1];
}

StaffDate StaffDate::today() {
    time_t now = time(nullptr);
    tm t{};
#ifdef _MSC_VER
    if (localtime_s(&t, &now) != 0)
        throw StaffException("Không đọc được ngày hiện tại của hệ thống");
#else
    const tm* p = localtime(&now);
    if (!p) throw StaffException("Không đọc được ngày hiện tại của hệ thống");
    t = *p;
#endif
    return StaffDate(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
}

string StaffDate::format() const {
    ostringstream os;
    os << setfill('0') << setw(2) << day_ << '/' << setw(2) << month_ << '/' << setw(4) << year_;
    return os.str();
}

bool StaffDate::operator<(const StaffDate& other) const {
    if (year_ != other.year_) return year_ < other.year_;
    if (month_ != other.month_) return month_ < other.month_;
    return day_ < other.day_;
}

bool StaffDate::operator==(const StaffDate& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

Staff::Staff(const string& name, const string& phone, const StaffDate& date, double salary)
    : hireDate_(date), baseSalary_(0) {
    setName(name);
    setPhone(phone);
    setBaseSalary(salary);
    if (StaffDate::today() < date) throw StaffException("Ngày vào làm không được ở tương lai");
}

void Staff::setName(const string& name) {
    const string value = trimmed(name);
    if (value.empty() || value.size() > STAFF_MAX_NAME_BYTES)
        throw StaffException("Họ tên không được trống và không quá 100 byte UTF-8");
    name_ = value;
}

void Staff::setPhone(const string& phone) {
    if (!validPhone(phone))
        throw StaffException("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0");
    phone_ = phone;
}

void Staff::setBaseSalary(double salary) {
    // [OOP] Đóng gói: chỉ cập nhật biến private khi mức lương hợp lệ.
    checkMoneyValue(salary);
    if (salary < 0) throw StaffException("Lương cơ bản không được âm");
    baseSalary_ = salary;
}

void Staff::assignId(const string& prefix) {
    static map<string, int> staffCounters;
    if (!staffId_.empty()) throw StaffException("Nhân viên đã được cấp mã");
    int& counter = staffCounters[prefix];
    if (counter == (numeric_limits<int>::max)()) throw StaffException("Đã hết số thứ tự nhân viên");
    ostringstream id;
    id << prefix << '-' << setfill('0') << setw(4) << counter + 1;
    staffId_ = id.str();
    ++counter;
}

string Staff::formatMoney(double amount) {
    checkMoneyValue(amount);
    const double rounded = round(amount);
    checkMoneyValue(rounded);
    const long long value = static_cast<long long>(rounded);
    string digits = to_string(value < 0 ? -value : value);
    for (size_t i = digits.size(); i > 3; i -= 3) digits.insert(i - 3, ".");
    return (value < 0 ? "-" : "") + digits + " VND";
}

void Staff::display(ostream& os) const {
    // [OOP] Trừu tượng: Staff chỉ cần gọi getRole(), từng lớp con quyết định tên chức vụ.
    os << "Mã nhân viên : " << staffId_ << '\n'
       << "Họ tên       : " << name_ << '\n'
       << "Chức vụ      : " << getRole() << '\n'
       << "Điện thoại   : " << phone_ << '\n'
       << "Ngày vào làm : " << hireDate_.format() << '\n'
       << "Lương cơ bản : " << formatMoney(baseSalary_) << '\n';
}

ostream& operator<<(ostream& os, const Staff& staff) {
    // [OOP] Đa hình: qua tham chiếu Staff, C++ gọi display() của đúng loại nhân viên thực tế.
    staff.display(os);
    return os;
}

Cashier::Cashier(const string& name, const string& phone, const StaffDate& date,
                 double salary, int counter, ShiftType shift)
    : Staff(name, phone, date, salary), counter_(counter), shift_(shift) {
    if (counter < 1 || counter > CASHIER_MAX_COUNTER)
        throw StaffException("Số quầy phải từ 1 đến 10");
    validate(shift);
    assignId("CA");
}

string Cashier::getRole() const { return "Thu ngân (Cashier)"; }

void Cashier::display(ostream& os) const {
    os << "=============== THU NGÂN (CASHIER) ===============\n";
    // [OOP] Kế thừa: dùng lại hàm của lớp cha trước khi in số quầy và ca làm riêng.
    Staff::display(os);
    os << "Quầy số      : " << counter_ << '\n'
       << "Ca làm việc  : " << toString(shift_) << '\n'
       << "==================================================\n";
}

InventoryClerk::InventoryClerk(const string& name, const string& phone, const StaffDate& date,
                               double salary, StoreArea area)
    : Staff(name, phone, date, salary), area_(area) {
    validate(area);
    assignId("IC");
}

string InventoryClerk::getRole() const { return "Nhân viên kho (InventoryClerk)"; }

void InventoryClerk::display(ostream& os) const {
    os << "========== NHÂN VIÊN KHO (INVENTORY CLERK) ==========\n";
    Staff::display(os);
    os << "Khu vực      : " << toString(area_) << '\n'
       << "====================================================\n";
}

StoreManager::StoreManager(const string& name, const string& phone, const StaffDate& date,
                           double salary) : Staff(name, phone, date, salary) {
    assignId("SM");
}

string StoreManager::getRole() const { return "Quản lý cửa hàng (StoreManager)"; }

void StoreManager::display(ostream& os) const {
    os << "========== QUẢN LÝ CỬA HÀNG (STORE MANAGER) ==========\n";
    Staff::display(os);
    os << "=====================================================\n";
}

SalesAssistant::SalesAssistant(const string& name, const string& phone, const StaffDate& date,
                               double salary, StoreArea area, double target)
    : Staff(name, phone, date, salary), area_(area), target_(target) {
    validate(area);
    if (!isfinite(target) || target < SALES_MIN_TARGET)
        throw StaffException("Chỉ tiêu doanh số tối thiểu là 1000000 VND");
    checkMoneyValue(target);
    assignId("SA");
}

string SalesAssistant::getRole() const { return "Nhân viên bán hàng (SalesAssistant)"; }

void SalesAssistant::display(ostream& os) const {
    os << "======== NHÂN VIÊN BÁN HÀNG (SALES ASSISTANT) ========\n";
    Staff::display(os);
    os << "Khu vực           : " << toString(area_) << '\n'
       << "Chỉ tiêu doanh số : " << formatMoney(target_) << '\n'
       << "=====================================================\n";
}

Staff* StaffRoster::findById(const string& id) const {
    for (const auto& staff : staff_) {
        if (staff->getId() == id) return staff.get();
    }
    return nullptr;
}

vector<Staff*> StaffRoster::findByName(const string& keyword) const {
    return search(keyword, false);
}

vector<Staff*> StaffRoster::findByRole(const string& keyword) const {
    return search(keyword, true);
}

vector<Staff*> StaffRoster::search(const string& keyword, bool byRole) const {
    const string key = lowerAscii(keyword);
    vector<Staff*> result;
    for (const auto& staff : staff_) {
        const string text = byRole ? staff->getRole() : staff->getName();
        if (lowerAscii(text).find(key) != string::npos) result.push_back(staff.get());
    }
    return result;
}

bool StaffRoster::remove(const string& id) {
    for (auto it = staff_.begin(); it != staff_.end(); ++it) {
        if ((*it)->getId() == id) {
            staff_.erase(it);
            return true;
        }
    }
    return false;
}

void StaffRoster::displayAll(ostream& os) const {
    if (staff_.empty()) os << "(Danh sách nhân viên trống)\n";
    for (const auto& staff : staff_) os << *staff << '\n';
}

#ifndef STAFF_NO_MAIN
namespace {
    class InputClosed : public exception {};

    string readLine(const string& prompt) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) throw InputClosed();
        return trimmed(line);
    }

    template<class T>
    T readNumber(const string& prompt, T minimum, T maximum) {
        for (;;) {
            istringstream parser(readLine(prompt));
            T value{};
            char extra;
            if ((parser >> value) && !(parser >> extra) &&
                isfinite(static_cast<double>(value)) && value >= minimum && value <= maximum)
                return value;
            cout << "Giá trị không hợp lệ. Nhập một số từ " << minimum << " đến " << maximum << ".\n";
        }
    }

    string readName() {
        for (;;) {
            const string name = readLine("Họ và tên: ");
            if (!name.empty() && name.size() <= STAFF_MAX_NAME_BYTES) return name;
            cout << "Họ tên không được trống và không quá 100 byte UTF-8.\n";
        }
    }

    string readPhone() {
        for (;;) {
            const string phone = readLine("Số điện thoại: ");
            if (validPhone(phone)) return phone;
            cout << "Số điện thoại phải có đúng 10 chữ số và bắt đầu bằng 0.\n";
        }
    }

    StaffDate readHireDate() {
        for (;;) {
            istringstream parser(readLine("Ngày vào làm (dd/mm/yyyy): "));
            int day, month, year;
            char firstSlash, secondSlash, extra;
            if (!(parser >> day >> firstSlash >> month >> secondSlash >> year) ||
                firstSlash != '/' || secondSlash != '/' || (parser >> extra)) {
                cout << "Nhập ngày theo dạng dd/mm/yyyy, ví dụ 15/03/2024.\n";
                continue;
            }
            try {
                const StaffDate date(day, month, year);
                if (StaffDate::today() < date) throw StaffException("Ngày vào làm không được ở tương lai");
                return date;
            }
            catch (const StaffException& error) {
                cout << error.what() << ". Nhập lại.\n";
            }
        }
    }

    double readMoney(const string& prompt, double minimum) {
        const double maximum = nextafter(static_cast<double>((numeric_limits<long long>::max)()), 0.0);
        return readNumber<double>(prompt, minimum, maximum);
    }

    double readBaseSalary() {
        return readMoney("Lương cơ bản (VND, ví dụ 7000000): ", 0.0);
    }

    StoreArea readArea() {
        cout << "Khu vực: 1. Truyện tranh | 2. Boardgame | 3. Tổng hợp\n";
        return static_cast<StoreArea>(readNumber<int>("Chọn khu vực: ", 1, 3) - 1);
    }

    Staff* readExistingStaff(StaffRoster& roster) {
        const string id = readLine("Mã nhân viên: ");
        Staff* staff = roster.findById(id);
        if (!staff) cout << "Không tìm thấy nhân viên có mã " << id << ".\n";
        return staff;
    }

    void inputStaff(StaffRoster& roster) {
        cout << "\n--- THÊM NHÂN VIÊN ---\n"
             << "1. Thu ngân (Cashier)\n2. Nhân viên kho (InventoryClerk)\n"
             << "3. Quản lý cửa hàng (StoreManager)\n4. Nhân viên bán hàng (SalesAssistant)\n0. Hủy\n";
        const int role = readNumber<int>("Chọn chức vụ: ", 0, 4);
        if (role == 0) return;

        const string name = readName();
        const string phone = readPhone();
        const StaffDate hireDate = readHireDate();
        const double salary = readBaseSalary();
        Staff* created = nullptr;
        switch (role) {
        case 1: {
            const int counter = readNumber<int>("Quầy làm việc (1-10): ", 1, CASHIER_MAX_COUNTER);
            cout << "Ca làm: 1. Sáng (7h-12h) | 2. Chiều (12h-17h) | 3. Tối (17h-22h)\n";
            const auto shift = static_cast<ShiftType>(readNumber<int>("Chọn ca: ", 1, 3) - 1);
            created = roster.hire<Cashier>(name, phone, hireDate, salary, counter, shift);
            break;
        }
        case 2:
            created = roster.hire<InventoryClerk>(name, phone, hireDate, salary, readArea());
            break;
        case 3:
            created = roster.hire<StoreManager>(name, phone, hireDate, salary);
            break;
        case 4: {
            const StoreArea area = readArea();
            const double target = readMoney("Chỉ tiêu doanh số tháng (VND, tối thiểu 1000000): ",
                                            SALES_MIN_TARGET);
            created = roster.hire<SalesAssistant>(name, phone, hireDate, salary, area, target);
            break;
        }
        default: return;
        }
        cout << "Đã thêm nhân viên: " << created->getId() << " | " << created->getName()
             << " | " << created->getRole() << '\n';
    }

    void searchStaff(StaffRoster& roster) {
        cout << "\nTìm theo: 1. Mã nhân viên | 2. Họ tên | 3. Chức vụ\n";
        const int choice = readNumber<int>("Chọn cách tìm: ", 1, 3);
        if (choice == 1) {
            if (const Staff* staff = readExistingStaff(roster)) cout << *staff;
            return;
        }
        const string keyword = readLine("Từ khóa: ");
        if (keyword.empty()) {
            cout << "Từ khóa không được để trống.\n";
            return;
        }
        const auto matches = choice == 2 ? roster.findByName(keyword) : roster.findByRole(keyword);
        cout << "Tìm thấy " << matches.size() << " nhân viên.\n";
        for (const Staff* staff : matches) cout << *staff << '\n';
    }

    void editStaff(StaffRoster& roster) {
        Staff* staff = readExistingStaff(roster);
        if (!staff) return;
        cout << "Đang sửa: " << staff->getName() << '\n'
             << "1. Họ tên | 2. Số điện thoại | 3. Lương cơ bản | 0. Hủy\n";
        switch (readNumber<int>("Chọn thông tin cần sửa: ", 0, 3)) {
        case 0: return;
        case 1: staff->setName(readName()); break;
        case 2: staff->setPhone(readPhone()); break;
        case 3: staff->setBaseSalary(readBaseSalary()); break;
        }
        cout << "Đã cập nhật nhân viên " << staff->getId() << ".\n";
    }

    void deleteStaff(StaffRoster& roster) {
        const Staff* staff = readExistingStaff(roster);
        if (!staff) return;
        const string id = staff->getId();
        cout << "Xóa " << id << " | " << staff->getName() << " khỏi danh sách?\n";
        if (readNumber<int>("1. Xác nhận xóa | 0. Hủy: ", 0, 1) == 0) return;
        if (roster.remove(id)) cout << "Đã xóa nhân viên " << id << ".\n";
    }

    int runStaffMenu() {
        StaffRoster roster;
        cout << "QUẢN LÝ NHÂN VIÊN CỬA HÀNG TRUYỆN TRANH VÀ BOARDGAME\n"
             << "Danh sách ban đầu trống. Dữ liệu chỉ lưu trong lần chạy hiện tại.\n";
        for (;;) {
            cout << "\n========== MENU NHÂN VIÊN (" << roster.size() << " người) ==========\n"
                 << "1. Thêm nhân viên\n2. Xem danh sách nhân viên\n3. Tìm kiếm nhân viên\n"
                 << "4. Sửa thông tin nhân viên\n5. Xóa nhân viên\n0. Thoát\n";
            try {
                switch (readNumber<int>("Lựa chọn: ", 0, 5)) {
                case 0: cout << "Đã thoát chương trình.\n"; return 0;
                case 1: inputStaff(roster); break;
                case 2: roster.displayAll(); break;
                case 3: searchStaff(roster); break;
                case 4: editStaff(roster); break;
                case 5: deleteStaff(roster); break;
                }
            }
            catch (const StaffException& error) {
                cout << "Không thực hiện được: " << error.what() << ".\n";
            }
        }
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        return runStaffMenu();
    }
    catch (const InputClosed&) {
        cout << "\nĐã kết thúc nhập liệu và thoát chương trình.\n";
        return 0;
    }
    catch (const exception& error) {
        cerr << "Không thể tiếp tục: " << error.what() << '\n';
        return 1;
    }
}
#endif // STAFF_NO_MAIN
