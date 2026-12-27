#include <iostream>
#include <string>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#endif
#include "Customer.h"

using namespace std;

const int MAX_KH = 100; // Số lượng khách hàng tối đa trong mảng

// toLowerStr: Chuyển chuỗi về chữ thường để tìm kiếm không phân biệt hoa/thường
string toLowerStr(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] += ('a' - 'A');
    return s;
}

// inputInt: Nhập số nguyên an toàn, tránh lặp vô hạn khi người dùng gõ chữ
int inputInt(const string& label) {
    int x = 0;
    while (true) {
        cout << label;
        if (cin >> x) {
            cin.ignore(1000, '\n');
            return x;
        }
        if (cin.eof()) return 0;
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Vui lòng nhập số hợp lệ!\n";
    }
}

// inputDate: Hỗ trợ nhập cả "dd/mm/yyyy", "dd-mm-yyyy" hoặc "dd mm yyyy"
Date inputDate(const string& label) {
    while (true) {
        cout << label << " (dd/mm/yyyy): ";
        string s;
        if (!getline(cin, s)) return Date();
        for (int i = 0; i < (int)s.length(); i++) {
            if (s[i] == '/' || s[i] == '-') s[i] = ' ';
        }
        stringstream ss(s);
        int d, m, y;
        char extra;
        if (ss >> d >> m >> y && !(ss >> extra)
            && Date::isValid(d, m, y)) {
            return Date(d, m, y);
        }
        cout << "Ngày không hợp lệ! Vui lòng nhập lại (VD: 12/12/2027).\n";
    }
}

// findIndexById: Tìm vị trí (index) của khách hàng theo mã KH, không thấy trả về -1
int findIndexById(Customer* ds[], int n, const string& id) {
    for (int i = 0; i < n; i++)
        if (ds[i]->getCustomerId() == id) return i;
    return -1;
}

// findById: Tìm con trỏ khách hàng theo mã KH trong mảng ds[]
Customer* findById(Customer* ds[], int n, const string& id) {
    int idx = findIndexById(ds, n, id);
    if (idx != -1) return ds[idx];
    else return NULL;
}

// printInfo: In chi tiết thông tin, hạn mức và % giảm giá hôm nay của 1 khách hàng
void printInfo(const Customer* c, const Date& today) {
    c->display();
    int defPct = (int)(c->calculateDiscount(today) * 100 + 0.5);
    int nowPct = (int)(c->getFinalDiscount(today) * 100 + 0.5);
    cout << "Hạn mức: " << c->getRentalLimit(today) << " món"
         << " | Giảm mặc định: " << defPct << "%"
         << " | Giảm hôm nay: " << nowPct << "%";
    const IRenewable* r = dynamic_cast<const IRenewable*>(c);
    if (r != NULL && r->isExpired(today))
        cout << " [HẾT HẠN THẺ/VIP]";
    cout << "\n";
}

