
#ifndef FEE_CALCULATOR_H
#define FEE_CALCULATOR_H

#include <iostream>
#include <string>
using namespace std;

// Muc do hu hong cua san pham
enum DamageLevel {
    NO_DAMAGE,       // Khong hu hong
    MINOR_DAMAGE,    // Hu hong nhe
    MAJOR_DAMAGE     // Hu hong nang
};

// =====================================================
// 1. LOP CHA: FeeCalculator
// =====================================================

class FeeCalculator {
private:
    double vatRate; // Thue VAT, mac dinh 8%

public:
    // Ham khoi tao
    FeeCalculator(double rate = 0.08) {
        vatRate = (rate >= 0 && rate <= 1) ? rate : 0.08;
    }

    virtual ~FeeCalculator() {}

    // Getter va setter
    double getVATRate() const {
        return vatRate;
    }

    void setVATRate(double rate) {
        if (rate >= 0 && rate <= 1) {
            vatRate = rate;
        }
    }

    // Tinh tong tien truoc thue
    double calculateSubtotal(double rentalFee,
        double lateFee,
        double damageFee) const {
        if (rentalFee < 0 || lateFee < 0 || damageFee < 0) {
            return 0;
        }

        return rentalFee + lateFee + damageFee;
    }

    // Tinh phi tre han theo ngay
    double calculateLateFee(int lateDays,
        double lateFeePerDay) const {
        if (lateDays < 0 || lateFeePerDay < 0) {
            return 0;
        }

        return lateDays * lateFeePerDay;
    }

    // Tinh thue VAT
    double calculateVAT(double subtotal) const {
        if (subtotal < 0) {
            return 0;
        }

        return subtotal * vatRate;
    }

    // Tinh tong tien khach phai tra sau VAT
    double calculateFinalPayable(double subtotal) const {
        if (subtotal < 0) {
            return 0;
        }

        return subtotal + calculateVAT(subtotal);
    }

    // Tinh tien hoan tra sau khi tru khoan khau tru
    double calculateRefundAmount(double paidAmount,
        double deduction) const {
        if (paidAmount < 0 || deduction < 0 ||
            deduction > paidAmount) {
            return 0;
        }

        return paidAmount - deduction;
    }
};


// =====================================================
// 2. LOP CON: ComicBookFeeCalculator
// =====================================================

class ComicBookFeeCalculator : public FeeCalculator {
private:
    double rentalPricePerMonth;
    double lateFeePerDay;
    double damageFeeMinor;
    double damageFeeMajor;

public:
    ComicBookFeeCalculator(double rentalPrice = 0,
        double lateFee = 0,
        double minorFee = 0,
        double majorFee = 0,
        double vat = 0.08)
        : FeeCalculator(vat) {

        rentalPricePerMonth = rentalPrice;
        lateFeePerDay = lateFee;
        damageFeeMinor = minorFee;
        damageFeeMajor = majorFee;
    }

    // Getter
    double getRentalPricePerMonth() const {
        return rentalPricePerMonth;
    }

    double getLateFeePerDay() const {
        return lateFeePerDay;
    }

    double getDamageFeeMinor() const {
        return damageFeeMinor;
    }

    double getDamageFeeMajor() const {
        return damageFeeMajor;
    }

    // Setter
    void setRentalPricePerMonth(double price) {
        if (price >= 0) {
            rentalPricePerMonth = price;
        }
    }

    void setLateFeePerDay(double fee) {
        if (fee >= 0) {
            lateFeePerDay = fee;
        }
    }

    void setDamageFeeMinor(double fee) {
        if (fee >= 0) {
            damageFeeMinor = fee;
        }
    }

    void setDamageFeeMajor(double fee) {
        if (fee >= 0) {
            damageFeeMajor = fee;
        }
    }
};


// =====================================================
// 3. LOP CHAU: ComicRentalFeeCalculator
// =====================================================

class ComicRentalFeeCalculator : public ComicBookFeeCalculator {
private:
    int rentalMonths;

public:
    ComicRentalFeeCalculator(double rentalPrice,
        double lateFee,
        double minorFee,
        double majorFee,
        int months,
        double vat = 0.08)
        : ComicBookFeeCalculator(rentalPrice, lateFee,
            minorFee, majorFee, vat) {
        rentalMonths = (months >= 0) ? months : 0;
    }

    int getRentalMonths() const {
        return rentalMonths;
    }

    void setRentalMonths(int months) {
        if (months >= 0) {
            rentalMonths = months;
        }
    }

