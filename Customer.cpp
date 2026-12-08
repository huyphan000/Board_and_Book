#ifndef CUSTOMER_CPP
#define CUSTOMER_CPP

#include <iostream>
#include <string>

using namespace std;

// LỚP NGÀY THÁNG (Date) - Quản lý ngày/tháng/năm cho ngày sinh và hạn thẻ
class Date {
private:
    int day, month, year; // Ngày, tháng, năm

    // isLeap: Kiểm tra năm nhuận
    static bool isLeap(int y) {
        return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    }

    // daysInMonth: Trả về số ngày tối đa của tháng m trong năm y
    static int daysInMonth(int m, int y) {
        if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
        if (m == 2) {
            if (isLeap(y)) return 29;
            else return 28;
        }
        return 31;
    }

public:
    // Date (Constructor): Khởi tạo ngày tháng và kiểm tra tính hợp lệ
    Date(int d = 1, int m = 1, int y = 2026) {
        if (y > 0) year = y;
        else year = 2026;

        if (m >= 1 && m <= 12) month = m;
        else month = 1;

        if (d >= 1 && d <= daysInMonth(month, year)) day = d;
        else day = 1;
    }

    // Các hàm getter lấy ngày, tháng, năm
    int getDay() const { return day; }
    int getMonth() const { return month; }
    int getYear() const { return year; }

    // isOnOrAfter: Kiểm tra ngày này có lớn hơn hoặc bằng ngày o không (kiểm tra hạn thẻ/VIP)
    bool isOnOrAfter(const Date& o) const {
        if (year != o.year) return year > o.year;
        if (month != o.month) return month > o.month;
        return day >= o.day;
    }

    // toString: Chuyển ngày thành chuỗi "dd/mm/yyyy"
    string toString() const {
        string dStr = to_string(day);
        if (day < 10) dStr = "0" + dStr;
        string mStr = to_string(month);
        if (month < 10) mStr = "0" + mStr;
        return dStr + "/" + mStr + "/" + to_string(year);
    }

    // fromString: Đọc chuỗi "dd/mm/yyyy" từ file CSV và tạo lại đối tượng Date
    static Date fromString(const string& s) {
        int p1 = (int)s.find('/'), p2 = (int)s.find('/', p1 + 1);
        if (p1 == (int)string::npos || p2 == (int)string::npos) return Date();
        return Date(stoi(s.substr(0, p1)), stoi(s.substr(p1 + 1, p2 - p1 - 1)), stoi(s.substr(p2 + 1)));
    }

    // display: In ngày tháng ra màn hình
    void display() const { cout << toString(); }
};

// INTERFACE: IRenewable - Dành cho khách hàng có thẻ/gói ưu đãi cần gia hạn (HSSV, VIP)
class IRenewable {
public:
    virtual ~IRenewable() {}
    virtual bool isExpired(const Date& today) const = 0; // Kiểm tra đã hết hạn chưa
    virtual bool renewExpiry(const Date& newExpiry) = 0; // Gia hạn ngày hết hạn mới
    virtual Date getExpiryDate() const = 0;              // Lấy ngày hết hạn hiện tại
};

// LỚP GỐC TRỪU TƯỢNG: Customer - Chứa thông tin và hành vi chung của mọi KH
class Customer {
private:
    string customerId;          // Mã khách hàng (VD: KH01, DT01)
    int currentBorrowed;        // Số món đồ đang mượn hiện tại
    static int totalCustomers;  // Biến tĩnh đếm tổng số khách hàng đang tồn tại

protected:
    string phone, email, address; // Số điện thoại, email, địa chỉ

public:
    // Customer (Constructor): Khởi tạo thông tin cơ bản và tăng biến đếm tổng KH
    Customer(const string& id, const string& p, const string& mail, const string& addr, int borrowed = 0) {
        customerId = id;
        phone = p;
        email = mail;
        address = addr;
        if (borrowed >= 0) currentBorrowed = borrowed;
        else currentBorrowed = 0;
        totalCustomers++;
    }

    // ~Customer (Virtual Destructor): Hàm hủy ảo giúp giải phóng đúng lớp con khi dùng delete
    virtual ~Customer() { totalCustomers--; }

    // getTotalCustomers: Hàm tĩnh lấy tổng số khách hàng hiện có
    static int getTotalCustomers() { return totalCustomers; }

