#ifndef PRODUCT_SYSTEM_CPP
#define PRODUCT_SYSTEM_CPP

#include "CSVReader.cpp"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
using namespace std;

// =====================================================================
// HE THONG SAN PHAM (PRODUCT) & QUAN LY TON KHO (INVENTORY)
// Du an: Board and Book (C++ OOP) - Phan he San pham & Ton kho
// Kien truc hoan chinh 19 lop (tinh ca CSVReader) + 1 enum ProductStatus:
//   - Lop doc CSV dung chung (1): CSVReader (trong CSVReader.cpp)
//   - Giao dien - Interfaces (2): IProductInfo, IDiscountable
//   - Tang 1 - Lop cha truu tuong (1): Product (+ enum ProductStatus)
//   - Tang 2 - Lop trung gian truu tuong (3): BookProduct, GameProduct, AccessoryProduct
//   - Tang 3 - Lop phan loai chinh (7): ComicBook, MangaSet, LightNovel,
//                                       BoardGame, CardGame, CardSleeve, DiceSet
//   - Tang 4 - Lop chuyen sau (4): StandardComic, CollectorComic,
//                                  StrategyBoardGame, PartyBoardGame
//   - Quan ly ton kho & nap CSV (1): InventoryManager
// =====================================================================


// =====================================================================
// A. 2 GIAO DIEN (INTERFACES)
// Chi chua ham thuan ao va ham huy ao, khong chua thuoc tinh
// =====================================================================

// 1. Giao dien chuan hoa hien thi va dinh danh thong tin san pham
class IProductInfo {
public:
    virtual void display() const = 0;          // Hien thi thong tin chi tiet
    virtual string getProductType() const = 0; // Lay ten loai san pham cu the
    virtual string getSummaryInfo() const = 0; // Lay chuoi tom tat ngan gon
    virtual ~IProductInfo() {}
};

// 2. Giao dien chuan hoa chinh sach chiet khau / uu dai (ho tro Da ke thua)
class IDiscountable {
public:
    virtual double getDiscountRate() const = 0;                  // Ty le giam gia (0.0 -> 1.0)
    virtual double calculateDiscount(double amount) const = 0;   // So tien duoc giam
    virtual double getFinalPrice(double amount) const = 0;       // Gia cuoi sau khi giam
    virtual ~IDiscountable() {}
};


// =====================================================================
// B. TANG 1 - LOP CHA TRUU TUONG + ENUM TRANG THAI
// =====================================================================

enum ProductStatus {
    AVAILABLE,    // Dang kinh doanh / con hang trong kho
    OUT_OF_STOCK, // Tam het hang trong kho (quantity == 0)
    DAMAGED       // San pham bi hu hong / ngung phuc vu
};

// 3. Lop cha truu tuong Product (ke thua IProductInfo)
class Product : public IProductInfo {
private:
    string productID;      // Ma san pham (dong goi kin)
    ProductStatus status;  // Trang thai hien tai cua san pham

protected:
    string name;             // Ten san pham
    double basePrice;        // Gia co so (VND)
    int quantity;            // So luong ton kho kha dung
    double lateFeePerDay;    // Phi tre han moi ngay (VND/ngay)
    double replacementCost;  // Chi phi den bu neu mat / hong nang (VND)

public:
    Product(string id, string n, double price, int qty, ProductStatus s = AVAILABLE,
            double lateFee = 0.0, double replaceCost = -1.0) {
        productID = id;
        name = n.empty() ? "Chua dat ten" : n;
        basePrice = (price >= 0.0) ? price : 0.0;
        quantity = (qty >= 0) ? qty : 0;
        lateFeePerDay = (lateFee >= 0.0) ? lateFee : 0.0;
        replacementCost = (replaceCost >= 0.0) ? replaceCost : basePrice;

        if (s == DAMAGED) {
            status = DAMAGED;
        } else {
            status = (quantity > 0) ? AVAILABLE : OUT_OF_STOCK;
        }
    }

    // Cac ham truy van (Getter)
    string getProductID() const { return productID; }
    string getName() const { return name; }
    double getPrice() const { return basePrice; }
    double getBasePrice() const { return basePrice; }
    int getQuantity() const { return quantity; }
    ProductStatus getStatus() const { return status; }
    double getLateFeePerDay() const { return lateFeePerDay; }
    double getReplacementCost() const { return replacementCost; }

    // Cac ham cap nhat co kiem tra hop le (Setter tra ve bool)
    bool setName(const string& n) {
        if (n.empty()) return false;
        name = n;
        return true;
    }

    bool setPrice(double price) {
        if (price < 0.0) return false;
        basePrice = price;
        return true;
    }

    bool setBasePrice(double price) {
        return setPrice(price);
    }

    bool setQuantity(int qty) {
        if (qty < 0) return false;
        quantity = qty;
        if (status != DAMAGED) {
            status = (quantity > 0) ? AVAILABLE : OUT_OF_STOCK;
        }
        return true;
    }

    bool setLateFeePerDay(double fee) {
        if (fee < 0.0) return false;
        lateFeePerDay = fee;
        return true;
    }

    bool setReplacementCost(double cost) {
        if (cost < 0.0) return false;
        replacementCost = cost;
        return true;
    }

    bool setStatus(ProductStatus s) {
        if (s == AVAILABLE && quantity <= 0) {
            status = OUT_OF_STOCK;
            return false;
        }
        status = s;
        return true;
    }

    // Kiem tra ton kho kha dung theo so luong yeu cau
    bool isAvailable(int requestedQty = 1) const {
        if (requestedQty <= 0) return false;
        return (status != DAMAGED) && (quantity >= requestedQty);
    }

    // Tang ton kho (nhap hang / khach tra hang / giai phong giu cho)
    bool increaseStock(int amount) {
        if (amount <= 0) return false;
        quantity += amount;
        if (status == OUT_OF_STOCK) {
            status = AVAILABLE;
        }
        return true;
    }

    // Giam ton kho (khach thue / mua / giu cho)
    bool decreaseStock(int amount) {
        if (amount <= 0 || status == DAMAGED || quantity < amount) {
            return false;
        }
        quantity -= amount;
        if (quantity == 0) {
            status = OUT_OF_STOCK;
        }
        return true;
    }

    // Chuyen trang thai sang chuoi van ban
    string getStatusText() const {
        if (status == AVAILABLE) return "AVAILABLE";
        if (status == OUT_OF_STOCK) return "OUT_OF_STOCK";
        return "DAMAGED";
    }