// inputCustomer: Nhập thông tin theo thứ tự tự nhiên và tạo đúng loại khách hàng (1-6)
Customer* inputCustomer(Customer* ds[], int n, const Date& today) {
    cout << "\n1.Khách thường  2.HSSV  3.VIP  4.Quán Cafe  5.CLB  6.Sự kiện\n";
    int type = inputInt("Chọn loại (1-6): ");
    if (type < 1 || type > 6) type = 1;

    // 1. Nhập Mã KH và kiểm tra rỗng / trùng lặp
    string id;
    do {
        cout << "Mã KH: "; getline(cin, id);
        if (id.empty()) cout << "Mã KH không được để trống!\n";
        else if (findById(ds, n, id) != NULL) cout << "Mã đã tồn tại!\n";
    } while (id.empty() || findById(ds, n, id) != NULL);

    // 2. Nhập tên và thông tin định danh trước
    string name, gen, org;
    Date dob;
    if (type <= 3) {
        cout << "Họ tên: "; getline(cin, name);
        dob = inputDate("Ngày sinh");
        cout << "Giới tính: "; getline(cin, gen);
    } else {
        cout << "Tên tổ chức: "; getline(cin, org);
    }

    // 3. Nhập thông tin liên hệ chung
    string phone, email, addr;
    cout << "SĐT: "; getline(cin, phone);
    cout << "Email: "; getline(cin, email);
    cout << "Địa chỉ: "; getline(cin, addr);

    // 4. Nhập thông tin riêng từng phân khúc và khởi tạo đối tượng
    Customer* obj = NULL;
    if (type == 1) {
        obj = new RegularCustomer(id, phone, email, name, dob, gen, addr, 0);
    } else if (type == 2) {
        string sId, school;
        cout << "MSSV: "; getline(cin, sId);
        cout << "Trường: "; getline(cin, school);
        obj = new StudentCustomer(id, phone, email, name, dob, gen, addr, sId, school, inputDate("Hạn thẻ"), 0);
    } else if (type == 3) {
        Date exp = inputDate("Hạn VIP");
        double fee = inputInt("Phí VIP: ");
        obj = new VIPCustomer(id, phone, email, name, dob, gen, addr, exp, fee, 0);
    } else if (type == 4) {
        int months = inputInt("Số tháng hợp đồng: ");
        obj = new CafePartnerCustomer(id, phone, email, org, addr, months, 0);
    } else if (type == 5) {
        string cType;
        cout << "Loại CLB: "; getline(cin, cType);
        int mem = inputInt("Số thành viên: ");
        obj = new ClubCustomer(id, phone, email, org, addr, cType, mem, 0);
    } else {
        string eName;
        cout << "Tên sự kiện: "; getline(cin, eName);
        int days = inputInt("Số ngày: ");
        obj = new EventPartnerCustomer(id, phone, email, org, addr, eName, days, 0);
    }

    // 5. Nhập số món đang mượn sau cùng và kiểm tra hạn mức
    int borrowed = inputInt("Đang mượn (0 nếu là khách mới, tối đa " + to_string(obj->getRentalLimit(today)) + " món): ");
    if (borrowed > 0) {
        if (!obj->borrowItems(borrowed, today)) {
            cout << "Số món mượn ban đầu vượt hạn mức (" << obj->getRentalLimit(today)
                 << " món) -> Đặt mặc định là 0 món!\n";
        }
    }
    return obj;
}

// editCustomer: Sửa SĐT, email, địa chỉ hoặc gia hạn thẻ HSSV / gói VIP
void editCustomer(Customer* ds[], int n, const Date& today) {
    string id;
    cout << "Nhập mã KH cần sửa: "; getline(cin, id);
    Customer* c = findById(ds, n, id);
    if (c == NULL) { cout << "Không tìm thấy khách hàng!\n"; return; }

    printInfo(c, today);
    cout << "1. Sửa SĐT   2. Sửa Email   3. Sửa Địa chỉ   4. Gia hạn thẻ HSSV / VIP\n";
    int opt = inputInt("Chọn: ");

    string val;
    if (opt == 1) {
        cout << "SĐT mới: "; getline(cin, val);
        if (!val.empty()) { c->setPhone(val); cout << "Đã cập nhật SĐT!\n"; }
        else cout << "SĐT trống, không thay đổi!\n";
    } else if (opt == 2) {
        cout << "Email mới: "; getline(cin, val);
        if (!val.empty()) { c->setEmail(val); cout << "Đã cập nhật Email!\n"; }
        else cout << "Email trống, không thay đổi!\n";
    } else if (opt == 3) {
        cout << "Địa chỉ mới: "; getline(cin, val);
        if (!val.empty()) { c->setAddress(val); cout << "Đã cập nhật Địa chỉ!\n"; }
        else cout << "Địa chỉ trống, không thay đổi!\n";
    } else if (opt == 4) {
        IRenewable* r = dynamic_cast<IRenewable*>(c);
        if (r == NULL) {
            cout << "Loại khách hàng này không có thẻ / "
                 << "gói VIP để gia hạn!\n";
            return;
        }
        cout << "Hạn hiện tại: " << r->getExpiryDate().toString() << "\n";
        Date newExp = inputDate("Nhập ngày hết hạn mới");
        if (r->renewExpiry(newExp)) cout << "Gia hạn thành công!\n";
        else cout << "Ngày gia hạn mới phải sau hạn hiện tại!\n";
    } else {
        cout << "Lựa chọn không hợp lệ!\n";
    }
}

