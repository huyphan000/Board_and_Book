
#ifndef PAYMENT_H
#define PAYMENT_H

#include <iostream>
#include <string>
using namespace std;

// =====================================================
// 1. ENUM: PaymentStatus
// =====================================================

enum PaymentStatus {
    UNPAID,     // Chua thanh toan
    PAID,       // Da thanh toan
    REFUNDED    // Da hoan tien
};


// =====================================================
// 2. STRUCT: PaymentResult
// =====================================================

struct PaymentResult {
    bool success;
    string message;

    PaymentResult(bool s = false, string m = "")
        : success(s), message(m) {
    }
};


// =====================================================
// 3. LOP CHA TRUU TUONG: Payment
// =====================================================

class Payment {
private:
    string paymentID;
    string transactionID;
    double amount;
    double transactionFee;
    double totalAmount;
    string paymentDate;
    PaymentStatus status;

public:
    // Ham khoi tao
    Payment(string id, string tid, double a,
        double fee = 0, string date = "")
        : paymentID(id),
        transactionID(tid),
        amount(a),
        transactionFee(fee),
        totalAmount(0),
        paymentDate(date),
        status(UNPAID) {

        if (amount < 0) amount = 0;
        if (transactionFee < 0) transactionFee = 0;

        calculateTotalAmount();
    }

    // Ham huy ao
    virtual ~Payment() {}

    // Getter
    string getPaymentID() const {
        return paymentID;
    }

    string getTransactionID() const {
        return transactionID;
    }

    double getAmount() const {
        return amount;
    }

    double getTransactionFee() const {
        return transactionFee;
    }

    double getTotalAmount() const {
        return totalAmount;
    }

    string getPaymentDate() const {
        return paymentDate;
    }

    PaymentStatus getStatus() const {
        return status;
    }

    // Setter
    void setTransactionFee(double fee) {
        if (fee >= 0) {
            transactionFee = fee;
            calculateTotalAmount();
        }
    }

    void setPaymentDate(string date) {
        paymentDate = date;
    }

    void setStatus(PaymentStatus s) {
        status = s;
    }

    // Tinh tong tien thanh toan
    double calculateTotalAmount() {
        totalAmount = amount + transactionFee;
        return totalAmount;
    }

    // Phuong thuc thuan ao: bat buoc lop con cai dat
    virtual PaymentResult processPayment() = 0;

    // Hoan tien
    virtual PaymentResult refundPayment() {
        if (status != PAID) {
            return PaymentResult(
                false,
                "Khong the hoan tien: giao dich chua thanh toan."
            );
        }

        status = REFUNDED;

        return PaymentResult(
            true,
            "Hoan tien thanh cong."
        );
    }

    // Hien thi thong tin thanh toan
    virtual void displayPayment() const {
        cout << "\n========== THONG TIN THANH TOAN ==========\n";
        cout << "Ma thanh toan: " << paymentID << endl;
        cout << "Ma giao dich thue: " << transactionID << endl;
        cout << "So tien: " << amount << " VND\n";
        cout << "Phi giao dich: " << transactionFee << " VND\n";
        cout << "Tong thanh toan: " << totalAmount << " VND\n";
        cout << "Ngay thanh toan: " << paymentDate << endl;

        cout << "Trang thai: ";
        if (status == UNPAID) {
            cout << "Chua thanh toan\n";
        }
        else if (status == PAID) {
            cout << "Da thanh toan\n";
        }
        else {
            cout << "Da hoan tien\n";
        }
    }
};


// =====================================================
// 4. LOP CON: CashPayment
// =====================================================

class CashPayment : public Payment {
private:
    double receivedAmount;
    double changeAmount;

public:
    CashPayment(string id, string tid, double a,
        double received, double fee = 0)
        : Payment(id, tid, a, fee),
        receivedAmount(received),
        changeAmount(0) {

        if (receivedAmount < 0) {
            receivedAmount = 0;
        }
    }

    // Getter
    double getReceivedAmount() const {
        return receivedAmount;
    }

    double getChangeAmount() const {
        return changeAmount;
    }

    // Setter
    void setReceivedAmount(double amount) {
        if (amount >= 0) {
            receivedAmount = amount;
        }
    }

    // Kiem tra tien khach dua co du khong
    bool verifyCashAmount() const {
        return receivedAmount >= getTotalAmount();
    }

    // Tinh tien thua
    double calculateChange() {
        if (!verifyCashAmount()) {
            changeAmount = 0;
            return 0;
        }

        changeAmount = receivedAmount - getTotalAmount();
        return changeAmount;
    }

    // Xu ly thanh toan tien mat
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyCashAmount()) {
            return PaymentResult(
                false,
                "So tien khach dua khong du."
            );
        }

        calculateChange();
        setStatus(PAID);

        return PaymentResult(
            true,
            "Thanh toan tien mat thanh cong."
        );
    }

    // Hien thi thong tin tien mat
    void displayPayment() const override {
        Payment::displayPayment();

        cout << "Tien khach dua: "
            << receivedAmount << " VND\n";

        cout << "Tien thua: "
            << changeAmount << " VND\n";
    }
};