    // Các hàm getter lấy thông tin khách hàng
    string getCustomerId() const { return customerId; }
    string getPhone() const { return phone; }
    string getEmail() const { return email; }
    string getAddress() const { return address; }
    int getCurrentBorrowedCount() const { return currentBorrowed; }

    // Các hàm setter cập nhật SĐT, email, địa chỉ
    void setPhone(const string& p) { if (!p.empty()) phone = p; }
    void setEmail(const string& m) { if (!m.empty()) email = m; }
    void setAddress(const string& a) { if (!a.empty()) address = a; }

    // CÁC PHƯƠNG THỨC THUẦN ẢO
    virtual string getCustomerGroup() const = 0;                   // Nhóm ("Ca nhan" hoặc "Doi tac")
    virtual string getCustomerType() const = 0;                    // Phân khúc ("Regular", "VIP", ...)
    virtual string getName() const = 0;                            // Họ tên hoặc tên tổ chức
    virtual double calculateDiscount(const Date& today) const = 0; // Tính % giảm giá mặc định
    virtual int getRentalLimit(const Date& today) const = 0;       // Tính số món được mượn tối đa
    virtual void getExtraCols(string cols[11]) const = 0;          // Điền các cột riêng để xuất bảng

    // getFinalDiscount: Tính % giảm giá thực tế hôm nay
    virtual double getFinalDiscount(const Date& today) const { return calculateDiscount(today); }

    // isExpired: Kiểm tra thẻ/gói ưu đãi có hết hạn chưa (chỉ HSSV và VIP ghi đè)
    virtual bool isExpired(const Date&) const { return false; }

    // renewExpiry: Gia hạn ngày hết hạn mới (chỉ HSSV và VIP ghi đè -> trả về true)
    virtual bool renewExpiry(const Date&) { return false; }

    // canRent: Kiểm tra khách có đủ hạn mức để mượn thêm qty món không
    bool canRent(int qty, const Date& today) const {
        return qty > 0 && currentBorrowed + qty <= getRentalLimit(today);
    }

    // borrowItems: Cộng thêm số món đang mượn nếu hợp lệ
    bool borrowItems(int qty, const Date& today) {
        if (!canRent(qty, today)) return false;
        currentBorrowed += qty;
        return true;
    }

    // returnItems: Trừ bớt số món đang mượn khi khách trả đồ
    bool returnItems(int qty) {
        if (qty <= 0 || qty > currentBorrowed) return false;
        currentBorrowed -= qty;
        return true;
    }

    // display: In thông tin chung của khách hàng
    virtual void display() const {
        cout << "------------------------------------------\n";
        cout << "Mã KH: " << customerId << " | SĐT: " << phone << "\n";
        cout << "Email: " << email << " | Địa chỉ: " << address << "\n";
        cout << "Đang mượn: " << currentBorrowed << " món\n";
    }
};

// Khởi tạo giá trị ban đầu cho biến tĩnh totalCustomers
int Customer::totalCustomers = 0;

// NHÁNH 1: KHÁCH CÁ NHÂN (IndividualCustomer) - Kế thừa Customer
class IndividualCustomer : public Customer {
private:
    Date dob;      // Ngày sinh
    string gender; // Giới tính

protected:
    string fullName; // Họ và tên

public:
    // IndividualCustomer (Constructor): Khởi tạo khách cá nhân
    IndividualCustomer(const string& id, const string& p, const string& mail,
                       const string& name, const Date& d, const string& gen,
                       const string& addr, int borrowed = 0)
        : Customer(id, p, mail, addr, borrowed) {
        dob = d;
        gender = gen;
        fullName = name;
    }

    // Các hàm getter của khách cá nhân
    string getCustomerGroup() const { return "Ca nhan"; }
    string getName() const { return fullName; }
    string getGender() const { return gender; }
    Date getDateOfBirth() const { return dob; }

    // getBirthdayDiscount: Mức giảm giá trong tháng sinh nhật (mặc định 25%)
    virtual double getBirthdayDiscount(const Date&) const { return 0.25; }

    // getFinalDiscount: Nếu trùng tháng sinh nhật thì lấy mức giảm sinh nhật, ngược lại lấy mặc định
    double getFinalDiscount(const Date& today) const {
        if (dob.getMonth() == today.getMonth()) return getBirthdayDiscount(today);
        return calculateDiscount(today);
    }

