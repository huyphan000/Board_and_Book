#include "Customer.h"

// CÀI ĐẶT LỚP Date

// isLeap: Kiểm tra năm nhuận
bool Date::isLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

// daysInMonth: Trả về số ngày tối đa của tháng m trong năm y
int Date::daysInMonth(int m, int y) {
    if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
    if (m == 2) {
        if (isLeap(y)) return 29;
        else return 28;
    }
    return 31;
}

// isValid: Kiểm tra ngày/tháng/năm có tồn tại hợp lệ không
bool Date::isValid(int d, int m, int y) {
    return y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= daysInMonth(m, y);
}

// Date (Constructor): Khởi tạo ngày tháng và kiểm tra tính hợp lệ
Date::Date(int d, int m, int y) {
    if (y > 0) year = y;
    else year = 2026;

    if (m >= 1 && m <= 12) month = m;
    else month = 1;

    if (d >= 1 && d <= daysInMonth(month, year)) day = d;
    else day = 1;
}

int Date::getMonth() const { return month; }

// isOnOrAfter: Kiểm tra ngày này có lớn hơn hoặc bằng ngày o không
bool Date::isOnOrAfter(const Date& o) const {
    if (year != o.year) return year > o.year;
    if (month != o.month) return month > o.month;
    return day >= o.day;
}

// toString: Chuyển ngày thành chuỗi "dd/mm/yyyy"
string Date::toString() const {
    string dStr = to_string(day);
    if (day < 10) dStr = "0" + dStr;
    string mStr = to_string(month);
    if (month < 10) mStr = "0" + mStr;
    return dStr + "/" + mStr + "/" + to_string(year);
}

// display: In ngày tháng ra màn hình
void Date::display() const {
    cout << toString();
}

// CÀI ĐẶT LỚP GỐC TRỪU TƯỢNG Customer

// Khởi tạo giá trị ban đầu cho biến tĩnh totalCustomers
int Customer::totalCustomers = 0;

// Customer (Constructor): Khởi tạo thông tin cơ bản và tăng biến đếm tổng KH
Customer::Customer(const string& id, const string& p, const string& mail,
                   const string& addr, int borrowed) {
    customerId = id;
    phone = p;
    email = mail;
    address = addr;
    if (borrowed >= 0) currentBorrowed = borrowed;
    else currentBorrowed = 0;
    totalCustomers++;
}

// ~Customer: Hàm hủy ảo giảm biến đếm tổng KH
Customer::~Customer() {
    totalCustomers--;
}

int Customer::getTotalCustomers() { return totalCustomers; }
string Customer::getCustomerId() const { return customerId; }
int Customer::getCurrentBorrowedCount() const { return currentBorrowed; }

void Customer::setPhone(const string& p) { if (!p.empty()) phone = p; }
void Customer::setEmail(const string& m) { if (!m.empty()) email = m; }
void Customer::setAddress(const string& a) { if (!a.empty()) address = a; }

// getFinalDiscount: Tính % giảm giá thực tế hôm nay
double Customer::getFinalDiscount(const Date& today) const {
    return calculateDiscount(today);
}

// canRent: Kiểm tra khách có đủ hạn mức để mượn thêm qty món không
bool Customer::canRent(int qty, const Date& today) const {
    return qty > 0 && currentBorrowed + qty <= getRentalLimit(today);
}

// borrowItems: Cộng thêm số món đang mượn nếu hợp lệ
bool Customer::borrowItems(int qty, const Date& today) {
    if (!canRent(qty, today)) return false;
    currentBorrowed += qty;
    return true;
}

// returnItems: Trừ bớt số món đang mượn khi khách trả đồ
bool Customer::returnItems(int qty) {
    if (qty <= 0 || qty > currentBorrowed) return false;
    currentBorrowed -= qty;
    return true;
}

// display: In thông tin chung của khách hàng
void Customer::display() const {
    cout << "------------------------------------------\n";
    cout << "Mã KH: " << customerId << " | SĐT: " << phone << "\n";
    cout << "Email: " << email << " | Địa chỉ: " << address << "\n";
    cout << "Đang mượn: " << currentBorrowed << " món\n";
}

// CÀI ĐẶT NHÁNH 1: KHÁCH CÁ NHÂN (IndividualCustomer & 3 lớp con)

IndividualCustomer::IndividualCustomer(
    const string& id, const string& p, const string& mail,
    const string& name, const Date& d, const string& gen,
    const string& addr, int borrowed)
    : Customer(id, p, mail, addr, borrowed) {
    dob = d;
    gender = gen;
    fullName = name;
}

