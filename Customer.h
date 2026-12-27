#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <iostream>
#include <string>

using namespace std;

// LỚP NGÀY THÁNG (Date) - Quản lý ngày/tháng/năm cho ngày sinh và hạn thẻ
class Date {
private:
    int day, month, year; // Ngày, tháng, năm

    static bool isLeap(int y);            // Kiểm tra năm nhuận
    static int daysInMonth(int m, int y); // Số ngày tối đa trong tháng

public:
    static bool isValid(int d, int m, int y); // Kiểm tra ngày hợp lệ
    Date(int d = 1, int m = 1, int y = 2026); // Khởi tạo ngày hợp lệ

    int getMonth() const;

    bool isOnOrAfter(const Date& o) const; // Kiểm tra ngày này >= ngày o
    string toString() const;               // Chuyển thành chuỗi "dd/mm/yyyy"
    void display() const;                  // In ngày tháng ra màn hình
};

// INTERFACE THUẦN: IRenewable - Dành cho KH có thẻ / gói ưu đãi cần gia hạn (HSSV, VIP)
class IRenewable {
public:
    virtual ~IRenewable() {}
    virtual bool isExpired(const Date& today) const = 0; // Đã hết hạn chưa
    virtual bool renewExpiry(const Date& newExpiry) = 0; // Gia hạn mới
    virtual Date getExpiryDate() const = 0;              // Lấy ngày hết hạn
};

// LỚP GỐC TRỪU TƯỢNG: Customer - Chứa thông tin và hành vi chung của mọi KH
class Customer {
private:
    string customerId;         // Mã khách hàng (VD: KH01, DT01)
    int currentBorrowed;       // Số món đồ đang mượn hiện tại
    static int totalCustomers; // Đếm tổng số khách hàng đang tồn tại

protected:
    string phone, email, address; // Số điện thoại, email, địa chỉ

public:
    Customer(const string& id, const string& p, const string& mail,
             const string& addr, int borrowed = 0);
    virtual ~Customer(); // Hàm hủy ảo giải phóng đúng lớp con

    static int getTotalCustomers(); // Lấy tổng số khách hàng hiện có

    // Các hàm getter
    string getCustomerId() const;
    int getCurrentBorrowedCount() const;

    // Các hàm setter cập nhật thông tin liên hệ
    void setPhone(const string& p);
    void setEmail(const string& m);
    void setAddress(const string& a);

    // Các phương thức thuần ảo (bắt buộc lớp con cài đặt)
    virtual string getName() const = 0;                            // Tên KH
    virtual double calculateDiscount(const Date& today) const = 0; // Giảm giá
    virtual int getRentalLimit(const Date& today) const = 0;       // Hạn mức

    // Phương thức ảo có hành vi mặc định
    virtual double getFinalDiscount(const Date& today) const; // % giảm giá thực tế hôm nay

    // Nghiệp vụ thuê / trả đồ
    bool canRent(int qty, const Date& today) const;
    bool borrowItems(int qty, const Date& today);
    bool returnItems(int qty);

    virtual void display() const; // In thông tin chung của khách hàng
};

// NHÁNH 1: KHÁCH CÁ NHÂN (IndividualCustomer) - Kế thừa Customer
class IndividualCustomer : public Customer {
private:
    Date dob;      // Ngày sinh
    string gender; // Giới tính

protected:
    string fullName; // Họ và tên

public:
    IndividualCustomer(const string& id, const string& p, const string& mail,
                       const string& name, const Date& d, const string& gen,
                       const string& addr, int borrowed = 0);

    string getName() const override;

    virtual double getBirthdayDiscount(const Date& today) const; // Mức giảm tháng sinh nhật
    double getFinalDiscount(const Date& today) const override;
    void display() const override;
};

// 1.1 Khách thường (RegularCustomer): Hạn mức 3 món | Mặc định 0% | Tháng SN 25%
class RegularCustomer : public IndividualCustomer {
public:
    RegularCustomer(const string& id, const string& p, const string& mail,
                    const string& name, const Date& d, const string& gen,
                    const string& addr, int borrowed = 0);

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    void display() const override;
};