    // Cai dat phuong thuc tu giao dien IProductInfo
    void display() const override {
        cout << " Loai san pham: " << getProductType() << endl;
        cout << " Ma san pham: " << productID << " | Ten: " << name << endl;
        cout << " Gia co so: " << basePrice << " VND | So luong ton: " << quantity
             << " | Trang thai: " << getStatusText() << endl;
        cout << " Phi tre han/ngay: " << lateFeePerDay
             << " VND | Chi phi den bu: " << replacementCost << " VND" << endl;
    }

    string getSummaryInfo() const override {
        return "[" + productID + "] " + name + " (" + getProductType() + " - " + getStatusText() + ")";
    }

    // Cac ham thuan ao bat buoc lop con ghi de
    string getProductType() const override = 0;
    virtual double calculateRentalFee(int duration) const = 0;
    virtual double calculatePurchaseFee(int qty) const = 0;

    virtual ~Product() {}
};


// =====================================================================
// C. TANG 2 - 3 LOP TRUNG GIAN TRUU TUONG (ABSTRACT)
// =====================================================================

// 4. Lop trung gian nhom Sach / Truyen / Tieu thuyet
class BookProduct : public Product {
protected:
    string author;    // Tac gia
    string publisher; // Nha xuat ban
    string genre;     // The loai

public:
    BookProduct(string id, string n, double price, int qty, ProductStatus s,
                string a, string pub, string g,
                double lateFee = 0.0, double replaceCost = -1.0)
        : Product(id, n, price, qty, s, lateFee, replaceCost) {
        author = a;
        publisher = pub;
        genre = g;
    }

    string getAuthor() const { return author; }
    string getPublisher() const { return publisher; }
    string getGenre() const { return genre; }

    bool setAuthor(const string& a) {
        if (a.empty()) return false;
        author = a;
        return true;
    }

    bool setPublisher(const string& pub) {
        if (pub.empty()) return false;
        publisher = pub;
        return true;
    }

    bool setGenre(const string& g) {
        if (g.empty()) return false;
        genre = g;
        return true;
    }

    // Kiem tra day du thong tin an pham sach
    bool validateBookInfo() const {
        return !getProductID().empty() &&
               !name.empty() &&
               !author.empty() &&
               !publisher.empty() &&
               !genre.empty();
    }

    void display() const override {
        Product::display();
        cout << " Tac gia: " << author << " | NXB: " << publisher << endl;
        cout << " The loai: " << genre << endl;
    }

    virtual ~BookProduct() {}
};

// 5. Lop trung gian nhom Tro choi (BoardGame / CardGame)
class GameProduct : public Product {
protected:
    string publisher; // Nha phat hanh
    int minPlayers;   // So nguoi choi toi thieu
    int maxPlayers;   // So nguoi choi toi da
    int playTime;     // Thoi luong choi trung binh (gio)
    int minAge;       // Do tuoi khuyen nghi toi thieu

public:
    GameProduct(string id, string n, double price, int qty, ProductStatus s,
                string pub, int minP, int maxP, int timeH, int age,
                double lateFee = 0.0, double replaceCost = -1.0)
        : Product(id, n, price, qty, s, lateFee, replaceCost) {
        publisher = pub;
        minPlayers = (minP >= 1) ? minP : 1;
        maxPlayers = (maxP >= minPlayers) ? maxP : minPlayers;
        playTime = (timeH > 0) ? timeH : 1;
        minAge = (age >= 0) ? age : 0;
    }

    string getPublisher() const { return publisher; }
    int getMinPlayers() const { return minPlayers; }
    int getMaxPlayers() const { return maxPlayers; }
    int getPlayTime() const { return playTime; }
    int getMinAge() const { return minAge; }

    bool setPublisher(const string& pub) {
        if (pub.empty()) return false;
        publisher = pub;
        return true;
    }

    bool setPlayerRange(int minP, int maxP) {
        if (minP < 1 || maxP < minP) return false;
        minPlayers = minP;
        maxPlayers = maxP;
        return true;
    }

    bool setPlayTime(int timeH) {
        if (timeH <= 0) return false;
        playTime = timeH;
        return true;
    }

    bool setMinAge(int age) {
        if (age < 0) return false;
        minAge = age;
        return true;
    }

    virtual bool checkPlayerLimit(int playerCount) const {
        return playerCount >= minPlayers && playerCount <= maxPlayers;
    }

    bool isAgeSuitable(int age) const {
        return age >= minAge;
    }

    void display() const override {
        Product::display();
        cout << " Nha xuat ban: " << publisher << endl;
        cout << " So nguoi choi: " << minPlayers << " - " << maxPlayers
             << " | Thoi gian choi: " << playTime << " gio | Tuoi toi thieu: " << minAge << "+" << endl;
    }

    virtual ~GameProduct() {}
};

// 6. Lop trung gian nhom Phu kien (chi ban dut, khong cho thue)
class AccessoryProduct : public Product {
protected:
    string brand;       // Thuong hieu phu kien
    string material;    // Chat lieu
    int warrantyMonths; // So thang bao hanh (0 neu khong bao hanh)

public:
    AccessoryProduct(string id, string n, double price, int qty, ProductStatus s,
                     string br, string mat, int warranty = 0,
                     double lateFee = 0.0, double replaceCost = -1.0)
        : Product(id, n, price, qty, s, lateFee, replaceCost) {
        brand = br.empty() ? "No Brand" : br;
        material = mat.empty() ? "Tieu chuan" : mat;
        warrantyMonths = (warranty >= 0) ? warranty : 0;
    }

    string getBrand() const { return brand; }
    string getMaterial() const { return material; }
    int getWarrantyMonths() const { return warrantyMonths; }

    bool setBrand(const string& br) {
        if (br.empty()) return false;
        brand = br;
        return true;
    }

    bool setMaterial(const string& mat) {
        if (mat.empty()) return false;
        material = mat;
        return true;
    }

    bool setWarrantyMonths(int months) {
        if (months < 0) return false;
        warrantyMonths = months;
        return true;
    }

    bool hasWarranty() const {
        return warrantyMonths > 0;
    }

    // Nhom phu kien chi ban, khong cho thue
    double calculateRentalFee(int) const override {
        return 0.0;
    }