    // display: In thông tin khách cá nhân
    void display() const {
        Customer::display();
        cout << "Họ tên: " << fullName << " | Giới tính: " << gender << " | Ngày sinh: ";
        dob.display();
        cout << "\n";
    }
};

// 1.1 Khách thường (RegularCustomer): Hạn mức 3 món | Mặc định 0% | Tháng SN 25%
class RegularCustomer : public IndividualCustomer {
public:
    // RegularCustomer (Constructor): Khởi tạo khách thường
    RegularCustomer(const string& id, const string& p, const string& mail,
                    const string& name, const Date& d, const string& gen,
                    const string& addr, int borrowed = 0)
        : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {}

    string getCustomerType() const { return "Regular"; }         // Tên loại KH
    int getRentalLimit(const Date&) const { return 3; }          // Hạn mức tối đa 3 món
    double calculateDiscount(const Date&) const { return 0.0; }  // Giảm mặc định 0%

    // getExtraCols: Điền ngày sinh (cột 0) và giới tính (cột 1)
    void getExtraCols(string cols[11]) const {
        cols[0] = getDateOfBirth().toString();
        cols[1] = getGender();
    }

    // display: In thông tin khách thường
    void display() const {
        IndividualCustomer::display();
        cout << "Phân khúc: Khách thường | Hạn mức: 3 món | Giảm mặc định: 0%\n";
    }
};

// 1.2 Khách HSSV (StudentCustomer):
//     Thẻ còn hạn: 5 món, giảm 15% (SN 30%) | Thẻ hết hạn: 3 món, giảm 0% (SN 25%)
class StudentCustomer : public IndividualCustomer, public IRenewable {
private:
    string studentID, schoolName; // MSSV và tên trường
    Date cardExpiry;              // Ngày hết hạn thẻ HSSV

public:
    // StudentCustomer (Constructor): Khởi tạo khách HSSV
    StudentCustomer(const string& id, const string& p, const string& mail,
                    const string& name, const Date& d, const string& gen,
                    const string& addr, const string& sId, const string& school,
                    const Date& expiry, int borrowed = 0)
        : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {
        studentID = sId;
        schoolName = school;
        cardExpiry = expiry;
    }

    // Các hàm getter / setter riêng cho thẻ HSSV
    string getStudentID() const { return studentID; }
    string getSchoolName() const { return schoolName; }
    Date getCardExpiry() const { return cardExpiry; }
    void setCardExpiry(const Date& e) { cardExpiry = e; } // Gia hạn thẻ HSSV

    // getExpiryDate: Lấy ngày hết hạn thẻ HSSV (từ IRenewable)
    Date getExpiryDate() const { return cardExpiry; }

    // isExpired: Kiểm tra thẻ HSSV đã hết hạn so với ngày today chưa
    bool isExpired(const Date& today) const {
        if (cardExpiry.isOnOrAfter(today)) return false;
        else return true;
    }

    // renewExpiry: Gia hạn ngày hết hạn thẻ HSSV mới
    bool renewExpiry(const Date& newExpiry) {
        cardExpiry = newExpiry;
        return true;
    }

    string getCustomerType() const { return "Student"; }

    // getRentalLimit: Thẻ còn hạn mượn 5 món, hết hạn về 3 món
    int getRentalLimit(const Date& today) const {
        if (cardExpiry.isOnOrAfter(today)) return 5;
        else return 3;
    }

    // calculateDiscount: Thẻ còn hạn giảm 15%, hết hạn 0%
    double calculateDiscount(const Date& today) const {
        if (cardExpiry.isOnOrAfter(today)) return 0.15;
        else return 0.0;
    }

    // getBirthdayDiscount: Tháng sinh nhật giảm 30% (còn hạn) hoặc 25% (hết hạn)
    double getBirthdayDiscount(const Date& today) const {
        if (cardExpiry.isOnOrAfter(today)) return 0.30;
        else return 0.25;
    }

    // getExtraCols: Điền NgàySinh(0), GiớiTính(1), HạnThẻ(2), MSSV(3), Trường(4)
    void getExtraCols(string cols[11]) const {
        cols[0] = getDateOfBirth().toString();
        cols[1] = getGender();
        cols[2] = cardExpiry.toString();
        cols[3] = studentID;
        cols[4] = schoolName;
    }

