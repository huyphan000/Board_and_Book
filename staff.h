#ifndef STAFF_H
#define STAFF_H

#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std;

class StaffException : public runtime_error {
public:
    explicit StaffException(const string& message) : runtime_error(message) {}
};

enum class ShiftType { Morning, Afternoon, Evening };
enum class StoreArea { Comics, Boardgames, General };

string toString(ShiftType shift);
string toString(StoreArea area);

class StaffDate {
public:
    StaffDate(int day, int month, int year);
    static StaffDate today();
    int getDay() const { return day_; }
    int getMonth() const { return month_; }
    int getYear() const { return year_; }
    string format() const;
    bool operator<(const StaffDate& other) const;
    bool operator==(const StaffDate& other) const;

private:
    static bool isLeap(int year);
    static int daysInMonth(int month, int year);
    int day_, month_, year_;
};

class Staff {
public:
    virtual ~Staff() = default;
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    // [OOP] Trừu tượng: getRole() là hàm thuần ảo nên không thể tạo trực tiếp Staff.
    // Mỗi lớp nhân viên cụ thể phải cung cấp cách xác định chức vụ của mình.
    virtual string getRole() const = 0;
    virtual void display(ostream& os) const;

    // [OOP] Đóng gói: getter cho phép đọc, setter kiểm tra dữ liệu trước khi lưu.
    const string& getId() const { return staffId_; }
    const string& getName() const { return name_; }
    const string& getPhone() const { return phone_; }
    const StaffDate& getHireDate() const { return hireDate_; }
    double getBaseSalary() const { return baseSalary_; }

    void setName(const string& name);
    void setPhone(const string& phone);
    void setBaseSalary(double salary);
    static string formatMoney(double amount);
    friend ostream& operator<<(ostream& os, const Staff& staff);

protected:
    Staff(const string& name, const string& phone, const StaffDate& date, double salary);
    // [OOP] Đóng gói: lớp con được gọi assignId(), còn mã bên ngoài không được gọi trực tiếp.
    void assignId(const string& prefix);

private:
    // [OOP] Đóng gói: private ngăn lớp con và mã bên ngoài sửa trực tiếp dữ liệu chung.
    string staffId_, name_, phone_;
    StaffDate hireDate_;
    double baseSalary_;
};

// [OOP] Kế thừa: thu ngân là một nhân viên, có thêm số quầy và ca làm.
class Cashier : public Staff {
public:
    Cashier(const string& name, const string& phone, const StaffDate& date,
            double salary, int counter, ShiftType shift);
    // [OOP] Đa hình: override giúp kiểm tra hai hàm này ghi đè đúng hàm ảo của Staff.
    string getRole() const override;
    void display(ostream& os) const override;

private:
    int counter_;
    ShiftType shift_;
};

// [OOP] Kế thừa: nhân viên kho dùng dữ liệu chung của Staff và có thêm khu vực kho.
class InventoryClerk : public Staff {
public:
    InventoryClerk(const string& name, const string& phone, const StaffDate& date,
                   double salary, StoreArea area);
    string getRole() const override;
    void display(ostream& os) const override;

private:
    StoreArea area_;
};

// [OOP] Kế thừa: quản lý dùng lại các thuộc tính của Staff và có cách hiển thị riêng.
class StoreManager : public Staff {
public:
    StoreManager(const string& name, const string& phone, const StaffDate& date, double salary);
    string getRole() const override;
    void display(ostream& os) const override;
};

// [OOP] Kế thừa: nhân viên bán hàng bổ sung khu vực và chỉ tiêu doanh số.
class SalesAssistant : public Staff {
public:
    SalesAssistant(const string& name, const string& phone, const StaffDate& date,
                   double salary, StoreArea area, double target);
    string getRole() const override;
    void display(ostream& os) const override;

private:
    StoreArea area_;
    double target_;
};

class StaffRoster {
public:
    // Hàm mẫu cần có phần định nghĩa ở đây để các file khác có thể gọi hire<T>().
    template<class T, class... Args>
    T* hire(Args&&... args) {
        static_assert(is_base_of<Staff, T>::value && !is_abstract<T>::value,
                      "T phải là lớp nhân viên cụ thể kế thừa Staff");
        auto employee = make_unique<T>(forward<Args>(args)...);
        T* result = employee.get();
        staff_.push_back(move(employee));
        return result;
    }

    size_t size() const { return staff_.size(); }
    Staff* findById(const string& id) const;
    vector<Staff*> findByName(const string& keyword) const;
    vector<Staff*> findByRole(const string& keyword) const;
    bool remove(const string& id);
    void displayAll(ostream& os = cout) const;

private:
    // [OOP] Đa hình: con trỏ kiểu Staff cho phép lưu cả bốn loại nhân viên cùng nhau.
    vector<unique_ptr<Staff>> staff_;
    vector<Staff*> search(const string& keyword, bool byRole) const;
};

#endif // STAFF_H