// deleteCustomer: Xóa khách hàng (chặn xóa nếu khách vẫn đang mượn đồ)
void deleteCustomer(Customer* ds[], int& n) {
    string id;
    cout << "Nhập mã KH cần xóa: "; getline(cin, id);
    int idx = findIndexById(ds, n, id);
    if (idx == -1) { cout << "Không tìm thấy khách hàng!\n"; return; }

    // Ràng buộc nghiệp vụ: Phải trả hết đồ mới được xóa khách hàng
    if (ds[idx]->getCurrentBorrowedCount() > 0) {
        cout << "Không thể xóa! Khách này vẫn đang mượn "
             << ds[idx]->getCurrentBorrowedCount() << " món đồ chưa trả.\n";
        return;
    }

    // Gọi delete -> tự động chạy virtual ~Customer() và giảm totalCustomers--
    delete ds[idx];
    for (int i = idx; i < n - 1; i++) {
        ds[i] = ds[i + 1];
    }
    n--;
    cout << "Đã xóa khách hàng " << id << "!\n";
}

// filterCustomers: Lọc danh sách khách đang mượn đồ hoặc khách hết hạn thẻ/VIP
void filterCustomers(Customer* ds[], int n, const Date& today) {
    cout << "1. Khách đang mượn đồ (> 0 món)   2. Khách hết hạn thẻ HSSV / VIP\n";
    int opt = inputInt("Chọn: ");

    int found = 0;
    for (int i = 0; i < n; i++) {
        const IRenewable* r = dynamic_cast<const IRenewable*>(ds[i]);
        if (opt == 1 && ds[i]->getCurrentBorrowedCount() > 0) {
            printInfo(ds[i], today);
            found++;
        } else if (opt == 2 && r != NULL && r->isExpired(today)) {
            printInfo(ds[i], today);
            found++;
        }
    }
    if (found == 0) cout << "Không có khách hàng nào phù hợp điều kiện lọc!\n";
}

// addSample: Nạp nhanh 6 khách hàng mẫu (đủ 6 loại) để test
void addSample(Customer* ds[], int& n) {
    int added = 0;
    if (n < MAX_KH && !findById(ds, n, "KH01")) { ds[n++] = new RegularCustomer("KH01", "0901111111", "an@gmail.com", "Nguyễn Văn An", Date(15, 12, 2003), "Nam", "Quận 1, TP.HCM", 1); added++; }
    if (n < MAX_KH && !findById(ds, n, "KH02")) { ds[n++] = new StudentCustomer("KH02", "0902222222", "binh@hcmus.edu.vn", "Trần Thị Bình", Date(20, 12, 2005), "Nữ", "Thủ Đức, TP.HCM", "24130203", "ĐH KHTN", Date(31, 12, 2027), 2); added++; }
    if (n < MAX_KH && !findById(ds, n, "KH03")) { ds[n++] = new VIPCustomer("KH03", "0903333333", "cuong@gmail.com", "Lê Hoàng Cường", Date(10, 5, 1998), "Nam", "Quận 3, TP.HCM", Date(30, 6, 2027), 120000, 4); added++; }
    if (n < MAX_KH && !findById(ds, n, "DT01")) { ds[n++] = new CafePartnerCustomer("DT01", "0904444444", "contact@boardcafe.vn", "BoardGame Coffee", "Quận 10, TP.HCM", 12, 25); added++; }
    if (n < MAX_KH && !findById(ds, n, "DT02")) { ds[n++] = new ClubCustomer("DT02", "0905555555", "clb@hcmus.edu.vn", "CLB BoardGame KHTN", "Quận 5, TP.HCM", "Trường học", 55, 10); added++; }
    if (n < MAX_KH && !findById(ds, n, "DT03")) { ds[n++] = new EventPartnerCustomer("DT03", "0906666666", "event@fpt.vn", "FPT Teambuilding", "Quận 7, TP.HCM", "Summer Camp", 3, 18); added++; }
    cout << "Đã nạp thêm " << added << " khách hàng mẫu!\n";
}