    void display() const override {
        Product::display();
        cout << " Thuong hieu: " << brand << " | Chat lieu: " << material
             << " | Bao hanh: " << warrantyMonths << " thang" << endl;
    }

    string getProductType() const override = 0;
    double calculatePurchaseFee(int qty) const override = 0;

    virtual ~AccessoryProduct() {}
};


// =====================================================================
// D. TANG 3 - 7 LOP PHAN LOAI CHINH
// =====================================================================

// 7. ComicBook: Truyen tranh le theo tap (cho phep Tang 4 ke thua tiep)
class ComicBook : public BookProduct {
protected:
    int volume;           // So tap truyen
    double rentalPrice;   // Gia thue theo thang (VND)
    double purchasePrice; // Gia mua 1 cuon (VND)

public:
    ComicBook(string id, string n, int qty, ProductStatus s,
              string a, string pub, string g,
              int vol, double rentPrice, double buyPrice,
              double lateFee = 0.0, double replaceCost = -1.0)
        : BookProduct(id, n, buyPrice, qty, s, a, pub, g, lateFee, replaceCost) {
        volume = (vol > 0) ? vol : 1;
        rentalPrice = (rentPrice >= 0.0) ? rentPrice : 0.0;
        purchasePrice = (buyPrice >= 0.0) ? buyPrice : 0.0;
    }

    int getVolume() const { return volume; }
    double getRentalPrice() const { return rentalPrice; }
    double getPurchasePrice() const { return purchasePrice; }

    bool setVolume(int vol) {
        if (vol <= 0) return false;
        volume = vol;
        return true;
    }

    bool setRentalPrice(double rentPrice) {
        if (rentPrice < 0.0) return false;
        rentalPrice = rentPrice;
        return true;
    }

    bool setPurchasePrice(double buyPrice) {
        if (buyPrice < 0.0) return false;
        purchasePrice = buyPrice;
        basePrice = buyPrice;
        return true;
    }

    string getProductType() const override {
        return "ComicBook";
    }

    double calculateRentalFee(int months) const override {
        if (months <= 0) return 0.0;
        return rentalPrice * months;
    }

    double calculatePurchaseFee(int qty) const override {
        if (qty <= 0) return 0.0;
        return purchasePrice * qty;
    }

    void display() const override {
        BookProduct::display();
        cout << " So tap: Tap " << volume << endl;
        cout << " Gia thue/thang: " << rentalPrice
             << " VND | Gia mua/cuon: " << purchasePrice << " VND" << endl;
    }

    virtual ~ComicBook() {}
};

// 8. MangaSet: Tron bo truyen tranh (Da ke thua BookProduct + IDiscountable)
class MangaSet : public BookProduct, public IDiscountable {
private:
    int totalVolumes;      // Tong so tap trong bo
    double bundleDiscount; // Ty le chiet khau tron bo (0.0 -> 0.9)
    double rentalPrice;    // Gia thue tron bo theo thang truoc chiet khau (VND)

public:
    MangaSet(string id, string n, double totalBasePrice, int qty, ProductStatus s,
             string a, string pub, string g,
             int totalVols, double discountRate, double rentPrice,
             double lateFee = 0.0, double replaceCost = -1.0)
        : BookProduct(id, n, totalBasePrice, qty, s, a, pub, g, lateFee, replaceCost) {
        totalVolumes = (totalVols > 0) ? totalVols : 1;
        if (discountRate < 0.0) bundleDiscount = 0.0;
        else if (discountRate > 0.9) bundleDiscount = 0.9;
        else bundleDiscount = discountRate;
        rentalPrice = (rentPrice >= 0.0) ? rentPrice : 0.0;
    }

    int getTotalVolumes() const { return totalVolumes; }
    double getBundleDiscount() const { return bundleDiscount; }
    double getRentalPrice() const { return rentalPrice; }

    bool setBundleDiscount(double discountRate) {
        if (discountRate < 0.0 || discountRate > 0.9) return false;
        bundleDiscount = discountRate;
        return true;
    }

    // Cai dat giao dien IDiscountable
    double getDiscountRate() const override {
        return bundleDiscount;
    }

    double calculateDiscount(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount * bundleDiscount;
    }

    double getFinalPrice(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount - calculateDiscount(amount);
    }

    double calculateBundleDiscount() const {
        return calculateDiscount(basePrice);
    }

    double calculateBundlePrice() const {
        return getFinalPrice(basePrice);
    }

    string getProductType() const override {
        return "MangaSet";
    }

    double calculatePurchaseFee(int qty) const override {
        if (qty <= 0) return 0.0;
        return getFinalPrice(basePrice * qty);
    }

    double calculateRentalFee(int months) const override {
        if (months <= 0) return 0.0;
        return getFinalPrice(rentalPrice * months);
    }

    void display() const override {
        BookProduct::display();
        cout << " Tong so tap: " << totalVolumes << " tap | Chiet khau tron bo: "
             << (bundleDiscount * 100.0) << "%" << endl;
        cout << " Gia mua bo sau giam: " << calculateBundlePrice()
             << " VND | Gia thue bo/thang: " << calculateRentalFee(1) << " VND" << endl;
    }

    virtual ~MangaSet() {}
};

// 9. LightNovel: Tieu thuyet nhe co minh hoa (vua ban vua cho thue)
class LightNovel : public BookProduct {
private:
    int pageCount;        // So trang sach
    string translator;    // Dich gia
    double rentalPrice;   // Gia thue theo thang (VND)
    double purchasePrice; // Gia ban le 1 cuon (VND)

public:
    LightNovel(string id, string n, int qty, ProductStatus s,
               string a, string pub, string g,
               int pages, string trans, double rentPrice, double buyPrice,
               double lateFee = 0.0, double replaceCost = -1.0)
        : BookProduct(id, n, buyPrice, qty, s, a, pub, g, lateFee, replaceCost) {
        pageCount = (pages > 0) ? pages : 100;
        translator = trans.empty() ? "Chua cap nhat" : trans;
        rentalPrice = (rentPrice >= 0.0) ? rentPrice : 0.0;
        purchasePrice = (buyPrice >= 0.0) ? buyPrice : 0.0;
    }

    int getPageCount() const { return pageCount; }
    string getTranslator() const { return translator; }
    double getRentalPrice() const { return rentalPrice; }
    double getPurchasePrice() const { return purchasePrice; }

    bool setPageCount(int pages) {
        if (pages <= 0) return false;
        pageCount = pages;
        return true;
    }