// =====================================================
// 5. LOP CHAU: CashAtCounter
// =====================================================

class CashAtCounter : public CashPayment {
private:
    string counterID;
    string staffID;
    string cashierName;

public:
    CashAtCounter(string id, string tid, double a,
        string cid, string sid, string name)
        : CashPayment(id, tid, a, a),
        counterID(cid),
        staffID(sid),
        cashierName(name) {
    }

    // Getter
    string getCounterID() const {
        return counterID;
    }

    string getStaffID() const {
        return staffID;
    }

    string getCashierName() const {
        return cashierName;
    }

    // Setter
    void setCashierName(string name) {
        cashierName = name;
    }

    // Xu ly thanh toan tai quay
    PaymentResult processPayment() override {
        return CashPayment::processPayment();
    }

    // Hien thi thong tin tai quay
    void displayPayment() const override {
        CashPayment::displayPayment();

        cout << "Ma quay: " << counterID << endl;
        cout << "Ma nhan vien: " << staffID << endl;
        cout << "Thu ngan: " << cashierName << endl;
    }
};


// =====================================================
// 6. LOP CON: BankTransferPayment
// =====================================================

class BankTransferPayment : public Payment {
private:
    string bankName;
    string transactionReference;
    string accountNumber;

public:
    BankTransferPayment(string id, string tid, double a,
        string bank, string reference,
        string account, double fee = 0)
        : Payment(id, tid, a, fee),
        bankName(bank),
        transactionReference(reference),
        accountNumber(account) {
    }

    // Getter
    string getBankName() const {
        return bankName;
    }

    string getTransactionReference() const {
        return transactionReference;
    }

    string getAccountNumber() const {
        return accountNumber;
    }

    // Kiem tra thong tin chuyen khoan
    bool verifyBankTransfer() const {
        return !bankName.empty() &&
            !accountNumber.empty() &&
            checkReference();
    }

    // Kiem tra ma tham chieu
    bool checkReference() const {
        return !transactionReference.empty();
    }

    // Xu ly chuyen khoan
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyBankTransfer()) {
            return PaymentResult(
                false,
                "Thong tin chuyen khoan khong hop le."
            );
        }

        setStatus(PAID);

        return PaymentResult(
            true,
            "Xac nhan chuyen khoan thanh cong (mo phong)."
        );
    }

    // Hien thi thong tin chuyen khoan
    void displayPayment() const override {
        Payment::displayPayment();

        cout << "Ngan hang: " << bankName << endl;
        cout << "Ma tham chieu: "
            << transactionReference << endl;

        cout << "So tai khoan: "
            << accountNumber << endl;
    }
};


// =====================================================
// 7. LOP CHAU: QRBankTransfer
// =====================================================

class QRBankTransfer : public BankTransferPayment {
private:
    string QRcode;
    string transferContent;

public:
    QRBankTransfer(string id, string tid, double a,
        string bank, string reference,
        string account, string qr,
        string content)
        : BankTransferPayment(id, tid, a,
            bank, reference, account),
        QRcode(qr),
        transferContent(content) {
    }

    // Getter
    string getQRcode() const {
        return QRcode;
    }

    string getTransferContent() const {
        return transferContent;
    }

    // Tao ma QR mo phong
    string generateQRCode() {
        QRcode = getBankName() + "|" +
            getAccountNumber() + "|" +
            getTransactionID() + "|" +
            to_string(getTotalAmount());

        return QRcode;
    }

    // Kiem tra ma QR
    bool scanQRCode() const {
        return !QRcode.empty();
    }

    // Xac minh giao dich QR
    bool verifyQRTransaction() const {
        return scanQRCode() &&
            !transferContent.empty() &&
            verifyBankTransfer();
    }

    // Xu ly thanh toan QR
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyQRTransaction()) {
            return PaymentResult(
                false,
                "Thong tin ma QR khong hop le."
            );
        }

        setStatus(PAID);

        return PaymentResult(
            true,
            "Thanh toan QR thanh cong (mo phong)."
        );
    }

    // Hien thi thong tin QR
    void displayPayment() const override {
        BankTransferPayment::displayPayment();

        cout << "Ma QR: " << QRcode << endl;
        cout << "Noi dung chuyen khoan: "
            << transferContent << endl;
    }
};


// =====================================================
// 8. LOP CON: EWalletPayment
// =====================================================

class EWalletPayment : public Payment {
private:
    string walletProvider;
    string walletID;
    string transactionCode;

public:
    EWalletPayment(string id, string tid, double a,
        string provider, string wallet,
        string code, double fee = 0)
        : Payment(id, tid, a, fee),
        walletProvider(provider),
        walletID(wallet),
        transactionCode(code) {
    }

    // Getter
    string getWalletProvider() const {
        return walletProvider;
    }

    string getWalletID() const {
        return walletID;
    }

    string getTransactionCode() const {
        return transactionCode;
    }