    // display: In thông tin khách HSSV
    void display() const {
        IndividualCustomer::display();
        cout << "Phân khúc: HSSV | MSSV: " << studentID << " | Trường: " << schoolName << " | Hạn thẻ: ";
        cardExpiry.display();
        cout << "\n";
    }
};

// 1.3 Khách VIP (VIPCustomer):
//     VIP còn hạn: 10 món, giảm 25% (SN 35%) | VIP hết hạn: 3 món, giảm 0% (SN 25%)
class VIPCustomer : public IndividualCustomer, public IRenewable {
private:
    Date vipExpiry;   // Ngày hết hạn gói VIP
    double annualFee; // Phí duy trì VIP hằng năm

public:
    // VIPCustomer (Constructor): Khởi tạo khách VIP
    VIPCustomer(const string& id, const string& p, const string& mail,
                const string& name, const Date& d, const string& gen,
                const string& addr, const Date& expiry, double fee = 120000.0, int borrowed = 0)
        : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {
        vipExpiry = expiry;
        if (fee >= 0) annualFee = fee;
        else annualFee = 120000.0;
    }

    // Các hàm getter / setter riêng cho gói VIP
    Date getVipExpiry() const { return vipExpiry; }
    double getAnnualFee() const { return annualFee; }
    void setVipExpiry(const Date& e) { vipExpiry = e; } // Gia hạn gói VIP

    // getExpiryDate: Lấy ngày hết hạn gói VIP (từ IRenewable)
    Date getExpiryDate() const { return vipExpiry; }

    // isExpired: Kiểm tra gói VIP đã hết hạn so với ngày today chưa
    bool isExpired(const Date& today) const {
        if (vipExpiry.isOnOrAfter(today)) return false;
        else return true;
    }

    // renewExpiry: Gia hạn ngày hết hạn gói VIP mới
    bool renewExpiry(const Date& newExpiry) {
        vipExpiry = newExpiry;
        return true;
    }

    string getCustomerType() const { return "VIP"; }

    // getRentalLimit: VIP còn hạn mượn 10 món, hết hạn về 3 món
    int getRentalLimit(const Date& today) const {
        if (vipExpiry.isOnOrAfter(today)) return 10;
        else return 3;
    }

    // calculateDiscount: VIP còn hạn giảm 25%, hết hạn 0%
    double calculateDiscount(const Date& today) const {
        if (vipExpiry.isOnOrAfter(today)) return 0.25;
        else return 0.0;
    }

    // getBirthdayDiscount: Tháng sinh nhật giảm 35% (còn hạn) hoặc 25% (hết hạn)
    double getBirthdayDiscount(const Date& today) const {
        if (vipExpiry.isOnOrAfter(today)) return 0.35;
        else return 0.25;
    }

    // getExtraCols: Điền NgàySinh(0), GiớiTính(1), HạnVIP(2), PhíVIP(5)
    void getExtraCols(string cols[11]) const {
        cols[0] = getDateOfBirth().toString();
        cols[1] = getGender();
        cols[2] = vipExpiry.toString();
        cols[5] = to_string((long long)annualFee);
    }

    // display: In thông tin khách VIP
    void display() const {
        IndividualCustomer::display();
        cout << "Phân khúc: VIP | Phí: " << (long long)annualFee << " VNĐ | Hạn VIP: ";
        vipExpiry.display();
        cout << "\n";
    }
};

// NHÁNH 2: ĐỐI TÁC / TỔ CHỨC (PartnerCustomer) - Kế thừa Customer
class PartnerCustomer : public Customer {
protected:
    string orgName; // Tên tổ chức / quán cafe / CLB / đơn vị sự kiện

public:
    // PartnerCustomer (Constructor): Khởi tạo khách tổ chức
    PartnerCustomer(const string& id, const string& p, const string& mail,
                    const string& org, const string& addr, int borrowed = 0)
        : Customer(id, p, mail, addr, borrowed) {
        orgName = org;
    }

    string getCustomerGroup() const { return "Doi tac"; }
    string getName() const { return orgName; }

    // display: In thông tin chung của tổ chức
    void display() const {
        Customer::display();
        cout << "Tổ chức: " << orgName << "\n";
    }
};