    bool setTranslator(const string& trans) {
        if (trans.empty()) return false;
        translator = trans;
        return true;
    }

    bool setRentalPrice(double rentPrice) {
        if (rentPrice < 0.0) return false;
        rentalPrice = rentPrice;
        return true;
    }

    bool setPurchasePrice(double buyPrice) {
        if (buyPrice < 0.0) return false;
        purchasePrice = buyPrice;
        basePrice = buyPrice;
        return true;
    }

    string getProductType() const override {
        return "LightNovel";
    }

    double calculateRentalFee(int months) const override {
        if (months <= 0) return 0.0;
        return rentalPrice * months;
    }

    double calculatePurchaseFee(int qty) const override {
        if (qty <= 0) return 0.0;
        return purchasePrice * qty;
    }

    void display() const override {
        BookProduct::display();
        cout << " Dich gia: " << translator << " | So trang: " << pageCount << " trang" << endl;
        cout << " Gia thue/thang: " << rentalPrice
             << " VND | Gia mua/cuon: " << purchasePrice << " VND" << endl;
    }

    virtual ~LightNovel() {}
};

// 10. BoardGame: Tro choi ban co tieu chuan (chi cho thue theo gio, cho phep Tang 4 ke thua)
class BoardGame : public GameProduct {
protected:
    double hourlyRate; // Gia thue theo gio (VND)

public:
    BoardGame(string id, string n, int qty, ProductStatus s,
              string pub, int minP, int maxP, int timeH, int age,
              double rate, double lateFee = 0.0, double replaceCost = -1.0)
        : GameProduct(id, n, rate, qty, s, pub, minP, maxP, timeH, age, lateFee, replaceCost) {
        hourlyRate = (rate >= 0.0) ? rate : 0.0;
    }

    double getHourlyRate() const { return hourlyRate; }

    bool setHourlyRate(double rate) {
        if (rate < 0.0) return false;
        hourlyRate = rate;
        basePrice = rate;
        return true;
    }

    string getProductType() const override {
        return "BoardGame";
    }

    double calculateRentalFee(int hours) const override {
        if (hours <= 0) return 0.0;
        return hourlyRate * hours;
    }

    // BoardGame khong ban dut
    double calculatePurchaseFee(int) const override {
        return 0.0;
    }

    bool checkPlayerLimit(int playerCount) const override {
        return GameProduct::checkPlayerLimit(playerCount);
    }

    void display() const override {
        GameProduct::display();
        cout << " Gia thue theo gio: " << hourlyRate << " VND/gio (Chi cho thue)" << endl;
    }

    virtual ~BoardGame() {}
};

// 11. CardGame: Tro choi the bai (Da ke thua GameProduct + IDiscountable, giam 10% khi thue >= 3 gio)
class CardGame : public GameProduct, public IDiscountable {
private:
    int cardCount;       // So la bai trong bo
    string cardCategory; // Nhom the bai
    double hourlyRate;   // Gia thue theo gio (VND)

public:
    CardGame(string id, string n, int qty, ProductStatus s,
             string pub, int minP, int maxP, int timeH, int age,
             int cards, string category, double rate,
             double lateFee = 0.0, double replaceCost = -1.0)
        : GameProduct(id, n, rate, qty, s, pub, minP, maxP, timeH, age, lateFee, replaceCost) {
        cardCount = (cards > 0) ? cards : 52;
        cardCategory = category.empty() ? "The bai tieu chuan" : category;
        hourlyRate = (rate >= 0.0) ? rate : 0.0;
    }

    int getCardCount() const { return cardCount; }
    string getCardCategory() const { return cardCategory; }
    double getHourlyRate() const { return hourlyRate; }

    bool setCardCount(int cards) {
        if (cards <= 0) return false;
        cardCount = cards;
        return true;
    }

    bool setHourlyRate(double rate) {
        if (rate < 0.0) return false;
        hourlyRate = rate;
        basePrice = rate;
        return true;
    }

    // Cai dat giao dien IDiscountable (uu dai 10% khi thue >= 3 gio)
    double getDiscountRate() const override {
        return 0.10;
    }

    double calculateDiscount(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount * getDiscountRate();
    }

    double getFinalPrice(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount - calculateDiscount(amount);
    }

    string getProductType() const override {
        return "CardGame";
    }

    double calculateRentalFee(int hours) const override {
        if (hours <= 0) return 0.0;
        double rawTotal = hourlyRate * hours;
        return (hours >= 3) ? getFinalPrice(rawTotal) : rawTotal;
    }

    double calculatePurchaseFee(int) const override {
        return 0.0;
    }

    void display() const override {
        GameProduct::display();
        cout << " Loai the bai: " << cardCategory << " | So la bai: " << cardCount << " la" << endl;
        cout << " Gia thue theo gio: " << hourlyRate
             << " VND/gio (Giam " << (getDiscountRate() * 100.0) << "% khi thue >= 3 gio)" << endl;
    }

    virtual ~CardGame() {}
};

// 12. CardSleeve: Bao boc bao ve the bai (Phu kien chi ban theo goi)
class CardSleeve : public AccessoryProduct {
private:
    string sleeveSize; // Kich thuoc boc bai (vi du "63.5x88mm")
    int packCount;     // So luong to boc trong 1 goi

public:
    CardSleeve(string id, string n, double pricePerPack, int qty, ProductStatus s,
               string br, string mat, int warranty,
               string sizeStr, int sheetsPerPack,
               double lateFee = 0.0, double replaceCost = -1.0)
        : AccessoryProduct(id, n, pricePerPack, qty, s, br, mat, warranty, lateFee, replaceCost) {
        sleeveSize = sizeStr.empty() ? "63.5x88mm" : sizeStr;
        packCount = (sheetsPerPack > 0) ? sheetsPerPack : 50;
    }

    string getSleeveSize() const { return sleeveSize; }
    int getPackCount() const { return packCount; }

    bool setSleeveSize(const string& sizeStr) {
        if (sizeStr.empty()) return false;
        sleeveSize = sizeStr;
        return true;
    }

    bool setPackCount(int sheetsPerPack) {
        if (sheetsPerPack <= 0) return false;
        packCount = sheetsPerPack;
        return true;
    }

    string getProductType() const override {
        return "CardSleeve";
    }

    double calculatePurchaseFee(int packs) const override {
        if (packs <= 0) return 0.0;
        return basePrice * packs;
    }