// 1.2 Khách HSSV (StudentCustomer) - Đa kế thừa IndividualCustomer + IRenewable
//     Thẻ còn hạn: 5 món, giảm 15% (SN 30%) | Thẻ hết hạn: 3 món, giảm 0% (SN 25%)
class StudentCustomer : public IndividualCustomer, public IRenewable {
private:
    string studentID, schoolName; // MSSV và tên trường
    Date cardExpiry;              // Ngày hết hạn thẻ HSSV

public:
    StudentCustomer(const string& id, const string& p, const string& mail,
                    const string& name, const Date& d, const string& gen,
                    const string& addr, const string& sId, const string& school,
                    const Date& expiry, int borrowed = 0);

    // Thực thi interface IRenewable
    Date getExpiryDate() const override;
    bool isExpired(const Date& today) const override;
    bool renewExpiry(const Date& newExpiry) override;

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    double getBirthdayDiscount(const Date& today) const override;
    void display() const override;
};

// 1.3 Khách VIP (VIPCustomer) - Đa kế thừa IndividualCustomer + IRenewable
//     VIP còn hạn: 10 món, giảm 25% (SN 35%) | VIP hết hạn: 3 món, giảm 0% (SN 25%)
class VIPCustomer : public IndividualCustomer, public IRenewable {
private:
    Date vipExpiry;   // Ngày hết hạn gói VIP
    double annualFee; // Phí duy trì VIP hằng năm

public:
    VIPCustomer(const string& id, const string& p, const string& mail,
                const string& name, const Date& d, const string& gen,
                const string& addr, const Date& expiry, double fee = 120000.0, int borrowed = 0);

    // Thực thi interface IRenewable
    Date getExpiryDate() const override;
    bool isExpired(const Date& today) const override;
    bool renewExpiry(const Date& newExpiry) override;

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    double getBirthdayDiscount(const Date& today) const override;
    void display() const override;
};

// NHÁNH 2: ĐỐI TÁC / TỔ CHỨC (PartnerCustomer) - Kế thừa Customer
class PartnerCustomer : public Customer {
protected:
    string orgName; // Tên tổ chức / quán cafe / CLB / đơn vị sự kiện

public:
    PartnerCustomer(const string& id, const string& p, const string& mail,
                    const string& org, const string& addr, int borrowed = 0);

    string getName() const override;
    void display() const override;
};

// 2.1 Đối tác Quán Cafe (CafePartnerCustomer):
//     Hạn mức 80 món | Hợp đồng < 6 tháng: 25% | >= 6 tháng: 35%
class CafePartnerCustomer : public PartnerCustomer {
private:
    int contractMonths; // Số tháng ký hợp đồng

public:
    CafePartnerCustomer(const string& id, const string& p, const string& mail,
                        const string& org, const string& addr, int months, int borrowed = 0);

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    void display() const override;
};

// 2.2 Câu lạc bộ (ClubCustomer):
//     Hạn mức 20 món | <= 40 thành viên: 15% | > 40 thành viên: 20%
class ClubCustomer : public PartnerCustomer {
private:
    string clubType; // Loại hình CLB (Trường học, Cộng đồng, ...)
    int memberCount; // Số lượng thành viên

public:
    ClubCustomer(const string& id, const string& p, const string& mail,
                 const string& org, const string& addr, const string& type,
                 int members, int borrowed = 0);

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    void display() const override;
};

// 2.3 Đối tác Sự kiện (EventPartnerCustomer):
//     Hạn mức 40 món | < 3 ngày: 15% | >= 3 ngày: 25%
class EventPartnerCustomer : public PartnerCustomer {
private:
    string eventName; // Tên sự kiện / chương trình
    int eventDays;    // Số ngày diễn ra sự kiện

public:
    EventPartnerCustomer(const string& id, const string& p, const string& mail,
                         const string& org, const string& addr, const string& eName,
                         int days, int borrowed = 0);

    int getRentalLimit(const Date& today) const override;
    double calculateDiscount(const Date& today) const override;
    void display() const override;
};

#endif
