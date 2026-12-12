#ifndef STAFF_MANAGEMENT_CPP
#define STAFF_MANAGEMENT_CPP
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

class StaffException : public std::runtime_error {
public:
    explicit StaffException(const std::string& message) : std::runtime_error(message) {}
};

enum class ShiftType {
    Morning, // Ca sáng  7h - 12h
    Afternoon, // Ca chiều 12h - 17h
    Evening // Ca tối   17h - 22h
};

enum class StoreArea {
    Comics, // Khu truyện tranh
    Boardgames, // Khu boardgame
    General // Tổng hợp
};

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
class StaffDate {
public:
    StaffDate(int day, int month, int year);

    static StaffDate today();

    int getDay() const { return day_; }
    int getMonth() const { return month_; }
    int getYear() const { return year_; }

    std::string format() const; // "dd/mm/yyyy"
    bool operator<(const StaffDate& other) const;
    bool operator==(const StaffDate& other) const;

private:
    static bool isLeap(int year);
    static int daysInMonth(int month, int year);

    int day_;
    int month_;
    int year_;
};

namespace {
    const int STAFF_MIN_YEAR = 1900;
    const int STAFF_MAX_YEAR = 2100;

    void validate(ShiftType value) {
        switch (value) {
        case ShiftType::Morning: case ShiftType::Afternoon: case ShiftType::Evening: return;
        }
        throw StaffException("Ca làm việc không hợp lệ");
    }

    void validate(StoreArea value) {
        switch (value) {
        case StoreArea::Comics: case StoreArea::Boardgames: case StoreArea::General: return;
        }
        throw StaffException("Khu vực làm việc không hợp lệ");
    }
    void checkMoneyValue(double amount) {
        const double limit = static_cast<double>((std::numeric_limits<long long>::max)());
        if (!std::isfinite(amount) || amount <= -limit || amount >= limit) {
            throw StaffException("Số tiền phải hữu hạn và nằm trong giới hạn lưu trữ");
        }
    }

} // namespace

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
    static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (month == 2 && isLeap(year)) ? 29 : days[month - 1];
}