    void display() const override {
        AccessoryProduct::display();
        cout << " Kich co sleeve: " << sleeveSize << " | Quy cach: " << packCount << " to/goi" << endl;
        cout << " Gia ban: " << basePrice << " VND/goi (Chi ban dut)" << endl;
    }

    virtual ~CardSleeve() {}
};

// 13. DiceSet: Bo xuc xac chuyen dung (Phu kien chi ban theo bo)
class DiceSet : public AccessoryProduct {
private:
    int diceCount;   // So vien xuc xac trong 1 bo
    string diceType; // Phan loai xuc xac (vi du "D6", "7-piece Polyhedral")

public:
    DiceSet(string id, string n, double pricePerSet, int qty, ProductStatus s,
            string br, string mat, int warranty,
            int count, string typeStr,
            double lateFee = 0.0, double replaceCost = -1.0)
        : AccessoryProduct(id, n, pricePerSet, qty, s, br, mat, warranty, lateFee, replaceCost) {
        diceCount = (count > 0) ? count : 7;
        diceType = typeStr.empty() ? "7-piece Polyhedral" : typeStr;
    }

    int getDiceCount() const { return diceCount; }
    string getDiceType() const { return diceType; }

    bool setDiceCount(int count) {
        if (count <= 0) return false;
        diceCount = count;
        return true;
    }

    bool setDiceType(const string& typeStr) {
        if (typeStr.empty()) return false;
        diceType = typeStr;
        return true;
    }

    string getProductType() const override {
        return "DiceSet";
    }

    double calculatePurchaseFee(int sets) const override {
        if (sets <= 0) return 0.0;
        return basePrice * sets;
    }

    void display() const override {
        AccessoryProduct::display();
        cout << " Loai xuc xac: " << diceType << " | So vien/bo: " << diceCount << " vien" << endl;
        cout << " Gia ban: " << basePrice << " VND/bo (Chi ban dut)" << endl;
    }

    virtual ~DiceSet() {}
};


// =====================================================================
// E. TANG 4 - 4 LOP CHUYEN SAU (GIU CAY KE THUA CAN DOI)
// =====================================================================

// 14. StandardComic: Truyen tranh an ban pho thong (in lan dau hoac tai ban)
class StandardComic : public ComicBook {
private:
    bool isReprint; // Ban tai ban hay khong

public:
    StandardComic(string id, string n, int qty, ProductStatus s,
                  string a, string pub, string g,
                  int vol, double rentPrice, double buyPrice,
                  bool reprint = false,
                  double lateFee = 0.0, double replaceCost = -1.0)
        : ComicBook(id, n, qty, s, a, pub, g, vol, rentPrice, buyPrice, lateFee, replaceCost) {
        isReprint = reprint;
    }

    bool getIsReprint() const { return isReprint; }

    bool setIsReprint(bool reprint) {
        isReprint = reprint;
        return true;
    }

    string getProductType() const override {
        return "StandardComic";
    }

    void display() const override {
        ComicBook::display();
        cout << " Phien ban phat hanh: " << (isReprint ? "Ban tai ban" : "Ban in pho thong") << endl;
    }

    virtual ~StandardComic() {}
};

// 15. CollectorComic: Truyen tranh ban gioi han / suu tam (Da ke thua ComicBook + IDiscountable)
class CollectorComic : public ComicBook, public IDiscountable {
private:
    string editionCode;    // Ma phien ban suu tam / gioi han
    double depositFee;     // Phi dat coc bat buoc khi thue (VND)
    double memberDiscount; // Ty le uu dai hoi vien (0.0 -> 0.5)

public:
    CollectorComic(string id, string n, int qty, ProductStatus s,
                   string a, string pub, string g,
                   int vol, double rentPrice, double buyPrice,
                   string edCode, double deposit, double memDiscount = 0.10,
                   double lateFee = 0.0, double replaceCost = -1.0)
        : ComicBook(id, n, qty, s, a, pub, g, vol, rentPrice, buyPrice, lateFee, replaceCost) {
        editionCode = edCode.empty() ? "COLLECTOR-ED" : edCode;
        depositFee = (deposit >= 0.0) ? deposit : (buyPrice * 0.5);
        if (memDiscount < 0.0) memberDiscount = 0.0;
        else if (memDiscount > 0.5) memberDiscount = 0.5;
        else memberDiscount = memDiscount;
    }

    string getEditionCode() const { return editionCode; }
    double getDepositFee() const { return depositFee; }
    double getMemberDiscount() const { return memberDiscount; }

    bool setEditionCode(const string& edCode) {
        if (edCode.empty()) return false;
        editionCode = edCode;
        return true;
    }

    bool setDepositFee(double deposit) {
        if (deposit < 0.0) return false;
        depositFee = deposit;
        return true;
    }

    bool setMemberDiscount(double memDiscount) {
        if (memDiscount < 0.0 || memDiscount > 0.5) return false;
        memberDiscount = memDiscount;
        return true;
    }

    // Cai dat giao dien IDiscountable (uu dai danh cho hoi vien)
    double getDiscountRate() const override {
        return memberDiscount;
    }

    double calculateDiscount(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount * memberDiscount;
    }

    double getFinalPrice(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount - calculateDiscount(amount);
    }

    string getProductType() const override {
        return "CollectorComic";
    }

    // Cho thue co kem tien coc + uu dai hoi vien tren phi thue
    double calculateRentalFee(int months) const override {
        if (months <= 0) return 0.0;
        return getFinalPrice(rentalPrice * months) + depositFee;
    }

    // Mua dut ap dung uu dai hoi vien qua IDiscountable
    double calculatePurchaseFee(int qty) const override {
        if (qty <= 0) return 0.0;
        return getFinalPrice(purchasePrice * qty);
    }

    void display() const override {
        ComicBook::display();
        cout << " Ma an ban suu tam: " << editionCode
             << " | Tien coc thue: " << depositFee
             << " VND | Uu dai hoi vien: " << (memberDiscount * 100.0) << "%" << endl;
    }

    virtual ~CollectorComic() {}
};