// main: Hàm chính chạy menu quản lý khách hàng
int main() {
    // Bật hỗ trợ nhập / xuất tiếng Việt UTF-8 trên console Windows
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Date today(6, 12, 2026);
    Customer* ds[MAX_KH]; // Mảng con trỏ lưu đa hình các loại KH
    int n = 0, choice = -1;

    do {
        cout << "\n===== QUẢN LÝ KHÁCH HÀNG (" << today.toString() << " | Tổng: " << Customer::getTotalCustomers() << ") =====\n";
        cout << "1. Thêm KH      2. Nạp mẫu       3. Xem DS        4. Tìm theo tên\n";
        cout << "5. Sửa/Gia hạn  6. Xóa KH        7. Thuê đồ       8. Trả đồ\n";
        cout << "9. Lọc KH       10. Đổi ngày     0. Thoát\nChọn: ";

        // Tránh lặp vô hạn nếu người dùng nhập chữ thay vì số
        if (!(cin >> choice)) {
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Vui lòng nhập số từ 0 đến 10!\n";
            choice = -1;
            continue;
        }
        cin.ignore();

        if (choice == 1) {
            if (n >= MAX_KH) {
                cout << "Danh sách đã đầy (tối đa " << MAX_KH << " khách hàng)!\n";
            } else {
                ds[n] = inputCustomer(ds, n, today);
                n++;
                cout << "Đã thêm khách hàng thành công!\n";
            }
        } else if (choice == 2) {
            addSample(ds, n);
        } else if (choice == 3) {
            if (n == 0) cout << "Danh sách khách hàng đang trống!\n";
            else for (int i = 0; i < n; i++) printInfo(ds[i], today);
        } else if (choice == 4) {
            string key;
            cout << "Nhập tên cần tìm: "; getline(cin, key);
            int found = 0;
            for (int i = 0; i < n; i++) {
                if (toLowerStr(ds[i]->getName()).find(toLowerStr(key)) != string::npos) {
                    printInfo(ds[i], today);
                    found++;
                }
            }
            if (found == 0) cout << "Không tìm thấy!\n";
        } else if (choice == 5) {
            editCustomer(ds, n, today);
        } else if (choice == 6) {
            deleteCustomer(ds, n);
        } else if (choice == 7 || choice == 8) {
            string id;
            cout << "Mã KH: "; getline(cin, id);
            Customer* c = findById(ds, n, id);
            if (!c) { cout << "Không tìm thấy!\n"; continue; }
            int qty = inputInt("Số lượng: ");
            bool ok = false;
            if (choice == 7) ok = c->borrowItems(qty, today);
            else ok = c->returnItems(qty);
            if (ok) cout << "Cập nhật số lượng mượn thành công!\n";
            else cout << "Thất bại (số lượng không hợp lệ / vượt hạn mức)!\n";
        } else if (choice == 9) {
            filterCustomers(ds, n, today);
        } else if (choice == 10) {
            today = inputDate("Ngày mới");
            cout << "Đã đổi ngày hiện tại sang " << today.toString() << "!\n";
        }
    } while (choice != 0);

    // Giải phóng bộ nhớ động trước khi thoát chương trình
    for (int i = 0; i < n; i++) delete ds[i];
    return 0;
}