StaffDate StaffDate::today() {
    const std::time_t now = std::time(nullptr);
    std::tm t = std::tm();
#if defined(_MSC_VER)
    if (localtime_s(&t, &now) != 0) {
        throw StaffException("Không đọc được ngày hiện tại của hệ thống");
    }
#else
    const std::tm* p = std::localtime(&now);
    if (p == nullptr) {
        throw StaffException("Không đọc được ngày hiện tại của hệ thống");
    }
    t = *p;
#endif
    return StaffDate(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
}

std::string StaffDate::format() const {
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << day_ << '/' << std::setw(2) << month_ << '/' << std::setw(4) << year_;
    return oss.str();
}

bool StaffDate::operator<(const StaffDate& other) const {
    if (year_ != other.year_) return year_ < other.year_;
    if (month_ != other.month_) return month_ < other.month_;
    return day_ < other.day_;
}

bool StaffDate::operator==(const StaffDate& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

namespace {
    const std::size_t STAFF_MAX_NAME_BYTES = 100;
    const std::size_t STAFF_PHONE_LENGTH = 10;
    const int CASHIER_MAX_COUNTER = 10;
    const double SALES_MIN_TARGET = 1000000;
    std::map<std::string, int> staffCounters;

    std::string trimmed(const std::string& text) {
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
    }

    bool allDigits(const std::string& text) {
        return std::all_of(text.begin(), text.end(), [](unsigned char c) { return c >= '0' && c <= '9'; });
    }

    std::string lowerAscii(std::string text) {
        for (char& value : text) {
            const auto c = static_cast<unsigned char>(value);
            if (c < 128) value = static_cast<char>(std::tolower(c));
        }
        return text;
    }
}

class Staff {
public:
    virtual ~Staff() = default;
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    virtual std::string getRole() const = 0;
    virtual void display(std::ostream& os) const {
        os << "Mã nhân viên : " << staffId_ << "\n"
            << "Họ tên       : " << name_ << "\n"
            << "Chức vụ      : " << getRole() << "\n"
            << "Điện thoại   : " << phone_ << "\n"
            << "Ngày vào làm : " << hireDate_.format() << "\n"
            << "Lương cơ bản : " << formatMoney(baseSalary_) << "\n";
    }

    const std::string& getId() const { return staffId_; }
    const std::string& getName() const { return name_; }
    const std::string& getPhone() const { return phone_; }
    const StaffDate& getHireDate() const { return hireDate_; }
    double getBaseSalary() const { return baseSalary_; }

    void setName(const std::string& name) {
        const std::string value = trimmed(name);
        if (value.empty() || value.size() > STAFF_MAX_NAME_BYTES) {
            throw StaffException("Họ tên không được trống và không quá 100 byte UTF-8");
        }
        name_ = value;
    }

    void setPhone(const std::string& phone) {
        if (phone.size() != STAFF_PHONE_LENGTH || phone[0] != '0' || !allDigits(phone)) {
            throw StaffException("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0");
        }
        phone_ = phone;
    }

    void setBaseSalary(double salary) {
        checkMoneyValue(salary);
        if (salary < 0) throw StaffException("Lương cơ bản không được âm");
        baseSalary_ = salary;
    }

    static std::string formatMoney(double amount) {
        checkMoneyValue(amount);
        const double rounded = std::round(amount);
        checkMoneyValue(rounded);
        const long long value = static_cast<long long>(rounded);
        std::string digits = std::to_string(value < 0 ? -value : value);
        for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) {
            digits.insert(static_cast<std::size_t>(i), ".");
        }
        return (value < 0 ? "-" : "") + digits + " VND";
    }

    friend std::ostream& operator<<(std::ostream& os, const Staff& staff) {
        staff.display(os);
        return os;
    }

protected:
    Staff(const std::string& name, const std::string& phone, const StaffDate& hireDate, double salary)
        : hireDate_(hireDate), baseSalary_(0) {
        setName(name);
        setPhone(phone);
        setBaseSalary(salary);
        if (StaffDate::today() < hireDate_) throw StaffException("Ngày vào làm không được ở tương lai");
    }

    void assignId(const std::string& prefix) {
        if (!staffId_.empty()) throw StaffException("Nhân viên đã được cấp mã");
        int& counter = staffCounters[prefix];
        if (counter == (std::numeric_limits<int>::max)()) throw StaffException("Đã hết số thứ tự nhân viên");
        std::ostringstream id;
        id << prefix << '-' << std::setfill('0') << std::setw(4) << counter + 1;
        staffId_ = id.str();
        ++counter;
    }

private:
    std::string staffId_;
    std::string name_;
    std::string phone_;
    StaffDate hireDate_;
    double baseSalary_;
};

class Cashier : public Staff {
public:
    Cashier(const std::string& name, const std::string& phone, const StaffDate& date,
        double salary, int counter, ShiftType shift)
        : Staff(name, phone, date, salary), counter_(counter), shift_(shift) {
        if (counter < 1 || counter > CASHIER_MAX_COUNTER) throw StaffException("Số quầy phải từ 1 đến 10");
        validate(shift);
        assignId("CA");
    }
    std::string getRole() const override { return "Thu ngân (Cashier)"; }
    void display(std::ostream& os) const override {
        os << "=============== THU NGÂN (CASHIER) ===============\n";
        Staff::display(os);
        os << "Quầy số      : " << counter_ << "\n"
            << "Ca làm việc  : " << toString(shift_) << "\n"
            << "==================================================\n";
    }
private:
    int counter_;
    ShiftType shift_;
};

class InventoryClerk : public Staff {
public:
    InventoryClerk(const std::string& name, const std::string& phone, const StaffDate& date,
        double salary, StoreArea area) : Staff(name, phone, date, salary), area_(area) {
        validate(area);
        assignId("IC");
    }
    std::string getRole() const override { return "Nhân viên kho (InventoryClerk)"; }
    void display(std::ostream& os) const override {
        os << "========== NHÂN VIÊN KHO (INVENTORY CLERK) ==========\n";
        Staff::display(os);
        os << "Khu vực      : " << toString(area_) << "\n"
            << "====================================================\n";
    }
private:
    StoreArea area_;
};

class StoreManager : public Staff {
public:
    StoreManager(const std::string& name, const std::string& phone, const StaffDate& date,
        double salary) : Staff(name, phone, date, salary) { assignId("SM"); }
    std::string getRole() const override { return "Quản lý cửa hàng (StoreManager)"; }
    void display(std::ostream& os) const override {
        os << "========== QUẢN LÝ CỬA HÀNG (STORE MANAGER) ==========\n";
        Staff::display(os);
        os << "=====================================================\n";
    }
};

class SalesAssistant : public Staff {
public:
    SalesAssistant(const std::string& name, const std::string& phone, const StaffDate& date,
        double salary, StoreArea area, double target)
        : Staff(name, phone, date, salary), area_(area), target_(target) {
        validate(area);
        checkMoneyValue(target);
        if (target < SALES_MIN_TARGET) throw StaffException("Chỉ tiêu doanh số tối thiểu là 1000000 VND");
        assignId("SA");
    }
    std::string getRole() const override { return "Nhân viên bán hàng (SalesAssistant)"; }
    void display(std::ostream& os) const override {
        os << "======== NHÂN VIÊN BÁN HÀNG (SALES ASSISTANT) ========\n";
        Staff::display(os);
        os << "Khu vực           : " << toString(area_) << "\n"
            << "Chỉ tiêu doanh số : " << formatMoney(target_) << "\n"
            << "=====================================================\n";
    }
private:
    StoreArea area_;
    double target_;
};

class StaffRoster {
public:
    template<class T, class... Args>
    T* hire(Args&&... args) {
        static_assert(std::is_base_of<Staff, T>::value && !std::is_abstract<T>::value,
            "T phải là lớp nhân viên cụ thể kế thừa Staff");
        std::unique_ptr<T> staff(new T(std::forward<Args>(args)...));
        T* result = staff.get();
        staff_.push_back(std::move(staff));
        return result;
    }
    std::size_t size() const { return staff_.size(); }
    Staff* findById(const std::string& id) const {
        for (const auto& staff : staff_) if (staff->getId() == id) return staff.get();
        return nullptr;
    }
    std::vector<Staff*> findByName(const std::string& keyword) const { return search(keyword, false); }
    std::vector<Staff*> findByRole(const std::string& keyword) const { return search(keyword, true); }
    bool remove(const std::string& id) {
        for (auto it = staff_.begin(); it != staff_.end(); ++it) {
            if ((*it)->getId() == id) {
                staff_.erase(it);
                return true;
            }
        }
        return false;
    }
    void displayAll(std::ostream& os = std::cout) const {
        if (staff_.empty()) os << "(Danh sách nhân viên trống)\n";
        for (const auto& staff : staff_) os << *staff << '\n';
    }
private:
    std::vector<std::unique_ptr<Staff>> staff_;
    std::vector<Staff*> search(const std::string& keyword, bool byRole) const {
        const std::string key = lowerAscii(keyword);
        std::vector<Staff*> result;
        for (const auto& staff : staff_) {
            const std::string text = byRole ? staff->getRole() : staff->getName();
            if (lowerAscii(text).find(key) != std::string::npos) result.push_back(staff.get());
        }
        return result;
    }
};

#ifndef STAFF_NO_MAIN

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
    class InputClosed : public std::exception {};

    std::string readLine(const std::string& prompt) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) throw InputClosed();
        return trimmed(line);
    }

    template<class T>
    T readNumber(const std::string& prompt, T minimum, T maximum) {
        for (;;) {
            const std::string line = readLine(prompt);
            std::istringstream parser(line);
            T value = T();
            char extra = '\0';
            if ((parser >> value) && !(parser >> extra) &&
                std::isfinite(static_cast<double>(value)) && value >= minimum && value <= maximum) {
                return value;
            }
            std::cout << "Giá trị không hợp lệ. Nhập một số từ " << minimum << " đến " << maximum << ".\n";
        }
    }

    std::string readName() {
        for (;;) {
            const std::string name = readLine("Họ và tên: ");
            if (!name.empty() && name.size() <= STAFF_MAX_NAME_BYTES) return name;
            std::cout << "Họ tên không được trống và không quá 100 byte UTF-8.\n";
        }
    }

    std::string readPhone() {
        for (;;) {
            const std::string phone = readLine("Số điện thoại: ");
            if (phone.size() == STAFF_PHONE_LENGTH && phone[0] == '0' && allDigits(phone)) return phone;
            std::cout << "Số điện thoại phải có đúng 10 chữ số và bắt đầu bằng 0.\n";
        }
    }

    StaffDate readHireDate() {
        for (;;) {
            const std::string line = readLine("Ngày vào làm (dd/mm/yyyy): ");
            std::istringstream parser(line);
            int day = 0, month = 0, year = 0;
            char firstSlash = '\0', secondSlash = '\0', extra = '\0';
            if (!(parser >> day >> firstSlash >> month >> secondSlash >> year) ||
                firstSlash != '/' || secondSlash != '/' || (parser >> extra)) {
                std::cout << "Nhập ngày theo dạng dd/mm/yyyy, ví dụ 15/03/2024.\n";
                continue;
            }
            try {
                const StaffDate date(day, month, year);
                if (StaffDate::today() < date) throw StaffException("Ngày vào làm không được ở tương lai");
                return date;
            }
            catch (const StaffException& error) {
                std::cout << "Ngày không hợp lệ: " << error.what() << ". Nhập lại.\n";
            }
        }
    }

    double readBaseSalary() {
        const double maximum = std::nextafter(static_cast<double>((std::numeric_limits<long long>::max)()), 0.0);
        return readNumber<double>("Lương cơ bản (VND, ví dụ 7000000): ",
            0.0, maximum);
    }

    StoreArea readArea() {
        std::cout << "Khu vực: 1. Truyện tranh | 2. Boardgame | 3. Tổng hợp\n";
        return static_cast<StoreArea>(readNumber<int>("Chọn khu vực: ", 1, 3) - 1);
    }

    Staff* readExistingStaff(StaffRoster& roster) {
        const std::string id = readLine("Mã nhân viên: ");
        Staff* staff = roster.findById(id);
        if (staff == nullptr) std::cout << "Không tìm thấy nhân viên có mã " << id << ".\n";
        return staff;
    }

    void inputStaff(StaffRoster& roster) {
        std::cout << "\n--- THÊM NHÂN VIÊN ---\n"
            << "1. Thu ngân (Cashier)\n2. Nhân viên kho (InventoryClerk)\n"
            << "3. Quản lý cửa hàng (StoreManager)\n4. Nhân viên bán hàng (SalesAssistant)\n0. Hủy\n";
        const int role = readNumber<int>("Chọn chức vụ: ", 0, 4);
        if (role == 0) return;

        const std::string name = readName();
        const std::string phone = readPhone();
        const StaffDate hireDate = readHireDate();
        const double salary = readBaseSalary();
        Staff* created = nullptr;
        switch (role) {
        case 1: {
            const int counter = readNumber<int>("Quầy làm việc (1-10): ", 1, CASHIER_MAX_COUNTER);
            std::cout << "Ca làm: 1. Sáng (7h-12h) | 2. Chiều (12h-17h) | 3. Tối (17h-22h)\n";
            const ShiftType shift = static_cast<ShiftType>(readNumber<int>("Chọn ca: ", 1, 3) - 1);
            created = roster.hire<Cashier>(name, phone, hireDate, salary, counter, shift);
            break;
        }
        case 2: {
            const StoreArea area = readArea();
            created = roster.hire<InventoryClerk>(name, phone, hireDate, salary, area);
            break;
        }
        case 3: {
            created = roster.hire<StoreManager>(name, phone, hireDate, salary);
            break;
        }
        case 4: {
            const StoreArea area = readArea();
            const double maximum = std::nextafter(static_cast<double>((std::numeric_limits<long long>::max)()), 0.0);
            const double target = readNumber<double>("Chỉ tiêu doanh số tháng (VND, tối thiểu 1000000): ",
                SALES_MIN_TARGET, maximum);
            created = roster.hire<SalesAssistant>(name, phone, hireDate, salary, area, target);
            break;
        }
        }
        std::cout << "Đã thêm nhân viên: " << created->getId() << " | " << created->getName()
            << " | " << created->getRole() << "\n";
    }

    void searchStaff(StaffRoster& roster) {
        std::cout << "\nTìm theo: 1. Mã nhân viên | 2. Họ tên | 3. Chức vụ\n";
        const int choice = readNumber<int>("Chọn cách tìm: ", 1, 3);
        if (choice == 1) {
            if (const Staff* staff = readExistingStaff(roster)) std::cout << *staff;
            return;
        }
        const std::string keyword = readLine("Từ khóa: ");
        if (keyword.empty()) {
            std::cout << "Từ khóa không được để trống.\n";
            return;
        }
        const std::vector<Staff*> matches = choice == 2 ? roster.findByName(keyword) : roster.findByRole(keyword);
        std::cout << "Tìm thấy " << matches.size() << " nhân viên.\n";
        for (const Staff* staff : matches) std::cout << *staff << '\n';
    }

    void editStaff(StaffRoster& roster) {
        Staff* staff = readExistingStaff(roster);
        if (staff == nullptr) return;
        std::cout << "Đang sửa: " << staff->getName() << "\n"
            << "1. Họ tên | 2. Số điện thoại | 3. Lương cơ bản | 0. Hủy\n";
        const int field = readNumber<int>("Chọn thông tin cần sửa: ", 0, 3);
        switch (field) {
        case 0: return;
        case 1: staff->setName(readName()); break;
        case 2: staff->setPhone(readPhone()); break;
        case 3: staff->setBaseSalary(readBaseSalary()); break;
        }
        std::cout << "Đã cập nhật nhân viên " << staff->getId() << ".\n";
    }

    void deleteStaff(StaffRoster& roster) {
        const Staff* staff = readExistingStaff(roster);
        if (staff == nullptr) return;
        const std::string id = staff->getId();
        std::cout << "Xóa " << id << " | " << staff->getName() << " khỏi danh sách?\n";
        if (readNumber<int>("1. Xác nhận xóa | 0. Hủy: ", 0, 1) == 0) return;
        if (roster.remove(id)) std::cout << "Đã xóa nhân viên " << id << ".\n";
    }

    int runStaffMenu() {
        StaffRoster roster;
        std::cout << "QUẢN LÝ NHÂN VIÊN CỬA HÀNG TRUYỆN TRANH VÀ BOARDGAME\n"
            << "Danh sách ban đầu trống. Dữ liệu chỉ lưu trong lần chạy hiện tại.\n";
        try {
            for (;;) {
                std::cout << "\n========== MENU NHÂN VIÊN (" << roster.size() << " người) ==========\n"
                    << "1. Thêm nhân viên\n2. Xem danh sách nhân viên\n3. Tìm kiếm nhân viên\n"
                    << "4. Sửa thông tin nhân viên\n5. Xóa nhân viên\n"
                    << "0. Thoát\n";
                const int choice = readNumber<int>("Lựa chọn: ", 0, 5);
                if (choice == 0) {
                    std::cout << "Đã thoát chương trình.\n";
                    return 0;
                }
                try {
                    switch (choice) {
                    case 1: inputStaff(roster); break;
                    case 2: roster.displayAll(); break;
                    case 3: searchStaff(roster); break;
                    case 4: editStaff(roster); break;
                    case 5: deleteStaff(roster); break;
                    }
                }
                catch (const StaffException& error) {
                    std::cout << "Không thực hiện được: " << error.what() << ".\n";
                }
            }
        }
        catch (const InputClosed&) {
            std::cout << "\nĐã kết thúc nhập liệu và thoát chương trình.\n";
            return 0;
        }
    }

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8); // nhập họ tên tiếng Việt bằng UTF-8
#endif
    try {
        return runStaffMenu();
    }
    catch (const std::exception& error) {
        std::cerr << "Không thể tiếp tục: " << error.what() << '\n';
        return 1;
    }
}
#endif // STAFF_NO_MAIN

#endif // STAFF_MANAGEMENT_CPP