// 16. StrategyBoardGame: Board game chien thuat chuyen sau (phu thu huong dan neu do kho >= 4)
class StrategyBoardGame : public BoardGame {
private:
    int complexityLevel; // Do kho luat choi (thang 1 - 5)
    double guideFee;     // Phu thu nhan vien huong dan luat (ap dung khi complexityLevel >= 4)

public:
    StrategyBoardGame(string id, string n, int qty, ProductStatus s,
                      string pub, int minP, int maxP, int timeH, int age,
                      double rate, int complexity = 3, double gFee = 15000.0,
                      double lateFee = 0.0, double replaceCost = -1.0)
        : BoardGame(id, n, qty, s, pub, minP, maxP, timeH, age, rate, lateFee, replaceCost) {
        if (complexity < 1) complexityLevel = 1;
        else if (complexity > 5) complexityLevel = 5;
        else complexityLevel = complexity;
        guideFee = (gFee >= 0.0) ? gFee : 0.0;
    }

    int getComplexityLevel() const { return complexityLevel; }
    double getGuideFee() const { return guideFee; }

    bool setComplexityLevel(int complexity) {
        if (complexity < 1 || complexity > 5) return false;
        complexityLevel = complexity;
        return true;
    }

    bool setGuideFee(double gFee) {
        if (gFee < 0.0) return false;
        guideFee = gFee;
        return true;
    }

    string getProductType() const override {
        return "StrategyBoardGame";
    }

    double calculateRentalFee(int hours) const override {
        if (hours <= 0) return 0.0;
        double total = hourlyRate * hours;
        if (complexityLevel >= 4) {
            total += guideFee;
        }
        return total;
    }

    void display() const override {
        BoardGame::display();
        cout << " Do kho chien thuat: " << complexityLevel << "/5"
             << " | Phu thu huong dan luat: "
             << ((complexityLevel >= 4) ? guideFee : 0.0) << " VND" << endl;
    }

    virtual ~StrategyBoardGame() {}
};

// 17. PartyBoardGame: Board game nhom / tiec tung (Da ke thua BoardGame + IDiscountable)
class PartyBoardGame : public BoardGame, public IDiscountable {
private:
    bool teamBased;           // Co chia doi thi dau hay khong
    double groupDiscountRate; // Ty le giam gia nhom khi thue >= 2 gio (0.0 -> 0.5)

public:
    PartyBoardGame(string id, string n, int qty, ProductStatus s,
                   string pub, int minP, int maxP, int timeH, int age,
                   double rate, bool isTeamBased = true, double discountRate = 0.15,
                   double lateFee = 0.0, double replaceCost = -1.0)
        : BoardGame(id, n, qty, s, pub, minP, maxP, timeH, age, rate, lateFee, replaceCost) {
        teamBased = isTeamBased;
        if (discountRate < 0.0) groupDiscountRate = 0.0;
        else if (discountRate > 0.5) groupDiscountRate = 0.5;
        else groupDiscountRate = discountRate;
    }

    bool isTeamBased() const { return teamBased; }
    double getGroupDiscountRate() const { return groupDiscountRate; }

    bool setTeamBased(bool isTeamBased) {
        teamBased = isTeamBased;
        return true;
    }

    bool setGroupDiscountRate(double discountRate) {
        if (discountRate < 0.0 || discountRate > 0.5) return false;
        groupDiscountRate = discountRate;
        return true;
    }

    // Cai dat giao dien IDiscountable
    double getDiscountRate() const override {
        return groupDiscountRate;
    }

    double calculateDiscount(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount * groupDiscountRate;
    }

    double getFinalPrice(double amount) const override {
        if (amount <= 0.0) return 0.0;
        return amount - calculateDiscount(amount);
    }

    string getProductType() const override {
        return "PartyBoardGame";
    }

    // Ap dung uu dai nhom qua IDiscountable khi thue tu 2 gio tro len
    double calculateRentalFee(int hours) const override {
        if (hours <= 0) return 0.0;
        double rawTotal = hourlyRate * hours;
        return (hours >= 2) ? getFinalPrice(rawTotal) : rawTotal;
    }

    void display() const override {
        BoardGame::display();
        cout << " Che do choi: " << (teamBased ? "Chia phe / Dong doi" : "Ca nhan vui nhon")
             << " | Uu dai thue >= 2 gio: " << (groupDiscountRate * 100.0) << "%" << endl;
    }

    virtual ~PartyBoardGame() {}
};


// =====================================================================
// F. QUAN LY TON KHO & DOC DU LIEU CSV
// =====================================================================

// 18. InventoryManager (lop thu 19 tinh ca CSVReader)
class InventoryManager : public CSVReader {
private:
    map<string, Product*> stockMap;    // Tra cuu nhanh san pham theo productID
    map<string, int> reservedQuantity; // So luong dang giu cho theo productID

    ProductStatus docTrangThai(const string& s) const {
        string clean = catKhoangTrang(s);
        if (clean == "DAMAGED") return DAMAGED;
        if (clean == "OUT_OF_STOCK") return OUT_OF_STOCK;
        return AVAILABLE;
    }

    bool chuaTuKhoa(const string& chuoi, const string& tuKhoa) const {
        return chuoi.find(tuKhoa) != string::npos;
    }

    double docPhiTreHan(const vector<string>& cot, const vector<string>& header) const {
        string lateStr = layGiaTri(cot, header, "late_fee_per_day_vnd");
        if (lateStr.empty()) lateStr = layGiaTri(cot, header, "late_fee_vnd_per_day");
        if (lateStr.empty()) lateStr = layGiaTri(cot, header, "late_fee_vnd");
        return docSoThuc(lateStr, 0.0);
    }

public:
    InventoryManager() = default;
    ~InventoryManager() override = default;

    // Dang ky 1 san pham vao kho
    bool registerProduct(Product* product) {
        if (product == nullptr || product->getProductID().empty()) {
            return false;
        }
        stockMap[product->getProductID()] = product;
        if (reservedQuantity.find(product->getProductID()) == reservedQuantity.end()) {
            reservedQuantity[product->getProductID()] = 0;
        }
        return true;
    }

    // Dang ky danh sach san pham vao kho
    void registerProducts(const vector<Product*>& danhSach) {
        for (Product* p : danhSach) {
            registerProduct(p);
        }
    }

    // Tim san pham theo ma (O(log n))
    Product* findProduct(const string& productID) const {
        auto it = stockMap.find(productID);
        if (it == stockMap.end()) return nullptr;
        return it->second;
    }

    // Kiem tra ton kho co du so luong yeu cau hay khong
    bool checkStock(const string& productID, int requestedQty = 1) const {
        Product* p = findProduct(productID);
        if (p == nullptr) return false;
        return p->isAvailable(requestedQty);
    }

