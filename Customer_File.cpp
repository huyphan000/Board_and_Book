#ifndef CUSTOMER_FILE_CPP
#define CUSTOMER_FILE_CPP

#include <fstream>
#include <sstream>
#include <string>
#include "Customer.cpp"

using namespace std;

// toIntSafe: Chuyển chuỗi sang số nguyên an toàn (nếu rỗng hoặc lỗi trả về defVal)
int toIntSafe(const string& s, int defVal) {
    if (s.empty()) return defVal;
    int val = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return defVal;
        val = val * 10 + (s[i] - '0');
    }
    return val;
}

// splitCSV: Tách 1 dòng CSV thành các cột dựa theo dấu ngăn cách (';' hoặc ',')
int splitCSV(const string& line, string cols[], int maxCols, char delim = ';') {
    stringstream ss(line);
    string cell;
    int count = 0;
    while (count < maxCols && getline(ss, cell, delim)) {
        if (!cell.empty() && cell.back() == '\r') cell.pop_back();
        if (cell.size() >= 2 && cell.front() == '"' && cell.back() == '"')
            cell = cell.substr(1, cell.size() - 2);
        cols[count++] = cell;
    }
    return count;
}

// saveCustomersCSV: Ghi danh sách KH và bảng thống kê tổng hợp ra file CSV (hỗ trợ UTF-8 cho Excel)
bool saveCustomersCSV(Customer* ds[], int n, const Date& today, const string& fileName) {
    ofstream out(fileName.c_str());
    if (!out.is_open()) return false;

    // Ghi UTF-8 BOM để Excel đọc đúng tiếng Việt có dấu (dùng ';' ngăn cột)
    out << "\xEF\xBB\xBF";
    out << "Loại KH;Mã KH;Họ Tên / Tổ Chức;SĐT;Email;Địa Chỉ;Đang Mượn;Hạn Mức;Giảm Mặc Định;Giảm Hôm Nay;"
        << "Ngày Sinh;Giới Tính;Ngày Hết Hạn;MSSV;Trường;Phí VIP;Tháng Hợp Đồng;Loại CLB;Số Thành Viên;Tên Sự Kiện;Số Ngày SK\n";

    string types[6] = {"Regular", "Student", "VIP", "Cafe Partner", "Club", "Event Partner"};
    int cnt[6] = {0}, borType[6] = {0};
    int cntInd = 0, borInd = 0, sumBorrow = 0, sumLimit = 0;

    for (int i = 0; i < n; i++) {
        Customer* c = ds[i];
        int defPct = (int)(c->calculateDiscount(today) * 100 + 0.5);
        int finPct = (int)(c->getFinalDiscount(today) * 100 + 0.5);
        int bor = c->getCurrentBorrowedCount();

        string extra[11];
        c->getExtraCols(extra);

        // Ghi SĐT dạng ="..." để Excel giữ nguyên số 0 ở đầu
        out << c->getCustomerType() << ";" << c->getCustomerId() << ";"
            << c->getName() << ";=\"" << c->getPhone() << "\";"
            << c->getEmail() << ";" << c->getAddress() << ";"
            << bor << ";" << c->getRentalLimit(today) << ";"
            << defPct << "%;" << finPct << "%";
        for (int k = 0; k < 11; k++) out << ";" << extra[k];
        out << "\n";

        // Cập nhật thống kê theo nhóm và từng loại khách hàng
        if (c->getCustomerGroup() == "Ca nhan") { cntInd++; borInd += bor; }
        for (int k = 0; k < 6; k++)
            if (c->getCustomerType() == types[k]) { cnt[k]++; borType[k] += bor; }
        sumBorrow += bor;
        sumLimit += c->getRentalLimit(today);
    }

    // Ghi bảng thống kê tổng hợp cuối file
    out << "\nTHỐNG KÊ TỔNG HỢP;SỐ KHÁCH;SỐ MÓN ĐANG MƯỢN\n";
    out << "Ngày cập nhật;" << today.toString() << ";\n";
    out << "Tổng cộng;" << n << ";" << sumBorrow << "\n";
    out << "Khách cá nhân;" << cntInd << ";" << borInd << "\n";
    out << "Khách đối tác;" << (n - cntInd) << ";" << (sumBorrow - borInd) << "\n";
    for (int k = 0; k < 6; k++)
        out << types[k] << ";" << cnt[k] << ";" << borType[k] << "\n";
    out << "Tổng hạn mức cho phép;;" << sumLimit << "\n";

    out.close();
    return true;
}

// loadCustomersCSV: Đọc lại danh sách khách hàng từ file CSV khi mở chương trình
int loadCustomersCSV(Customer* ds[], int& n, int maxSize, const string& fileName) {
    ifstream in(fileName.c_str());
    if (!in.is_open()) return 0;

    string line;
    if (!getline(in, line)) return 0;
    if (line.size() >= 3 && (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
        line = line.substr(3); // Bỏ UTF-8 BOM ở đầu file
    }
    if (line.find("sep=") == 0 && !getline(in, line)) return 0;

    char delim = (line.find(';') != string::npos) ? ';' : ',';
    int loaded = 0;

    while (getline(in, line) && n < maxSize) {
        if (line.empty() || line == "\r" || line[0] == ';' ||
            line.find("THONG KE") == 0 || line.find("THỐNG KÊ") == 0) {
            break;
        }

        string c[21];
        if (splitCSV(line, c, 21, delim) < 10) continue;

        // Xóa định dạng ="..." của SĐT nếu có
        if (c[3].size() >= 3 && c[3][0] == '=' && c[3][1] == '"' && c[3].back() == '"')
            c[3] = c[3].substr(2, c[3].size() - 3);

        int borrowed = toIntSafe(c[6], 0);
        Customer* obj = NULL;

        // Cột 10..20: NgàySinh(10), GiớiTính(11), HạnThẻ/VIP(12), MSSV(13), Trường(14),
        //             PhíVIP(15), ThángHĐ(16), LoạiCLB(17), SốTV(18), TênSK(19), SốNgàySK(20)
        if (c[0] == "Regular")
            obj = new RegularCustomer(c[1], c[3], c[4], c[2], Date::fromString(c[10]), c[11], c[5], borrowed);
        else if (c[0] == "Student")
            obj = new StudentCustomer(c[1], c[3], c[4], c[2], Date::fromString(c[10]), c[11], c[5], c[13], c[14], Date::fromString(c[12]), borrowed);
        else if (c[0] == "VIP")
            obj = new VIPCustomer(c[1], c[3], c[4], c[2], Date::fromString(c[10]), c[11], c[5], Date::fromString(c[12]), (double)toIntSafe(c[15], 120000), borrowed);
        else if (c[0] == "Cafe Partner")
            obj = new CafePartnerCustomer(c[1], c[3], c[4], c[2], c[5], toIntSafe(c[16], 1), borrowed);
        else if (c[0] == "Club")
            obj = new ClubCustomer(c[1], c[3], c[4], c[2], c[5], c[17], toIntSafe(c[18], 1), borrowed);
        else if (c[0] == "Event Partner")
            obj = new EventPartnerCustomer(c[1], c[3], c[4], c[2], c[5], c[19], toIntSafe(c[20], 1), borrowed);

        if (obj != NULL) {
            ds[n++] = obj;
            loaded++;
        }
    }
    in.close();
    return loaded;
}

#endif