string IndividualCustomer::getName() const { return fullName; }

// getBirthdayDiscount: Mức giảm tháng sinh nhật mặc định 25%
double IndividualCustomer::getBirthdayDiscount(const Date&) const {
    return 0.25;
}

// getFinalDiscount: Trùng tháng sinh nhật lấy mức giảm SN, ngược lại lấy mặc định
double IndividualCustomer::getFinalDiscount(const Date& today) const {
    if (dob.getMonth() == today.getMonth())
        return getBirthdayDiscount(today);
    return calculateDiscount(today);
}

void IndividualCustomer::display() const {
    Customer::display();
    cout << "Họ tên: " << fullName << " | Giới tính: " << gender
         << " | Ngày sinh: ";
    dob.display();
    cout << "\n";
}

// 1.1 RegularCustomer

RegularCustomer::RegularCustomer(
    const string& id, const string& p, const string& mail,
    const string& name, const Date& d, const string& gen,
    const string& addr, int borrowed)
    : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {}

int RegularCustomer::getRentalLimit(const Date&) const { return 3; }
double RegularCustomer::calculateDiscount(const Date&) const {
    return 0.0;
}

void RegularCustomer::display() const {
    IndividualCustomer::display();
    cout << "Phân khúc: Khách thường\n";
}

// 1.2 StudentCustomer

StudentCustomer::StudentCustomer(
    const string& id, const string& p, const string& mail,
    const string& name, const Date& d, const string& gen,
    const string& addr, const string& sId, const string& school,
    const Date& expiry, int borrowed)
    : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {
    studentID = sId;
    schoolName = school;
    cardExpiry = expiry;
}

// getExpiryDate: Lấy ngày hết hạn thẻ HSSV (từ IRenewable)
Date StudentCustomer::getExpiryDate() const { return cardExpiry; }

// isExpired: Kiểm tra thẻ HSSV đã hết hạn so với ngày today chưa
bool StudentCustomer::isExpired(const Date& today) const {
    return !cardExpiry.isOnOrAfter(today);
}

// renewExpiry: Gia hạn thẻ HSSV (hạn mới phải sau hạn cũ)
bool StudentCustomer::renewExpiry(const Date& newExpiry) {
    if (cardExpiry.isOnOrAfter(newExpiry)) return false;
    cardExpiry = newExpiry;
    return true;
}

// getRentalLimit: Thẻ còn hạn mượn 5 món, hết hạn về 3 món
int StudentCustomer::getRentalLimit(const Date& today) const {
    if (!isExpired(today)) return 5;
    else return 3;
}

// calculateDiscount: Thẻ còn hạn giảm 15%, hết hạn 0%
double StudentCustomer::calculateDiscount(const Date& today) const {
    if (!isExpired(today)) return 0.15;
    else return 0.0;
}

// getBirthdayDiscount: Tháng sinh nhật giảm 30% (còn hạn) hoặc 25% (hết hạn)
double StudentCustomer::getBirthdayDiscount(const Date& today) const {
    if (!isExpired(today)) return 0.30;
    else return 0.25;
}

void StudentCustomer::display() const {
    IndividualCustomer::display();
    cout << "Phân khúc: HSSV | MSSV: " << studentID
         << " | Trường: " << schoolName << " | Hạn thẻ: ";
    cardExpiry.display();
    cout << "\n";
}

// 1.3 VIPCustomer

VIPCustomer::VIPCustomer(
    const string& id, const string& p, const string& mail,
    const string& name, const Date& d, const string& gen,
    const string& addr, const Date& expiry, double fee, int borrowed)
    : IndividualCustomer(id, p, mail, name, d, gen, addr, borrowed) {
    vipExpiry = expiry;
    if (fee >= 0) annualFee = fee;
    else annualFee = 120000.0;
}

// getExpiryDate: Lấy ngày hết hạn gói VIP (từ IRenewable)
Date VIPCustomer::getExpiryDate() const { return vipExpiry; }

// isExpired: Kiểm tra gói VIP đã hết hạn so với ngày today chưa
bool VIPCustomer::isExpired(const Date& today) const {
    return !vipExpiry.isOnOrAfter(today);
}