    // Giu cho ton kho truoc khi hoan tat giao dich
    bool reserveStock(const string& productID, int qty) {
        Product* p = findProduct(productID);
        if (p == nullptr || qty <= 0) return false;
        if (!p->decreaseStock(qty)) return false;
        reservedQuantity[productID] += qty;
        return true;
    }

    // Giai phong so luong da giu cho
    bool releaseStock(const string& productID, int qty) {
        Product* p = findProduct(productID);
        if (p == nullptr || qty <= 0) return false;
        auto it = reservedQuantity.find(productID);
        if (it == reservedQuantity.end() || it->second < qty) return false;
        if (!p->increaseStock(qty)) return false;
        it->second -= qty;
        return true;
    }

    // Tang ton kho (nhap hang / khach tra hang)
    bool increaseStock(const string& productID, int qty) {
        Product* p = findProduct(productID);
        if (p == nullptr) return false;
        return p->increaseStock(qty);
    }

    // Giam ton kho truc tiep (ban / thue)
    bool decreaseStock(const string& productID, int qty) {
        Product* p = findProduct(productID);
        if (p == nullptr) return false;
        return p->decreaseStock(qty);
    }

    // Dem so luong mat hang theo loai nho da hinh getProductType()
    int countByType(const string& productType) const {
        int count = 0;
        for (const auto& entry : stockMap) {
            if (entry.second != nullptr && entry.second->getProductType() == productType) {
                count++;
            }
        }
        return count;
    }

    int getReservedCount(const string& productID) const {
        auto it = reservedQuantity.find(productID);
        if (it == reservedQuantity.end()) return 0;
        return it->second;
    }

    size_t getTotalTrackedProducts() const {
        return stockMap.size();
    }

    // Doc file comic_books.csv -> tu dong phan loai StandardComic / CollectorComic
    // va gom them MangaSet cho cac series >= 2 tap neu taoThemMangaSet = true
    bool docFileComicBooks(const string& tenFile, vector<Product*>& danhSach, bool taoThemMangaSet = true) {
        vector<string> header;
        vector<vector<string>> rows;
        if (!docToanBoCSV(tenFile, header, rows)) {
            return false;
        }

        struct SeriesAccumulator {
            string author;
            string publisher;
            string genre;
            int volCount = 0;
            int minQty = 999999;
            double sumBuyPrice = 0.0;
            double sumRentPrice = 0.0;
            double sumLateFee = 0.0;
            double sumReplaceCost = 0.0;
        };
        map<string, SeriesAccumulator> seriesMap;

        for (const auto& cot : rows) {
            string id = layGiaTri(cot, header, "product_id");
            if (id.empty()) continue;

            string name = layGiaTri(cot, header, "display_name");
            string series = layGiaTri(cot, header, "series_title");
            int qty = docSo(layGiaTri(cot, header, "quantity"), 0);
            ProductStatus st = docTrangThai(layGiaTri(cot, header, "status"));
            string author = layGiaTri(cot, header, "author");
            string genre = layGiaTri(cot, header, "genre");
            int vol = docSo(layGiaTri(cot, header, "volume"), 1);
            string pub = layGiaTri(cot, header, "publisher");
            string edition = layGiaTri(cot, header, "edition");
            int pubYear = docSo(layGiaTri(cot, header, "publication_year"), 0);
            string mfgDate = layGiaTri(cot, header, "manufacture_date");
            int mfgYear = (mfgDate.size() >= 4) ? docSo(mfgDate.substr(0, 4), 0) : 0;

            double rent = docSoThuc(layGiaTri(cot, header, "rental_price_vnd"), 0.0);
            double buy = docSoThuc(layGiaTri(cot, header, "purchase_price_vnd"), 0.0);
            double lateFee = docPhiTreHan(cot, header);

            string repStr = layGiaTri(cot, header, "replacement_cost_vnd");
            double replaceCost = repStr.empty() ? -1.0 : docSoThuc(repStr, -1.0);

            bool laBanSuuTam =
                chuaTuKhoa(name, "Collector") || chuaTuKhoa(name, "Limited") ||
                chuaTuKhoa(name, "Đặc biệt") || chuaTuKhoa(name, "Dac biet") ||
                chuaTuKhoa(name, "Giới hạn") || chuaTuKhoa(name, "Gioi han") ||
                chuaTuKhoa(edition, "Collector") || chuaTuKhoa(edition, "Limited") ||
                chuaTuKhoa(edition, "Đặc biệt") || chuaTuKhoa(edition, "Giới hạn") ||
                (buy >= 75000.0);

            if (laBanSuuTam) {
                string edCode = "COL-" + id;
                double deposit = (buy > 0.0) ? (buy * 0.5) : 30000.0;
                danhSach.push_back(new CollectorComic(
                    id, name, qty, st, author, pub, genre, vol, rent, buy,
                    edCode, deposit, 0.10, lateFee, replaceCost
                ));
            } else {
                bool laTaiBan =
                    chuaTuKhoa(edition, "Tái bản") || chuaTuKhoa(edition, "Tai ban") ||
                    chuaTuKhoa(edition, "Reprint") ||
                    (pubYear > 0 && mfgYear > 0 && (mfgYear - pubYear >= 10));
                danhSach.push_back(new StandardComic(
                    id, name, qty, st, author, pub, genre, vol, rent, buy,
                    laTaiBan, lateFee, replaceCost
                ));
            }

            if (taoThemMangaSet && !series.empty()) {
                SeriesAccumulator& acc = seriesMap[series];
                acc.author = author;
                acc.publisher = pub;
                acc.genre = genre;
                acc.volCount++;
                acc.minQty = min(acc.minQty, qty);
                acc.sumBuyPrice += buy;
                acc.sumRentPrice += rent;
                acc.sumLateFee += lateFee;
                acc.sumReplaceCost += (replaceCost >= 0.0 ? replaceCost : buy);
            }
        }

        if (taoThemMangaSet) {
            int setIndex = 1;
            for (const auto& entry : seriesMap) {
                const string& seriesTitle = entry.first;
                const SeriesAccumulator& acc = entry.second;
                if (acc.volCount >= 2) {
                    string prefix = (setIndex < 10) ? "00" : ((setIndex < 100) ? "0" : "");
                    string setID = "MS" + prefix + to_string(setIndex);
                    string setName = "Bo " + seriesTitle + " (" + to_string(acc.volCount) + " tap)";
                    int setQty = (acc.minQty == 999999) ? 0 : acc.minQty;
                    double setLateFee = (acc.sumLateFee > 0.0) ? (acc.sumLateFee / acc.volCount) * 2.0 : 0.0;
                    danhSach.push_back(new MangaSet(
                        setID, setName, acc.sumBuyPrice, setQty, AVAILABLE,
                        acc.author, acc.publisher, acc.genre,
                        acc.volCount, 0.15, acc.sumRentPrice, setLateFee, acc.sumReplaceCost
                    ));
                    setIndex++;
                }
            }
        }

        return true;
    }