// 2.1 Đối tác Quán Cafe (CafePartnerCustomer):
//     Hạn mức 80 món | Hợp đồng < 6 tháng: 25% | >= 6 tháng: 35%
class CafePartnerCustomer : public PartnerCustomer {
private:
    int contractMonths; // Số tháng ký hợp đồng

public:
    // CafePartnerCustomer (Constructor): Khởi tạo đối tác quán cafe
    CafePartnerCustomer(const string& id, const string& p, const string& mail,
                        const string& org, const string& addr, int months, int borrowed = 0)
        : PartnerCustomer(id, p, mail, org, addr, borrowed) {
        if (months > 0) contractMonths = months;
        else contractMonths = 1;
    }

    string getCustomerType() const { return "Cafe Partner"; }
    int getRentalLimit(const Date&) const { return 80; }

    // calculateDiscount: Hợp đồng từ 6 tháng giảm 35%, dưới 6 tháng giảm 25%
    double calculateDiscount(const Date&) const {
        if (contractMonths >= 6) return 0.35;
        else return 0.25;
    }

    // getExtraCols: Điền số tháng hợp đồng vào cột 6
    void getExtraCols(string cols[11]) const {
        cols[6] = to_string(contractMonths);
    }

    // display: In thông tin đối tác quán cafe
    void display() const {
        PartnerCustomer::display();
        cout << "Phân khúc: Quán Cafe | Hợp đồng: " << contractMonths << " tháng\n";
    }
};

// 2.2 Câu lạc bộ (ClubCustomer):
//     Hạn mức 20 món | <= 40 thành viên: 15% | > 40 thành viên: 20%
class ClubCustomer : public PartnerCustomer {
private:
    string clubType; // Loại hình CLB (Trường học, Cộng đồng, ...)
    int memberCount; // Số lượng thành viên

public:
    // ClubCustomer (Constructor): Khởi tạo khách câu lạc bộ
    ClubCustomer(const string& id, const string& p, const string& mail,
                 const string& org, const string& addr, const string& type,
                 int members, int borrowed = 0)
        : PartnerCustomer(id, p, mail, org, addr, borrowed) {
        clubType = type;
        if (members > 0) memberCount = members;
        else memberCount = 1;
    }

    string getCustomerType() const { return "Club"; }
    int getRentalLimit(const Date&) const { return 20; }

    // calculateDiscount: Trên 40 thành viên giảm 20%, ngược lại giảm 15%
    double calculateDiscount(const Date&) const {
        if (memberCount > 40) return 0.20;
        else return 0.15;
    }

    // getExtraCols: Điền LoạiCLB(7) và SốThànhViên(8)
    void getExtraCols(string cols[11]) const {
        cols[7] = clubType;
        cols[8] = to_string(memberCount);
    }

    // display: In thông tin câu lạc bộ
    void display() const {
        PartnerCustomer::display();
        cout << "Phân khúc: Câu lạc bộ | Loại: " << clubType << " | Thành viên: " << memberCount << "\n";
    }
};

// 2.3 Đối tác Sự kiện (EventPartnerCustomer):
//     Hạn mức 40 món | < 3 ngày: 15% | >= 3 ngày: 25%
class EventPartnerCustomer : public PartnerCustomer {
private:
    string eventName; // Tên sự kiện / chương trình
    int eventDays;    // Số ngày diễn ra sự kiện

public:
    // EventPartnerCustomer (Constructor): Khởi tạo đối tác sự kiện
    EventPartnerCustomer(const string& id, const string& p, const string& mail,
                         const string& org, const string& addr, const string& eName,
                         int days, int borrowed = 0)
        : PartnerCustomer(id, p, mail, org, addr, borrowed) {
        eventName = eName;
        if (days > 0) eventDays = days;
        else eventDays = 1;
    }

    string getCustomerType() const { return "Event Partner"; }
    int getRentalLimit(const Date&) const { return 40; }

    // calculateDiscount: Sự kiện từ 3 ngày giảm 25%, dưới 3 ngày giảm 15%
    double calculateDiscount(const Date&) const {
        if (eventDays >= 3) return 0.25;
        else return 0.15;
    }

    // getExtraCols: Điền TênSựKiện(9) và SốNgàySK(10)
    void getExtraCols(string cols[11]) const {
        cols[9] = eventName;
        cols[10] = to_string(eventDays);
    }

    // display: In thông tin đối tác sự kiện
    void display() const {
        PartnerCustomer::display();
        cout << "Phân khúc: Sự kiện | Tên SK: " << eventName << " | Thời lượng: " << eventDays << " ngày\n";
    }
};

#endif