    // Tinh tien thue truyá»‡n theo thang
    double calculateRentalFee() const {
        return getRentalPricePerMonth() * rentalMonths;
    }
};


// =====================================================
// 4. LOP CHAU: ComicDamageFeeCalculator
// =====================================================

class ComicDamageFeeCalculator : public ComicBookFeeCalculator {
private:
    DamageLevel damageLevel;

public:
    ComicDamageFeeCalculator(double rentalPrice,
        double lateFee,
        double minorFee,
        double majorFee,
        DamageLevel level,
        double vat = 0.08)
        : ComicBookFeeCalculator(rentalPrice, lateFee,
            minorFee, majorFee, vat) {
        damageLevel = level;
    }

    DamageLevel getDamageLevel() const {
        return damageLevel;
    }

    void setDamageLevel(DamageLevel level) {
        damageLevel = level;
    }

    // Tinh phi hu hong truyá»‡n
    double calculateDamageFee() const {
        if (damageLevel == MINOR_DAMAGE) {
            return getDamageFeeMinor();
        }

        if (damageLevel == MAJOR_DAMAGE) {
            return getDamageFeeMajor();
        }

        return 0;
    }
};


// =====================================================
// 5. LOP CON: BoardGameFeeCalculator
// =====================================================

class BoardGameFeeCalculator : public FeeCalculator {
private:
    double rentalPricePerHour;
    double lateFeePerDay;
    double damageFeeMinor;
    double damageFeeMajor;

public:
    BoardGameFeeCalculator(double rentalPrice = 0,
        double lateFee = 0,
        double minorFee = 0,
        double majorFee = 0,
        double vat = 0.08)
        : FeeCalculator(vat) {

        rentalPricePerHour = rentalPrice;
        lateFeePerDay = lateFee;
        damageFeeMinor = minorFee;
        damageFeeMajor = majorFee;
    }

    // Getter
    double getRentalPricePerHour() const {
        return rentalPricePerHour;
    }

    double getLateFeePerDay() const {
        return lateFeePerDay;
    }

    double getDamageFeeMinor() const {
        return damageFeeMinor;
    }

    double getDamageFeeMajor() const {
        return damageFeeMajor;
    }

    // Setter
    void setRentalPricePerHour(double price) {
        if (price >= 0) {
            rentalPricePerHour = price;
        }
    }

    void setLateFeePerDay(double fee) {
        if (fee >= 0) {
            lateFeePerDay = fee;
        }
    }

    void setDamageFeeMinor(double fee) {
        if (fee >= 0) {
            damageFeeMinor = fee;
        }
    }

    void setDamageFeeMajor(double fee) {
        if (fee >= 0) {
            damageFeeMajor = fee;
        }
    }
};


// =====================================================
// 6. LOP CHAU: BoardGameRentalFeeCalculator
// =====================================================

class BoardGameRentalFeeCalculator : public BoardGameFeeCalculator {
private:
    int rentalHours;

public:
    BoardGameRentalFeeCalculator(double rentalPrice,
        double lateFee,
        double minorFee,
        double majorFee,
        int hours,
        double vat = 0.08)
        : BoardGameFeeCalculator(rentalPrice, lateFee,
            minorFee, majorFee, vat) {
        rentalHours = (hours >= 0) ? hours : 0;
    }

    int getRentalHours() const {
        return rentalHours;
    }

    void setRentalHours(int hours) {
        if (hours >= 0) {
            rentalHours = hours;
        }
    }

    // Tinh tien thue board game theo gio
    double calculateRentalFee() const {
        return getRentalPricePerHour() * rentalHours;
    }
};


// =====================================================
// 7. LOP CHAU: BoardGameDamageFeeCalculator
// =====================================================

class BoardGameDamageFeeCalculator : public BoardGameFeeCalculator {
private:
    DamageLevel damageLevel;

public:
    BoardGameDamageFeeCalculator(double rentalPrice,
        double lateFee,
        double minorFee,
        double majorFee,
        DamageLevel level,
        double vat = 0.08)
        : BoardGameFeeCalculator(rentalPrice, lateFee,
            minorFee, majorFee, vat) {
        damageLevel = level;
    }

    DamageLevel getDamageLevel() const {
        return damageLevel;
    }

    void setDamageLevel(DamageLevel level) {
        damageLevel = level;
    }

    // Tinh phi hu hong board game
    double calculateDamageFee() const {
        if (damageLevel == MINOR_DAMAGE) {
            return getDamageFeeMinor();
        }

        if (damageLevel == MAJOR_DAMAGE) {
            return getDamageFeeMajor();
        }

        return 0;
    }
};

#endif