// renewExpiry: Gia hạn gói VIP (hạn mới phải sau hạn cũ)
bool VIPCustomer::renewExpiry(const Date& newExpiry) {
    if (vipExpiry.isOnOrAfter(newExpiry)) return false;
    vipExpiry = newExpiry;
    return true;
}

// getRentalLimit: VIP còn hạn mượn 10 món, hết hạn về 3 món
int VIPCustomer::getRentalLimit(const Date& today) const {
    if (!isExpired(today)) return 10;
    else return 3;
}

// calculateDiscount: VIP còn hạn giảm 25%, hết hạn 0%
double VIPCustomer::calculateDiscount(const Date& today) const {
    if (!isExpired(today)) return 0.25;
    else return 0.0;
}

// getBirthdayDiscount: Tháng sinh nhật giảm 35% (còn hạn) hoặc 25% (hết hạn)
double VIPCustomer::getBirthdayDiscount(const Date& today) const {
    if (!isExpired(today)) return 0.35;
    else return 0.25;
}

void VIPCustomer::display() const {
    IndividualCustomer::display();
    cout << "Phân khúc: VIP | Phí: " << (long long)annualFee
         << " VNĐ | Hạn VIP: ";
    vipExpiry.display();
    cout << "\n";
}

// CÀI ĐẶT NHÁNH 2: ĐỐI TÁC / TỔ CHỨC (PartnerCustomer & 3 lớp con)

PartnerCustomer::PartnerCustomer(
    const string& id, const string& p, const string& mail,
    const string& org, const string& addr, int borrowed)
    : Customer(id, p, mail, addr, borrowed) {
    orgName = org;
}

string PartnerCustomer::getName() const { return orgName; }

void PartnerCustomer::display() const {
    Customer::display();
    cout << "Tổ chức: " << orgName << "\n";
}

// 2.1 CafePartnerCustomer

CafePartnerCustomer::CafePartnerCustomer(
    const string& id, const string& p, const string& mail,
    const string& org, const string& addr, int months, int borrowed)
    : PartnerCustomer(id, p, mail, org, addr, borrowed) {
    if (months > 0) contractMonths = months;
    else contractMonths = 1;
}

int CafePartnerCustomer::getRentalLimit(const Date&) const {
    return 80;
}

// calculateDiscount: Hợp đồng từ 6 tháng giảm 35%, dưới 6 tháng giảm 25%
double CafePartnerCustomer::calculateDiscount(const Date&) const {
    if (contractMonths >= 6) return 0.35;
    else return 0.25;
}

void CafePartnerCustomer::display() const {
    PartnerCustomer::display();
    cout << "Phân khúc: Quán Cafe | Hợp đồng: "
         << contractMonths << " tháng\n";
}

// 2.2 ClubCustomer

ClubCustomer::ClubCustomer(
    const string& id, const string& p, const string& mail,
    const string& org, const string& addr, const string& type,
    int members, int borrowed)
    : PartnerCustomer(id, p, mail, org, addr, borrowed) {
    clubType = type;
    if (members > 0) memberCount = members;
    else memberCount = 1;
}

int ClubCustomer::getRentalLimit(const Date&) const { return 20; }

// calculateDiscount: Trên 40 thành viên giảm 20%, ngược lại giảm 15%
double ClubCustomer::calculateDiscount(const Date&) const {
    if (memberCount > 40) return 0.20;
    else return 0.15;
}

void ClubCustomer::display() const {
    PartnerCustomer::display();
    cout << "Phân khúc: Câu lạc bộ | Loại: " << clubType
         << " | Thành viên: " << memberCount << "\n";
}

// 2.3 EventPartnerCustomer

EventPartnerCustomer::EventPartnerCustomer(
    const string& id, const string& p, const string& mail,
    const string& org, const string& addr, const string& eName,
    int days, int borrowed)
    : PartnerCustomer(id, p, mail, org, addr, borrowed) {
    eventName = eName;
    if (days > 0) eventDays = days;
    else eventDays = 1;
}

int EventPartnerCustomer::getRentalLimit(const Date&) const {
    return 40;
}

// calculateDiscount: Sự kiện từ 3 ngày giảm 25%, dưới 3 ngày giảm 15%
double EventPartnerCustomer::calculateDiscount(const Date&) const {
    if (eventDays >= 3) return 0.25;
    else return 0.15;
}

void EventPartnerCustomer::display() const {
    PartnerCustomer::display();
    cout << "Phân khúc: Sự kiện | Tên SK: " << eventName
         << " | Thời lượng: " << eventDays << " ngày\n";
}