    // Kiem tra tai khoan vi
    bool verifyWallet() const {
        return !walletProvider.empty() &&
            !walletID.empty();
    }

    // Xac nhan ma giao dich
    bool confirmTransaction() const {
        return !transactionCode.empty();
    }

    // Xu ly thanh toan vi dien tu
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyWallet() || !confirmTransaction()) {
            return PaymentResult(
                false,
                "Thong tin vi dien tu khong hop le."
            );
        }

        setStatus(PAID);

        return PaymentResult(
            true,
            "Thanh toan vi dien tu thanh cong (mo phong)."
        );
    }

    // Hien thi thong tin vi dien tu
    void displayPayment() const override {
        Payment::displayPayment();

        cout << "Nha cung cap vi: "
            << walletProvider << endl;

        cout << "Tai khoan vi: "
            << walletID << endl;

        cout << "Ma giao dich vi: "
            << transactionCode << endl;
    }
};


// =====================================================
// 9. LOP CHAU: MomoPayment
// =====================================================

class MomoPayment : public EWalletPayment {
private:
    string momoAccount;
    string momoTransactionID;
    string momoStatus;

public:
    MomoPayment(string id, string tid, double a,
        string account, string code)
        : EWalletPayment(id, tid, a,
            "MoMo", account, code),
        momoAccount(account),
        momoTransactionID(code),
        momoStatus("PENDING") {
    }

    // Getter
    string getMomoAccount() const {
        return momoAccount;
    }

    string getMomoTransactionID() const {
        return momoTransactionID;
    }

    string getMomoStatus() const {
        return momoStatus;
    }

    // Kiem tra tai khoan MoMo
    bool connectMomoAccount() const {
        return !momoAccount.empty();
    }

    bool verifyMomoAccount() const {
        return connectMomoAccount();
    }

    // Xac nhan giao dich MoMo
    bool confirmMomoTransaction() const {
        return !momoTransactionID.empty();
    }

    // Xu ly thanh toan MoMo
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyMomoAccount() ||
            !confirmMomoTransaction()) {

            momoStatus = "FAILED";

            return PaymentResult(
                false,
                "Thong tin giao dich MoMo khong hop le."
            );
        }

        setStatus(PAID);
        momoStatus = "SUCCESS";

        return PaymentResult(
            true,
            "Thanh toan MoMo thanh cong (mo phong)."
        );
    }

    // Hien thi thong tin MoMo
    void displayPayment() const override {
        EWalletPayment::displayPayment();

        cout << "Tai khoan MoMo: "
            << momoAccount << endl;

        cout << "Ma giao dich MoMo: "
            << momoTransactionID << endl;

        cout << "Trang thai MoMo: "
            << momoStatus << endl;
    }
};


// =====================================================
// 10. LOP CHAU: ZaloPayPayment
// =====================================================

class ZaloPayPayment : public EWalletPayment {
private:
    string zaloPayAccount;
    string zaloPayTransactionID;
    string zaloPayStatus;

public:
    ZaloPayPayment(string id, string tid, double a,
        string account, string code)
        : EWalletPayment(id, tid, a,
            "ZaloPay", account, code),
        zaloPayAccount(account),
        zaloPayTransactionID(code),
        zaloPayStatus("PENDING") {
    }

    // Getter
    string getZaloPayAccount() const {
        return zaloPayAccount;
    }

    string getZaloPayTransactionID() const {
        return zaloPayTransactionID;
    }

    string getZaloPayStatus() const {
        return zaloPayStatus;
    }

    // Kiem tra tai khoan ZaloPay
    bool connectZaloPayAccount() const {
        return !zaloPayAccount.empty();
    }

    bool verifyZaloPayAccount() const {
        return connectZaloPayAccount();
    }

    // Xac nhan giao dich ZaloPay
    bool confirmZaloPayTransaction() const {
        return !zaloPayTransactionID.empty();
    }

    // Xu ly thanh toan ZaloPay
    PaymentResult processPayment() override {
        if (getStatus() == PAID) {
            return PaymentResult(
                false,
                "Giao dich da duoc thanh toan."
            );
        }

        if (getStatus() == REFUNDED) {
            return PaymentResult(
                false,
                "Giao dich da hoan tien."
            );
        }

        if (!verifyZaloPayAccount() ||
            !confirmZaloPayTransaction()) {

            zaloPayStatus = "FAILED";

            return PaymentResult(
                false,
                "Thong tin giao dich ZaloPay khong hop le."
            );
        }

        setStatus(PAID);
        zaloPayStatus = "SUCCESS";

        return PaymentResult(
            true,
            "Thanh toan ZaloPay thanh cong (mo phong)."
        );
    }

    // Hien thi thong tin ZaloPay
    void displayPayment() const override {
        EWalletPayment::displayPayment();

        cout << "Tai khoan ZaloPay: "
            << zaloPayAccount << endl;

        cout << "Ma giao dich ZaloPay: "
            << zaloPayTransactionID << endl;

        cout << "Trang thai ZaloPay: "
            << zaloPayStatus << endl;
    }
};

#endif
