#include "CSVReader.cpp"
#include "ProductSystem.cpp"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

// =====================================================================
// CHUONG TRINH MAIN DOC LAP - PHAN HE SAN PHAM & TON KHO
// Du an: Board and Book (C++ OOP) - Thanh vien 1: Pham Quang Sang
// Bien dich: g++ -std=c++17 -Wall -Wextra main_product.cpp -o product_demo
// =====================================================================

static bool fileTonTai(const string& path) {
    ifstream f(path);
    return f.good();
}

int main() {
    cout << fixed << setprecision(0);
    cout << "=============================================================\n";
    cout << "  HE THONG SAN PHAM & TON KHO - BOARD AND BOOK (C++ OOP)\n";
    cout << "=============================================================\n";

    InventoryManager kho;
    vector<Product*> danhSach;

    // 1. Khoi tao day du cac nhanh ke thua (Sach, Tro choi, Phu kien)
    danhSach.push_back(new StandardComic(
        "CB01", "Doraemon - Tap 1", 5, AVAILABLE,
        "Fujiko F. Fujio", "NXB Kim Dong", "Thieu nhi",
        1, 5000, 30000, true, 1500, 30000));

    danhSach.push_back(new CollectorComic(
        "CC01", "Berserk Deluxe Vol.1", 2, AVAILABLE,
        "Kentaro Miura", "IPM", "Dark Fantasy",
        1, 25000, 450000, "DELUXE-001", 200000, 0.10, 10000, 500000));

    danhSach.push_back(new MangaSet(
        "MS01", "Bo Dragon Ball (42 tap)", 1260000, 3, AVAILABLE,
        "Akira Toriyama", "NXB Kim Dong", "Hanh dong",
        42, 0.15, 150000, 5000, 1260000));

    danhSach.push_back(new LightNovel(
        "LN01", "Sword Art Online Vol.1", 6, AVAILABLE,
        "Reki Kawahara", "IPM", "Fantasy",
        320, "Nguyen Minh", 12000, 115000, 3000, 115000));

    danhSach.push_back(new BoardGame(
        "BG01", "Pandemic", 3, AVAILABLE,
        "Z-Man Games", 2, 4, 1, 8, 35000, 20000, 900000));

    danhSach.push_back(new StrategyBoardGame(
        "SB01", "Brass: Birmingham", 2, AVAILABLE,
        "Roxley", 2, 4, 3, 14, 45000, 5, 20000, 25000, 2400000));

    danhSach.push_back(new PartyBoardGame(
        "PB01", "Codenames Party", 4, AVAILABLE,
        "CGE", 4, 8, 1, 10, 30000, true, 0.15, 15000, 600000));

    danhSach.push_back(new CardGame(
        "CG01", "UNO Flip", 4, AVAILABLE,
        "Mattel", 2, 10, 1, 7, 112, "Gia dinh", 20000, 15000, 250000));

    danhSach.push_back(new CardSleeve(
        "CS01", "Dragon Shield Matte", 180000, 10, AVAILABLE,
        "Dragon Shield", "Polypropylene", 0, "63.5x88mm", 100));

    danhSach.push_back(new DiceSet(
        "DS01", "Chessex Polyhedral Set", 250000, 8, AVAILABLE,
        "Chessex", "Acrylic", 6, 7, "7-piece Polyhedral"));

    // Dang ky toan bo san pham vao InventoryManager (std::map O(log n))
    kho.registerProducts(danhSach);

    // 2. Da hinh runtime qua vector<Product*> (tinh phi thue / mua)
    cout << "[1] DANH MUC & DA HINH TINH PHI (vector<Product*>)\n";
    cout << "-------------------------------------------------------------\n";
    for (Product* p : danhSach) {
        cout << " [" << p->getProductID() << "] "
             << left << setw(18) << p->getProductType()
             << "| Thue(3): " << right << setw(7) << p->calculateRentalFee(3)
             << " | Mua(1): " << setw(7) << p->calculatePurchaseFee(1) << "\n";
    }

    // 3. Hien thi chi tiet san pham tieu bieu (override display())
    cout << "\n[2] CHI TIET SAN PHAM TIEU BIEU (IProductInfo::display())\n";
    cout << "-------------------------------------------------------------\n";
    kho.findProduct("CC01")->display();

    // 4. Da ke thua giao dien IDiscountable qua dynamic_cast
    cout << "\n[3] UU DAI - DA KE THUA IDiscountable (Gia goc: 200000 VND)\n";
    cout << "-------------------------------------------------------------\n";
    for (Product* p : danhSach) {
        IDiscountable* uuDai = dynamic_cast<IDiscountable*>(p);
        if (uuDai != nullptr) {
            cout << " - " << left << setw(16) << p->getProductType()
                 << "| Giam: " << right << setw(2) << (uuDai->getDiscountRate() * 100.0) << "%"
                 << " | Sau giam: " << setw(6) << uuDai->getFinalPrice(200000.0) << " VND\n";
        }
    }

    // 5. Nghiep vu ton kho & dong bo trang thai (InventoryManager)
    cout << "\n[4] QUAN LY TON KHO - InventoryManager (std::map O(log n))\n";
    cout << "-------------------------------------------------------------\n";
    Product* sp = kho.findProduct("CC01");
    cout << " Ban dau     : " << sp->getProductID()
         << " | Ton=" << sp->getQuantity()
         << " | Giu=" << kho.getReservedCount("CC01")
         << " | " << sp->getStatusText() << "\n";

    kho.reserveStock("CC01", 2);
    cout << " Giu cho 2   : " << sp->getProductID()
         << " | Ton=" << sp->getQuantity()
         << " | Giu=" << kho.getReservedCount("CC01")
         << " | " << sp->getStatusText() << "\n";

    kho.releaseStock("CC01", 1);
    cout << " Giai phong 1: " << sp->getProductID()
         << " | Ton=" << sp->getQuantity()
         << " | Giu=" << kho.getReservedCount("CC01")
         << " | " << sp->getStatusText() << "\n";

    // 6. Kiem tra doc du lieu tu 2 file CSV dung chung (CSVReader)
    cout << "\n[5] TICH HOP DOC CSV (CSVReader -> InventoryManager)\n";
    cout << "-------------------------------------------------------------\n";
    if (fileTonTai("comic_books.csv") && fileTonTai("board_games.csv")) {
        InventoryManager khoCSV;
        vector<Product*> dsCSV;
        if (khoCSV.docTatCaSanPham("comic_books.csv", "board_games.csv", dsCSV, true)) {
            cout << " Da nap " << khoCSV.getTotalTrackedProducts()
                 << " mat hang tu comic_books.csv & board_games.csv.\n";
            cout << " StandardComic:" << khoCSV.countByType("StandardComic")
                 << " | Collector:" << khoCSV.countByType("CollectorComic")
                 << " | MangaSet:" << khoCSV.countByType("MangaSet")
                 << " | Game:" << (khoCSV.countByType("BoardGame")
                                   + khoCSV.countByType("StrategyBoardGame")
                                   + khoCSV.countByType("PartyBoardGame")
                                   + khoCSV.countByType("CardGame")) << "\n";
        }
        for (Product* p : dsCSV) delete p;
    } else {
        cout << " Tong theo doi trong stockMap: " << kho.getTotalTrackedProducts()
             << " mat hang | Ho tro doc CSV.\n";
    }

    // 7. Giai phong bo nho an toan nho virtual destructor
    for (Product* p : danhSach) {
        delete p;
    }
    danhSach.clear();

    cout << "=============================================================\n";
    return 0;
}
