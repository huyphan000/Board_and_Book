#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "Customer_File.cpp"

using namespace std;

const int MAX_KH = 100;             // Số lượng khách hàng tối đa trong mảng
string CSV_FILE = "customers.csv";  // Đường dẫn file CSV

// getExeFolder: Lấy đường dẫn thư mục chứa file .exe để luôn lưu customers.csv đúng thư mục dự án
string getExeFolder(const char* exePath) {
    string path = exePath;
    int pos = (int)path.find_last_of("\\/");
    if (pos != (int)string::npos) return path.substr(0, pos + 1);
    return "";
}

// toLowerStr: Chuyển chuỗi về chữ thường để tìm kiếm không phân biệt hoa/thường
string toLowerStr(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] += ('a' - 'A');
    return s;
}

// inputDate: Nhập ngày tháng năm từ bàn phím và trả về đối tượng Date
Date inputDate(const string& label) {
    int d, m, y;
    cout << label << " (ngày tháng năm): ";
    cin >> d >> m >> y;
    cin.ignore();
    return Date(d, m, y);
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

// saveAndNotify: Lưu file CSV và báo lỗi nếu Excel đang mở khóa file
void saveAndNotify(Customer* ds[], int n, const Date& today) {
    if (saveCustomersCSV(ds, n, today, CSV_FILE))
        cout << "Đã tự động lưu vào " << CSV_FILE << "!\n";
    else
        cout << "Cảnh báo: Chưa ghi được " << CSV_FILE << " (hãy đóng Excel trước)!\n";
}

// printInfo: In chi tiết thông tin, hạn mức và % giảm giá hôm nay của 1 khách hàng
void printInfo(const Customer* c, const Date& today) {
    c->display();
    cout << "Hạn mức: " << c->getRentalLimit(today) << " món"
         << " | Giảm mặc định: " << (int)(c->calculateDiscount(today) * 100 + 0.5) << "%"
         << " | Giảm hôm nay: " << (int)(c->getFinalDiscount(today) * 100 + 0.5) << "%";
    if (c->isExpired(today)) cout << " [HẾT HẠN THẺ/VIP]";
    cout << "\n";
}

// inputCustomer: Nhập thông tin từ bàn phím và tạo đối tượng đúng loại khách hàng (1-6)
Customer* inputCustomer(Customer* ds[], int n, const Date& today) {
    int type = 0;
    cout << "\n1.Khách thường  2.HSSV  3.VIP  4.Quán Cafe  5.CLB  6.Sự kiện\nChọn loại (1-6): ";
    cin >> type;
    cin.ignore();
    if (type < 1 || type > 6) type = 1;

    // Nhập mã KH và kiểm tra trùng lặp
    string id, phone, email, addr;
    do {
        cout << "Mã KH: "; getline(cin, id);
        if (findById(ds, n, id) != NULL) cout << "Mã đã tồn tại!\n";
    } while (findById(ds, n, id) != NULL);

    // Nhập thông tin chung của mọi khách hàng
    int borrowed;
    cout << "SĐT: "; getline(cin, phone);
    cout << "Email: "; getline(cin, email);
    cout << "Địa chỉ: "; getline(cin, addr);
    cout << "Đang mượn (0 nếu là khách mới): "; cin >> borrowed; cin.ignore();

    Customer* obj = NULL;

    // Nhánh 1: Khách cá nhân (Regular, Student, VIP)
    if (type <= 3) {
        string name, gen;
        cout << "Họ tên: "; getline(cin, name);
        Date dob = inputDate("Ngày sinh");
        cout << "Giới tính: "; getline(cin, gen);

        if (type == 1) {
            obj = new RegularCustomer(id, phone, email, name, dob, gen, addr, 0);
        } else if (type == 2) {
            string sId, school;
            cout << "MSSV: "; getline(cin, sId);
            cout << "Trường: "; getline(cin, school);
            obj = new StudentCustomer(id, phone, email, name, dob, gen, addr, sId, school, inputDate("Hạn thẻ"), 0);
        } else {
            double fee;
            Date exp = inputDate("Hạn VIP");
            cout << "Phí VIP: "; cin >> fee; cin.ignore();
            obj = new VIPCustomer(id, phone, email, name, dob, gen, addr, exp, fee, 0);
        }
    }
    // Nhánh 2: Đối tác / tổ chức (Cafe, Club, Event)
    else {
        string org;
        cout << "Tên tổ chức: "; getline(cin, org);
        if (type == 4) {
            int months;
            cout << "Số tháng hợp đồng: "; cin >> months; cin.ignore();
            obj = new CafePartnerCustomer(id, phone, email, org, addr, months, 0);
        } else if (type == 5) {
            string cType; int mem;
            cout << "Loại CLB: "; getline(cin, cType);
            cout << "Số thành viên: "; cin >> mem; cin.ignore();
            obj = new ClubCustomer(id, phone, email, org, addr, cType, mem, 0);
        } else {
            string eName; int days;
            cout << "Tên sự kiện: "; getline(cin, eName);
            cout << "Số ngày: "; cin >> days; cin.ignore();
            obj = new EventPartnerCustomer(id, phone, email, org, addr, eName, days, 0);
        }
    }

    // Kiểm tra số lượng đang mượn ban đầu không được vượt hạn mức cho phép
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
    cout << "1. Sửa SĐT   2. Sửa Email   3. Sửa Địa chỉ   4. Gia hạn thẻ HSSV / VIP\nChọn: ";
    int opt; cin >> opt; cin.ignore();

    string val;
    if (opt == 1) {
        cout << "SĐT mới: "; getline(cin, val);
        c->setPhone(val);
    } else if (opt == 2) {
        cout << "Email mới: "; getline(cin, val);
        c->setEmail(val);
    } else if (opt == 3) {
        cout << "Địa chỉ mới: "; getline(cin, val);
        c->setAddress(val);
    } else if (opt == 4) {
        Date newExp = inputDate("Nhập ngày hết hạn mới");
        if (c->renewExpiry(newExp)) cout << "Gia hạn thành công!\n";
        else { cout << "Loại khách hàng này không có thẻ / gói VIP để gia hạn!\n"; return; }
    } else {
        cout << "Lựa chọn không hợp lệ!\n";
        return;
    }

    saveAndNotify(ds, n, today);
}

// deleteCustomer: Xóa khách hàng (chặn xóa nếu khách vẫn đang mượn đồ)
void deleteCustomer(Customer* ds[], int& n, const Date& today) {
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
    saveAndNotify(ds, n, today);
}

// filterCustomers: Lọc danh sách khách đang mượn đồ hoặc khách hết hạn thẻ/VIP
void filterCustomers(Customer* ds[], int n, const Date& today) {
    cout << "1. Khách đang mượn đồ (> 0 món)   2. Khách hết hạn thẻ HSSV / VIP\nChọn: ";
    int opt; cin >> opt; cin.ignore();

    int found = 0;
    for (int i = 0; i < n; i++) {
        if (opt == 1 && ds[i]->getCurrentBorrowedCount() > 0) {
            printInfo(ds[i], today);
            found++;
        } else if (opt == 2 && ds[i]->isExpired(today)) {
            printInfo(ds[i], today);
            found++;
        }
    }
    if (found == 0) cout << "Không có khách hàng nào phù hợp điều kiện lọc!\n";
}

// addSample: Nạp nhanh 6 khách hàng mẫu (đủ 6 loại) để test và tự động lưu CSV
void addSample(Customer* ds[], int& n, const Date& today) {
    if (n + 6 > MAX_KH) return;
    if (!findById(ds, n, "KH01")) ds[n++] = new RegularCustomer("KH01", "0901111111", "an@gmail.com", "Nguyễn Văn An", Date(15, 12, 2003), "Nam", "Quận 1, TP.HCM", 1);
    if (!findById(ds, n, "KH02")) ds[n++] = new StudentCustomer("KH02", "0902222222", "binh@hcmus.edu.vn", "Trần Thị Bình", Date(20, 12, 2005), "Nữ", "Thủ Đức, TP.HCM", "24130203", "ĐH KHTN", Date(31, 12, 2027), 2);
    if (!findById(ds, n, "KH03")) ds[n++] = new VIPCustomer("KH03", "0903333333", "cuong@gmail.com", "Lê Hoàng Cường", Date(10, 5, 1998), "Nam", "Quận 3, TP.HCM", Date(30, 6, 2027), 120000, 4);
    if (!findById(ds, n, "DT01")) ds[n++] = new CafePartnerCustomer("DT01", "0904444444", "contact@boardcafe.vn", "BoardGame Coffee", "Quận 10, TP.HCM", 12, 25);
    if (!findById(ds, n, "DT02")) ds[n++] = new ClubCustomer("DT02", "0905555555", "clb@hcmus.edu.vn", "CLB BoardGame KHTN", "Quận 5, TP.HCM", "Trường học", 55, 10);
    if (!findById(ds, n, "DT03")) ds[n++] = new EventPartnerCustomer("DT03", "0906666666", "event@fpt.vn", "FPT Teambuilding", "Quận 7, TP.HCM", "Summer Camp", 3, 18);
    saveAndNotify(ds, n, today);
}

// main: Hàm chính chạy menu quản lý khách hàng
int main(int argc, char* argv[]) {
    // Bật hỗ trợ nhập / xuất tiếng Việt UTF-8 trên console Windows
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    if (argc > 0) {
        CSV_FILE = getExeFolder(argv[0]) + "customers.csv";
    }
    Date today(6, 12, 2026);
    Customer* ds[MAX_KH]; // Mảng con trỏ lớp cơ sở lưu đa hình các loại khách hàng
    int n = 0, choice = -1;

    // Tự động đọc danh sách khách hàng cũ từ file CSV ngay khi mở chương trình
    int loaded = loadCustomersCSV(ds, n, MAX_KH, CSV_FILE);
    if (loaded > 0) cout << "Đã tự động đọc " << loaded << " khách hàng từ " << CSV_FILE << "!\n";
    else cout << "File dữ liệu: " << CSV_FILE << "\n";

    do {
        cout << "\n===== QUẢN LÝ KHÁCH HÀNG (" << today.toString() << " | Tổng: " << Customer::getTotalCustomers() << ") =====\n";
        cout << "1. Thêm KH      2. Nạp mẫu       3. Xem DS        4. Tìm theo tên\n";
        cout << "5. Sửa/Gia hạn  6. Xóa KH        7. Thuê đồ       8. Trả đồ\n";
        cout << "9. Lọc KH       10. Đổi ngày     0. Thoát\nChọn: ";
        cin >> choice;
        cin.ignore();

        if (choice == 1 && n < MAX_KH) {
            ds[n] = inputCustomer(ds, n, today);
            n++;
            saveAndNotify(ds, n, today);
        } else if (choice == 2) {
            addSample(ds, n, today);
        } else if (choice == 3) {
            for (int i = 0; i < n; i++) printInfo(ds[i], today);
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
            deleteCustomer(ds, n, today);
        } else if (choice == 7 || choice == 8) {
            string id; int qty;
            cout << "Mã KH: "; getline(cin, id);
            Customer* c = findById(ds, n, id);
            if (!c) { cout << "Không tìm thấy!\n"; continue; }
            cout << "Số lượng: "; cin >> qty; cin.ignore();
            bool ok = false;
            if (choice == 7) ok = c->borrowItems(qty, today);
            else ok = c->returnItems(qty);
            if (ok) saveAndNotify(ds, n, today);
            else cout << "Thất bại (số lượng không hợp lệ / vượt hạn mức)!\n";
        } else if (choice == 9) {
            filterCustomers(ds, n, today);
        } else if (choice == 10) {
            today = inputDate("Ngày mới");
            saveAndNotify(ds, n, today);
        }
    } while (choice != 0);

    // Giải phóng bộ nhớ động trước khi thoát chương trình
    for (int i = 0; i < n; i++) delete ds[i];
    return 0;
}