    // Doc file board_games.csv -> tu phan loai CardGame, PartyBoardGame, StrategyBoardGame, BoardGame
    bool docFileBoardGames(const string& tenFile, vector<Product*>& danhSach) {
        vector<string> header;
        vector<vector<string>> rows;
        if (!docToanBoCSV(tenFile, header, rows)) {
            return false;
        }

        for (const auto& cot : rows) {
            string id = layGiaTri(cot, header, "product_id");
            if (id.empty()) continue;

            string name = layGiaTri(cot, header, "display_name");
            int qty = docSo(layGiaTri(cot, header, "quantity"), 0);
            ProductStatus st = docTrangThai(layGiaTri(cot, header, "status"));
            string pub = layGiaTri(cot, header, "publisher");
            string cat = layGiaTri(cot, header, "category");
            string thm = layGiaTri(cot, header, "theme");
            string mech = layGiaTri(cot, header, "game_mechanics");
            int minP = docSo(layGiaTri(cot, header, "min_players"), 1);
            int maxP = docSo(layGiaTri(cot, header, "max_players"), minP);
            int timeH = docSo(layGiaTri(cot, header, "play_time_hours"), 1);
            int minAge = docSo(layGiaTri(cot, header, "min_age"), 0);
            int csvComplexity = docSo(layGiaTri(cot, header, "complexity_1_to_5"), 0);
            double rate = docSoThuc(layGiaTri(cot, header, "rental_price_vnd"), 0.0);
            double lateFee = docPhiTreHan(cot, header);

            string repStr = layGiaTri(cot, header, "replacement_cost_vnd");
            if (repStr.empty()) repStr = layGiaTri(cot, header, "reference_purchase_price_vnd");
            double replaceCost = repStr.empty() ? -1.0 : docSoThuc(repStr, -1.0);

            bool laCardGame =
                chuaTuKhoa(cat, "Thẻ bài") || chuaTuKhoa(thm, "Thẻ bài") ||
                chuaTuKhoa(cat, "The bai") || chuaTuKhoa(thm, "The bai") ||
                chuaTuKhoa(cat, "Card") || chuaTuKhoa(thm, "Card") ||
                chuaTuKhoa(cat, "Bài") || chuaTuKhoa(thm, "Bài") ||
                chuaTuKhoa(cat, "bài") || chuaTuKhoa(thm, "bài");

            bool laPartyGame =
                chuaTuKhoa(cat, "Tiệc") || chuaTuKhoa(thm, "Tiệc") ||
                chuaTuKhoa(cat, "Tiec") || chuaTuKhoa(thm, "Tiec") ||
                chuaTuKhoa(cat, "Party") || chuaTuKhoa(thm, "Party") ||
                chuaTuKhoa(cat, "Ẩn vai") || chuaTuKhoa(thm, "Ẩn vai") ||
                chuaTuKhoa(cat, "Bluff") || chuaTuKhoa(thm, "Bluff") ||
                (maxP >= 8);

            bool laStrategyGame =
                chuaTuKhoa(cat, "Chiến lược") || chuaTuKhoa(thm, "Chiến lược") ||
                chuaTuKhoa(cat, "Chien luoc") || chuaTuKhoa(thm, "Chien luoc") ||
                chuaTuKhoa(cat, "Strategy") || chuaTuKhoa(thm, "Strategy") ||
                chuaTuKhoa(cat, "Chiến thuật") || chuaTuKhoa(thm, "Chiến thuật") ||
                chuaTuKhoa(cat, "Kinh tế") || chuaTuKhoa(thm, "Kinh tế") ||
                (csvComplexity >= 3);

            if (laCardGame) {
                int defaultCards = chuaTuKhoa(cat, "bộ bài") ? 108 : 54;
                danhSach.push_back(new CardGame(
                    id, name, qty, st, pub, minP, maxP, timeH, minAge,
                    defaultCards, cat, rate, lateFee, replaceCost
                ));
            } else if (laPartyGame) {
                bool chiaDoi =
                    chuaTuKhoa(cat, "Ẩn vai") || chuaTuKhoa(mech, "phe") ||
                    chuaTuKhoa(cat, "từ ngữ") || chuaTuKhoa(cat, "vẽ") || (maxP >= 8);
                danhSach.push_back(new PartyBoardGame(
                    id, name, qty, st, pub, minP, maxP, timeH, minAge,
                    rate, chiaDoi, 0.15, lateFee, replaceCost
                ));
            } else if (laStrategyGame) {
                int complexity = csvComplexity;
                if (complexity <= 0) {
                    if (chuaTuKhoa(cat, "nặng") || timeH >= 3) complexity = 5;
                    else if (timeH >= 2) complexity = 4;
                    else complexity = 3;
                }
                danhSach.push_back(new StrategyBoardGame(
                    id, name, qty, st, pub, minP, maxP, timeH, minAge,
                    rate, complexity, 15000.0, lateFee, replaceCost
                ));
            } else {
                danhSach.push_back(new BoardGame(
                    id, name, qty, st, pub, minP, maxP, timeH, minAge,
                    rate, lateFee, replaceCost
                ));
            }
        }

        return true;
    }

    // Doc ca 2 file CSV va dang ky toan bo san pham vao stockMap
    bool docTatCaSanPham(const string& fileComic, const string& fileBoardGame,
                         vector<Product*>& danhSach, bool taoThemMangaSet = true) {
        size_t startIdx = danhSach.size();
        bool okComic = docFileComicBooks(fileComic, danhSach, taoThemMangaSet);
        bool okGame = docFileBoardGames(fileBoardGame, danhSach);
        for (size_t i = startIdx; i < danhSach.size(); i++) {
            registerProduct(danhSach[i]);
        }
        return okComic && okGame;
    }
};

#endif
