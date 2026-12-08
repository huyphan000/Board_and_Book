#ifndef CSV_READER_CPP
#define CSV_READER_CPP

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// =====================================================================
// LOP CO SO DOC DU LIEU CSV DUNG CHUNG CHO TOAN NHOM: CSVReader
// Du an: Board and Book (C++ OOP)
// Doc lap hoan toan, khong chua ham global de tranh loi redefinition
// khi cac thanh vien cung #include vao main.cpp.
// =====================================================================
class CSVReader {
protected:
    // Loai bo khoang trang o dau va cuoi chuoi
    string catKhoangTrang(const string& s) const {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) {
            return "";
        }
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    // Tach 1 dong CSV thanh cac cot (xu ly UTF-8 BOM, \r va dau ngoac kep long nhau "")
    vector<string> tachDongCSV(string line) const {
        if (line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line = line.substr(3);
        }

        vector<string> cot;
        string chuoi = "";
        bool trongNgoac = false;

        for (size_t i = 0; i < line.length(); i++) {
            char c = line[i];
            if (c == '\r') {
                continue;
            }

            if (c == '"') {
                if (trongNgoac && i + 1 < line.length() && line[i + 1] == '"') {
                    chuoi += '"';
                    i++;
                } else {
                    trongNgoac = !trongNgoac;
                }
            } else if (c == ',' && !trongNgoac) {
                cot.push_back(chuoi);
                chuoi = "";
            } else {
                chuoi += c;
            }
        }

        cot.push_back(chuoi);
        return cot;
    }

    // Tim vi tri cot theo ten cot trong dong tieu de (header)
    int timCot(const vector<string>& tenCot, const string& ten) const {
        string mucTieu = catKhoangTrang(ten);
        for (size_t i = 0; i < tenCot.size(); i++) {
            if (catKhoangTrang(tenCot[i]) == mucTieu) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    // Lay gia tri tai cot can doc (da cat khoang trang du thua)
    string layGiaTri(const vector<string>& cot, const vector<string>& tenCot, const string& ten) const {
        int viTri = timCot(tenCot, ten);
        if (viTri < 0 || static_cast<size_t>(viTri) >= cot.size()) {
            return "";
        }
        return catKhoangTrang(cot[static_cast<size_t>(viTri)]);
    }

    // Chuyen chuoi thanh so nguyen an toan (bat ngoai le try/catch)
    int docSo(const string& s, int macDinh = 0) const {
        string clean = catKhoangTrang(s);
        if (clean.empty()) {
            return macDinh;
        }
        try {
            return stoi(clean);
        } catch (...) {
            return macDinh;
        }
    }

    // Chuyen chuoi thanh so thuc an toan (bat ngoai le try/catch)
    double docSoThuc(const string& s, double macDinh = 0.0) const {
        string clean = catKhoangTrang(s);
        if (clean.empty()) {
            return macDinh;
        }
        try {
            return stod(clean);
        } catch (...) {
            return macDinh;
        }
    }

    // Doc toan bo noi dung file CSV (chi doc, khong ghi de file goc)
    bool docToanBoCSV(const string& tenFile, vector<string>& header, vector<vector<string>>& rows) const {
        header.clear();
        rows.clear();

        ifstream file(tenFile);
        if (!file.is_open()) {
            return false;
        }

        string line;
        bool daDocHeader = false;
        while (getline(file, line)) {
            if (catKhoangTrang(line).empty()) {
                continue;
            }
            if (!daDocHeader) {
                header = tachDongCSV(line);
                daDocHeader = true;
            } else {
                rows.push_back(tachDongCSV(line));
            }
        }

        file.close();
        return daDocHeader;
    }

public:
    CSVReader() = default;
    virtual ~CSVReader() = default;
};

#endif
