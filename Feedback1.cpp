// ============================================================================
// Feedback1.cpp — Cài đặt đầy đủ cho Feedback1.h (5 lớp con + FeedbackManager)
// Lưu ý: KHÔNG có lớp mua Board Game (cửa hàng chỉ cho thuê Board Game).
// ============================================================================
#include "Feedback1.h"

#include <fstream>  // Dùng std::ofstream (ghi file) và std::ifstream (đọc file)
#include <iomanip>  // Dùng std::fixed, std::setprecision(2) để làm tròn 2 chữ số thập phân
#include <iostream> // Dùng std::cout

using namespace std;

// ============================================================================
// PHẦN 1: CÁC HÀM PHỤ NỘI BỘ (static -> chỉ dùng trong file Feedback1.cpp này)
// ============================================================================

// Bảo vệ các ký tự đặc biệt ('|', '\', xuống dòng) trước khi ghi xuống file
// để tránh làm lệch cột khi đọc lại bằng dấu phân cách '|'.
static string escapeField(const string& input) {//string&input dùng để mượn và dùng cái dữ liệu của inputt
    string out;
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        if (c == '\\') {
            out += "\\\\";   // Đổi '\' thành '\\'
        } else if (c == '|') {
            out += "\\|";    // Đổi '|' thành '\|' để không bị hiểu nhầm là ranh giới cột
        } else if (c == '\n') {
            out += "\\n";    // Đổi xuống dòng thành chữ "\n" để giữ gọn trên 1 dòng file
        } else if (c != '\r') {
            out.push_back(c); // Giữ nguyên ký tự bình thường
        }
    }
    return out;
}

// Tách 1 dòng trong file thành mảng các cột theo dấu '|' (giải mã ngược escapeField)
static vector<string> splitEscaped(const string& line) {
    vector<string> fields; // Danh sách các cột kết quả
    string current;        // Chuỗi tạm lưu nội dung cột đang đọc
    bool escaping = false; // Cờ đánh dấu ký tự ngay trước đó là '\'

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (escaping) {
            if (c == 'n') {
                current.push_back('\n'); // Khôi phục xuống dòng thật
            } else {
                current.push_back(c);    // Khôi phục '|' hoặc '\'
            }
            escaping = false;
        } else if (c == '\\') {
            escaping = true;             // Bật cờ thoát cho ký tự kế tiếp
        } else if (c == '|') {
            fields.push_back(current);   // Kết thúc 1 cột, lưu vào danh sách
            current.clear();             // Xóa chuỗi tạm để đọc cột mới
        } else {
            current.push_back(c);
        }
    }
    if (escaping) {
        current.push_back('\\');
    }
    fields.push_back(current); // Lưu cột cuối cùng
    return fields;
}

// Chuyển chuỗi sang số nguyên an toàn (trả kết quả qua tham số ok, không làm crash chương trình)
static int parseIntSafe(const string& text, bool& ok) {
    ok = false;
    if (text.empty()) return 0;

    size_t start = 0;
    int sign = 1;
    if (text[0] == '-') {
        sign = -1;
        start = 1;
        if (text.size() == 1) return 0;
    }

    int value = 0;
    for (size_t i = start; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return 0; // Có ký tự không phải chữ số -> lỗi
        value = value * 10 + (text[i] - '0');
    }
    ok = true;
    return value * sign;
}

// Chuyển chuỗi ("1"/"0") sang kiểu bool an toàn
static bool parseBoolSafe(const string& text, bool& ok) {
    if (text == "1") {
        ok = true;
        return true;
    }
    if (text == "0") {
        ok = true;
        return false;
    }
    ok = false;
    return false;
}

// ============================================================================
// PHẦN 2: CHUYỂN ĐỔI ENUM SANG CHUỖI HIỂN THỊ
// ============================================================================
string statusToString(FeedbackStatus status) {
    switch (status) {
        case FeedbackStatus::Pending:   return "Pending";
        case FeedbackStatus::Approved:  return "Approved";
        case FeedbackStatus::Escalated: return "Escalated";
        case FeedbackStatus::Resolved:  return "Resolved";
    }
    return "Unknown";
}

string severityToString(SeverityLevel level) {
    switch (level) {
        case SeverityLevel::Normal:   return "NORMAL";
        case SeverityLevel::Low:      return "LOW";
        case SeverityLevel::High:     return "HIGH";
        case SeverityLevel::Critical: return "CRITICAL";
    }
    return "UNKNOWN";
}

// ============================================================================
// PHẦN 3: LỚP CHA TRỪU TƯỢNG — Feedback
// ============================================================================
Feedback::Feedback(const FeedbackInfo& info)
    // Khởi tạo trực tiếp các biến private bằng Member Initializer List
    : id_(info.id),
      reviewerName_(info.reviewerName),
      targetName_(info.targetName),
      rating_(clampRating(info.rating)),  // Tự động ép số sao nằm trong [1, 5]
      comment_(info.comment),
      status_(FeedbackStatus::Pending),   // Mặc định ban đầu là Chờ duyệt
      storeReply_(),                      // Chưa có phản hồi từ shop
      resolutionNote_() {}                // Chưa có ghi chú xử lý sự cố

// Hàm tiện ích protected: giữ số sao nguyên luôn trong [1, 5]
int Feedback::clampRating(int value) {
    if (value < 1) return 1;
    if (value > 5) return 5;
    return value;
}

// Hàm tiện ích protected: giữ điểm số thực sau tính toán luôn trong [1.0, 5.0]
double Feedback::clampScore(double score) {
    if (score < 1.0) return 1.0;
    if (score > 5.0) return 5.0;
    return score;
}

// Chuyển sang Approved(đã duyệt công khai) nếu đang ở Pending(chờ duyệt)
void Feedback::approve() {
    if (status_ == FeedbackStatus::Pending) {
        status_ = FeedbackStatus::Approved;
    }
}

// Đẩy lên Escalated (cần xử lý gấp) nếu chưa giải quyết xong
void Feedback::escalate() {
    if (status_ != FeedbackStatus::Resolved) {
        status_ = FeedbackStatus::Escalated;
    }
}

// Lưu câu phản hồi của cửa hàng (chỉ lưu khi nội dung không rỗng)
void Feedback::replyByStore(const string& reply) {
    if (!reply.empty()) {
        storeReply_ = reply;
    }
}

// Đóng sự cố: chỉ thành công khi ghi chú không rỗng và chưa Resolved trước đó
bool Feedback::resolve(const string& note) {
    if (note.empty() || status_ == FeedbackStatus::Resolved) {
        return false;
    }
    resolutionNote_ = note;
    status_ = FeedbackStatus::Resolved;
    return true;
}

// Phục hồi trạng thái, phản hồi và ghi chú khi nạp lại từ file
void Feedback::restoreState(FeedbackStatus status, const string& reply, const string& note) {
    status_ = status;
    storeReply_ = reply;
    resolutionNote_ = note;
}

// Template Method Pattern: khung hiển thị thống nhất cho mọi loại Feedback
void Feedback::display() const {
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrec = cout.precision();

    // 1. Phần đầu chung (Header)
    cout << "[" << getType() << "] #" << id_
         << " | Status: " << statusToString(status_)
         << " | Severity: " << severityToString(evaluateSeverity()) << "\n";
    cout << "San pham / Chi nhanh: " << targetName_
         << " | Khach hang: " << reviewerName_ << "\n";
    cout << "Sao goc: " << rating_ << "/5"
         << " | Diem quy doi: " << fixed << setprecision(2) << calculateScore() << "/5.00\n";

    // 2. Gọi hàm ảo displayDetails() -> C++ tự chạy đúng hàm của từng lớp con (Đa hình!)
    displayDetails();

    // 3. Phần chân trang chung (Footer)
    cout << "Binh luan: " << (comment_.empty() ? "(khong co)" : comment_) << "\n";
    if (evaluateSeverity() != SeverityLevel::Normal && status_ != FeedbackStatus::Resolved) {
        cout << ">>> HUONG XU LY: " << generateActionPlan() << "\n";
    }
    if (!storeReply_.empty()) {
        cout << "Phan hoi cua hang: " << storeReply_ << "\n";
    }
    if (!resolutionNote_.empty()) {
        cout << "Ket qua xu ly: " << resolutionNote_ << "\n";
    }

    cout.flags(oldFlags);
    cout.precision(oldPrec);
}

// Đóng gói toàn bộ đối tượng thành 1 dòng chữ ngăn cách bằng '|' để ghi vào file
string Feedback::serialize() const {
    return getTag() + "|" +
           escapeField(id_) + "|" +
           escapeField(reviewerName_) + "|" +
           escapeField(targetName_) + "|" +
           to_string(rating_) + "|" +
           escapeField(comment_) + "|" +
           to_string(static_cast<int>(status_)) + "|" +
           escapeField(storeReply_) + "|" +
           escapeField(resolutionNote_) + "|" +
           serializeDetails(); // Nối thêm phần dữ liệu riêng của lớp con
}

// ============================================================================
// PHẦN 4: LỚP TRUNG GIAN CẤP 2 — RentalFeedback (Dùng chung cho mảng Thuê)
// ============================================================================
RentalFeedback::RentalFeedback(const FeedbackInfo& info, int rentalDays, bool durationEnough)
    : Feedback(info),
      rentalDays_(rentalDays > 0 ? rentalDays : 1), // Đảm bảo số ngày thuê tối thiểu là 1
      durationEnough_(durationEnough) {}

bool RentalFeedback::setRentalDays(int rentalDays) {
    if (rentalDays <= 0) {
        return false; // Từ chối giá trị không hợp lệ (Đóng gói)
    }
    rentalDays_ = rentalDays;
    return true;
}

void RentalFeedback::setDurationEnough(bool durationEnough) {
    durationEnough_ = durationEnough;
}

// ============================================================================
// PHẦN 5: LỚP CON 1 — ComicPurchaseFeedback (Mua truyện tranh)
// ============================================================================
ComicPurchaseFeedback::ComicPurchaseFeedback(const FeedbackInfo& info, int printQuality,
                                             int packaging, int story, bool isCollectorEdition)
    : Feedback(info),
      printQuality_(clampRating(printQuality)),
      packaging_(clampRating(packaging)),
      story_(clampRating(story)),
      isCollectorEdition_(isCollectorEdition) {}

string ComicPurchaseFeedback::getType() const {
    return isCollectorEdition_ ? "Comic Purchase (Collector)" : "Comic Purchase Feedback";
}

double ComicPurchaseFeedback::calculateScore() const {
    double score = 0.0;
    if (isCollectorEdition_) {
        // Bản sưu tầm: ưu tiên chất lượng in (35%) và đóng gói chống cong góc (35%)
        score = 0.35 * printQuality_ + 0.35 * packaging_ + 0.20 * story_ + 0.10 * getRating();
    } else {
        // Bản thường: ưu tiên nội dung cốt truyện (40%)
        score = 0.25 * printQuality_ + 0.20 * packaging_ + 0.40 * story_ + 0.15 * getRating();
    }
    return clampScore(score);
}

SeverityLevel ComicPurchaseFeedback::evaluateSeverity() const {
    if (isCollectorEdition_ && (printQuality_ <= 2 || packaging_ <= 2)) {
        return SeverityLevel::High; // Bản sưu tầm lỗi in/đóng gói -> cần ưu tiên xử lý cao
    }
    if (printQuality_ <= 1) return SeverityLevel::High;
    if (printQuality_ <= 2 || packaging_ <= 2 || getRating() <= 2) return SeverityLevel::Low;
    return SeverityLevel::Normal;
}

string ComicPurchaseFeedback::generateActionPlan() const {
    if (printQuality_ <= 2) return "Lien he doi ban in loi va kiem tra lo truyen hien tai.";
    if (packaging_ <= 2)    return "Nang cap dong goi chong soc va gui voucher xin loi.";
    if (getRating() <= 2)   return "Cham soc khach hang de tim hieu ly do chua hai long.";
    return "Khong can xu ly.";
}

void ComicPurchaseFeedback::displayDetails() const {
    cout << "Chi tiet Mua truyen: In=" << printQuality_ << "/5, Dong goi=" << packaging_
         << "/5, Noi dung=" << story_ << "/5 | Phien ban: "
         << (isCollectorEdition_ ? "Suu tam" : "Thuong") << "\n";
}

string ComicPurchaseFeedback::serializeDetails() const {
    return to_string(printQuality_) + "|" +
           to_string(packaging_) + "|" +
           to_string(story_) + "|" +
           (isCollectorEdition_ ? "1" : "0");
}

// ============================================================================
// PHẦN 6: LỚP CON 2 — ComicRentalFeedback (Thuê truyện tranh)
// ============================================================================
ComicRentalFeedback::ComicRentalFeedback(const FeedbackInfo& info, int rentalDays,
                                         bool durationEnough, int bookCondition,
                                         bool reportedDamage, const string& damageNote)
    : RentalFeedback(info, rentalDays, durationEnough),
      bookCondition_(clampRating(bookCondition)),
      reportedDamage_(reportedDamage),
      damageNote_(reportedDamage && damageNote.empty() ? "Chua mo ta chi tiet" : damageNote) {}

double ComicRentalFeedback::calculateScore() const {
    double durationScore = isDurationEnough() ? 5.0 : 2.5;
    double score = 0.45 * bookCondition_ + 0.35 * getRating() + 0.20 * durationScore;
    if (reportedDamage_) {
        score -= 0.75; // Trừ điểm nếu sách bị phát hiện rách/hư hỏng
    }
    return clampScore(score);
}

SeverityLevel ComicRentalFeedback::evaluateSeverity() const {
    if (reportedDamage_ && bookCondition_ <= 1) return SeverityLevel::Critical; // Hỏng nặng
    if (reportedDamage_) return SeverityLevel::High;
    if (bookCondition_ <= 2 || getRating() <= 2) return SeverityLevel::Low;
    return SeverityLevel::Normal;
}

string ComicRentalFeedback::generateActionPlan() const {
    if (reportedDamage_) {
        return "Rut cuon truyen khoi ke thue de sua chua/dan gay (" + damageNote_ + ").";
    }
    if (bookCondition_ <= 2) return "Kiem tra do cu cua sach thue va chuan bi cuon thay the.";
    if (getRating() <= 2)    return "Xem xet lai thoi han cho thue hoac chat luong ke sach.";
    return "Khong can xu ly.";
}

void ComicRentalFeedback::displayDetails() const {
    cout << "Chi tiet Thue truyen: Tinh trang=" << bookCondition_ << "/5"
         << ", Thoi gian=" << getRentalDays() << " ngay ("
         << (isDurationEnough() ? "Du doc" : "Hoi ngan") << ")"
         << ", Bao hong=" << (reportedDamage_ ? "Co" : "Khong") << "\n";
    if (reportedDamage_) {
        cout << "Ghi chu hong hoc: " << damageNote_ << "\n";
    }
}

string ComicRentalFeedback::serializeDetails() const {
    return to_string(getRentalDays()) + "|" +
           (isDurationEnough() ? "1" : "0") + "|" +
           to_string(bookCondition_) + "|" +
           (reportedDamage_ ? "1" : "0") + "|" +
           escapeField(damageNote_);
}

// ============================================================================
// PHẦN 7: LỚP CON 3 — BoardGameRentalFeedback (CHỈ Thuê Board Game)
// ============================================================================
BoardGameRentalFeedback::BoardGameRentalFeedback(const FeedbackInfo& info, int rentalDays,
                                                 bool durationEnough, int completeness,
                                                 int rulebookClarity, const string& missingPieces)
    : RentalFeedback(info, rentalDays, durationEnough),
      completeness_(clampRating(completeness)),
      rulebookClarity_(clampRating(rulebookClarity)),
      missingPieces_(missingPieces) {
    // Nếu khách báo thiếu linh kiện thì độ đầy đủ không thể giữ mức 5/5 -> hạ xuống 4
    if (!missingPieces_.empty() && completeness_ == 5) {
        completeness_ = 4;
    }
}

double BoardGameRentalFeedback::calculateScore() const {
    double durationScore = isDurationEnough() ? 5.0 : 2.5;
    double score = 0.45 * completeness_ + 0.25 * rulebookClarity_ +
                   0.15 * durationScore + 0.15 * getRating();
    if (!missingPieces_.empty()) {
        score -= 1.0; // Trừ mạnh 1 điểm nếu hộp game bị thiếu quân cờ/lá bài
    }
    return clampScore(score);
}

SeverityLevel BoardGameRentalFeedback::evaluateSeverity() const {
    if (!missingPieces_.empty()) return SeverityLevel::Critical; // Thiếu quân -> không thể cho thuê tiếp
    if (completeness_ <= 2) return SeverityLevel::High;
    if (rulebookClarity_ <= 2 || getRating() <= 2) return SeverityLevel::Low;
    return SeverityLevel::Normal;
}

string BoardGameRentalFeedback::generateActionPlan() const {
    if (!missingPieces_.empty()) {
        return "Cach ly hop board game va bo sung linh kien thieu: [" + missingPieces_ + "].";
    }
    if (completeness_ <= 2)    return "Kiem ke lai toan bo quan co/la bai trong hop truoc khi cho thue tiep.";
    if (rulebookClarity_ <= 2) return "In them to tom tat luat choi tieng Viet dat vao trong hop.";
    return "Khong can xu ly.";
}

void BoardGameRentalFeedback::displayDetails() const {
    cout << "Chi tiet Thue Board Game: Day du=" << completeness_ << "/5"
         << ", Luat choi=" << rulebookClarity_ << "/5"
         << ", Thoi gian=" << getRentalDays() << " ngay ("
         << (isDurationEnough() ? "Du choi" : "Hoi ngan") << ")\n";
    if (!missingPieces_.empty()) {
        cout << "Linh kien bi thieu: " << missingPieces_ << "\n";
    }
}

string BoardGameRentalFeedback::serializeDetails() const {
    return to_string(getRentalDays()) + "|" +
           (isDurationEnough() ? "1" : "0") + "|" +
           to_string(completeness_) + "|" +
           to_string(rulebookClarity_) + "|" +
           escapeField(missingPieces_);
}

// ============================================================================
// PHẦN 8: LỚP CON 4 — BuybackFeedback (Thu mua truyện cũ)
// ============================================================================
BuybackFeedback::BuybackFeedback(const FeedbackInfo& info, const string& itemKind,
                                 int priceFairness, int staffAttitude, bool wouldSellAgain)
    : Feedback(info),
      itemKind_(itemKind.empty() ? "Comic" : itemKind),
      priceFairness_(clampRating(priceFairness)),
      staffAttitude_(clampRating(staffAttitude)),
      wouldSellAgain_(wouldSellAgain) {}

double BuybackFeedback::calculateScore() const {
    // Độ hợp lý của giá thu mua chiếm 50% trọng số
    double score = 0.50 * priceFairness_ + 0.30 * staffAttitude_ + 0.20 * getRating();
    return clampScore(score);
}

SeverityLevel BuybackFeedback::evaluateSeverity() const {
    if (staffAttitude_ <= 2) return SeverityLevel::High;
    if ((priceFairness_ <= 2 && !wouldSellAgain_) || getRating() <= 2) return SeverityLevel::Low;
    return SeverityLevel::Normal;
}

string BuybackFeedback::generateActionPlan() const {
    if (staffAttitude_ <= 2) return "Nhac nho thai do nhan vien quay thu mua va xin loi khach hang.";
    if (priceFairness_ <= 2 && !wouldSellAgain_) return "Ra soat lai bang gia thu mua " + itemKind_ + " cu.";
    return "Khong can xu ly.";
}

void BuybackFeedback::displayDetails() const {
    cout << "Chi tiet Thu mua (" << itemKind_ << "): Gia hop ly=" << priceFairness_
         << "/5, Thai do NV=" << staffAttitude_ << "/5 | Ban lai lan sau: "
         << (wouldSellAgain_ ? "Co" : "Khong") << "\n";
}

string BuybackFeedback::serializeDetails() const {
    return escapeField(itemKind_) + "|" +
           to_string(priceFairness_) + "|" +
           to_string(staffAttitude_) + "|" +
           (wouldSellAgain_ ? "1" : "0");
}

// ============================================================================
// PHẦN 9: LỚP CON 5 — TableSessionFeedback (Chơi tại bàn / Cafe đọc truyện)
// ============================================================================
TableSessionFeedback::TableSessionFeedback(const FeedbackInfo& info, const string& tableCode,
                                           int gameMasterRating, int ambienceRating, int waitTimeMinutes)
    : Feedback(info),
      tableCode_(tableCode.empty() ? "N/A" : tableCode),
      gameMasterRating_(clampRating(gameMasterRating)),
      ambienceRating_(clampRating(ambienceRating)),
      waitTimeMinutes_(waitTimeMinutes >= 0 ? waitTimeMinutes : 0) {}

double TableSessionFeedback::calculateScore() const {
    double score = 0.45 * gameMasterRating_ + 0.35 * ambienceRating_ + 0.20 * getRating();
    if (waitTimeMinutes_ > 15) score -= 0.40; // Chờ quá 15 phút -> trừ 0.4đ
    if (waitTimeMinutes_ > 30) score -= 0.50; // Chờ quá 30 phút -> trừ thêm 0.5đ
    return clampScore(score);
}

SeverityLevel TableSessionFeedback::evaluateSeverity() const {
    if (gameMasterRating_ <= 2 || waitTimeMinutes_ > 30) return SeverityLevel::High;
    if (ambienceRating_ <= 2 || getRating() <= 2) return SeverityLevel::Low;
    return SeverityLevel::Normal;
}

string TableSessionFeedback::generateActionPlan() const {
    if (gameMasterRating_ <= 2) return "Dao tao lai ky nang huong dan cua nhan vien tai ban " + tableCode_ + ".";
    if (waitTimeMinutes_ > 30)  return "Bo sung nhan su gio cao diem de giam thoi gian cho ban.";
    if (ambienceRating_ <= 2)   return "Kiem tra anh sang, dieu hoa va do on tai khu vuc ban " + tableCode_ + ".";
    return "Khong can xu ly.";
}

void TableSessionFeedback::displayDetails() const {
    cout << "Chi tiet Tai ban (" << tableCode_ << "): GameMaster=" << gameMasterRating_
         << "/5, Khong gian=" << ambienceRating_ << "/5, Cho ban=" << waitTimeMinutes_ << " phut\n";
}

string TableSessionFeedback::serializeDetails() const {
    return escapeField(tableCode_) + "|" +
           to_string(gameMasterRating_) + "|" +
           to_string(ambienceRating_) + "|" +
           to_string(waitTimeMinutes_);
}

// ============================================================================
// PHẦN 10: LỚP QUẢN LÝ — FeedbackManager (Đa hình + Lưu/Đọc file)
// ============================================================================
bool FeedbackManager::addFeedback(unique_ptr<Feedback> fb) {
    // Kiểm tra con trỏ rỗng, mã ID rỗng hoặc mã bị trùng
    if (!fb || fb->getId().empty() || findById(fb->getId()) != nullptr) {
        return false;
    }

    // ĐA HÌNH LÚC CHẠY: tự động gọi evaluateSeverity() của đúng lớp con
    if (fb->evaluateSeverity() >= SeverityLevel::High) {
        fb->escalate(); // Sự cố mức High/Critical -> tự gắn cờ xử lý gấp
    } else {
        fb->approve();  // Bình thường -> duyệt công khai
    }

    // Dùng move() để chuyển quyền sở hữu unique_ptr vào trong vector list_
    list_.push_back(move(fb));
    return true;
}

Feedback* FeedbackManager::findById(const string& id) const {
    for (size_t i = 0; i < list_.size(); ++i) {
        if (list_[i]->getId() == id) {
            return list_[i].get(); // Trả về con trỏ thô để xem/tương tác
        }
    }
    return nullptr;
}

bool FeedbackManager::resolveFeedback(const string& id, const string& note) {
    Feedback* fb = findById(id);
    if (fb == nullptr) {
        return false;
    }
    return fb->resolve(note);
}

double FeedbackManager::calculateAverageScore() const {
    if (list_.empty()) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < list_.size(); ++i) {
        sum += list_[i]->calculateScore(); // Gọi đa hình công thức tính điểm của từng lớp con
    }
    return sum / static_cast<double>(list_.size());
}

void FeedbackManager::displayAll() const {
    if (list_.empty()) {
        cout << "Chua co danh gia nao trong he thong.\n";
        return;
    }
    for (size_t i = 0; i < list_.size(); ++i) {
        list_[i]->display();
        cout << "-------------------------------------------------------------\n";
    }
}

void FeedbackManager::displayUrgentIssues() const {
    int count = 0;
    for (size_t i = 0; i < list_.size(); ++i) {
        const Feedback& fb = *list_[i];
        if (fb.getStatus() != FeedbackStatus::Resolved &&
            fb.evaluateSeverity() >= SeverityLevel::High) {
            ++count;
            cout << count << ". #" << fb.getId()
                 << " [" << severityToString(fb.evaluateSeverity()) << "] "
                 << fb.getType() << " - " << fb.getTargetName() << "\n"
                 << "   -> Huong xu ly: " << fb.generateActionPlan() << "\n";
        }
    }
    if (count == 0) {
        cout << "Khong co su co nao can xu ly gap!\n";
    }
}

void FeedbackManager::displaySummaryReport() const {
    int urgentOpen = 0;
    int resolvedCount = 0;
    for (size_t i = 0; i < list_.size(); ++i) {
        if (list_[i]->getStatus() == FeedbackStatus::Resolved) {
            ++resolvedCount;
        } else if (list_[i]->evaluateSeverity() >= SeverityLevel::High) {
            ++urgentOpen;
        }
    }

    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrec = cout.precision();

    cout << "================== BAO CAO TONG QUAN DANH GIA ==================\n";
    cout << "Tong so danh gia      : " << list_.size() << "\n";
    cout << "Su co can xu ly gap   : " << urgentOpen << "\n";
    cout << "Su co da giai quyet   : " << resolvedCount << "\n";
    cout << "Diem trung binh chung : " << fixed << setprecision(2)
         << calculateAverageScore() << "/5.00\n";
    cout << "================================================================\n";

    cout.flags(oldFlags);
    cout.precision(oldPrec);
}

bool FeedbackManager::saveToFile(const string& filePath) const {
    ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }
    for (size_t i = 0; i < list_.size(); ++i) {
        out << list_[i]->serialize() << "\n";
    }
    return true;
}

int FeedbackManager::loadFromFile(const string& filePath) {
    ifstream in(filePath);
    if (!in.is_open()) {
        return -1; // Báo lỗi không mở được file
    }

    int loadedCount = 0;
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.empty()) continue;

        vector<string> f = splitEscaped(line);
        if (f.size() < 10) continue; // Dòng bị thiếu cột -> bỏ qua

        bool ok1 = false, ok2 = false;
        int rating = parseIntSafe(f[4], ok1);
        int statusCode = parseIntSafe(f[6], ok2);
        if (!ok1 || !ok2 || statusCode < 0 || statusCode > 3) continue;

        FeedbackInfo info{f[1], f[2], f[3], rating, f[5]};
        FeedbackStatus status = static_cast<FeedbackStatus>(statusCode);
        const string& storeReply = f[7];
        const string& resNote = f[8];
        const string& tag = f[0];

        // Tạo lại đúng đối tượng lớp con dựa vào nhãn tag (Đa hình khi đọc file)
        unique_ptr<Feedback> fb;
        if (tag == "COMIC_PURCHASE" && f.size() == 13) {
            bool a = false, b = false, c = false, d = false;
            int p = parseIntSafe(f[9], a);
            int pk = parseIntSafe(f[10], b);
            int st = parseIntSafe(f[11], c);
            bool col = parseBoolSafe(f[12], d);
            if (a && b && c && d) {
                fb.reset(new ComicPurchaseFeedback(info, p, pk, st, col));
            }
        } else if (tag == "COMIC_RENTAL" && f.size() == 14) {
            bool a = false, b = false, c = false, d = false;
            int days = parseIntSafe(f[9], a);
            bool en = parseBoolSafe(f[10], b);
            int cond = parseIntSafe(f[11], c);
            bool dmg = parseBoolSafe(f[12], d);
            if (a && b && c && d) {
                fb.reset(new ComicRentalFeedback(info, days, en, cond, dmg, f[13]));
            }
        } else if (tag == "BG_RENTAL" && f.size() == 14) {
            bool a = false, b = false, c = false, d = false;
            int days = parseIntSafe(f[9], a);
            bool en = parseBoolSafe(f[10], b);
            int comp = parseIntSafe(f[11], c);
            int rule = parseIntSafe(f[12], d);
            if (a && b && c && d) {
                fb.reset(new BoardGameRentalFeedback(info, days, en, comp, rule, f[13]));
            }
        } else if (tag == "BUYBACK" && f.size() == 13) {
            bool a = false, b = false, c = false;
            int price = parseIntSafe(f[10], a);
            int staff = parseIntSafe(f[11], b);
            bool again = parseBoolSafe(f[12], c);
            if (a && b && c) {
                fb.reset(new BuybackFeedback(info, f[9], price, staff, again));
            }
        } else if (tag == "TABLE_SESSION" && f.size() == 13) {
            bool a = false, b = false, c = false;
            int gm = parseIntSafe(f[10], a);
            int amb = parseIntSafe(f[11], b);
            int wait = parseIntSafe(f[12], c);
            if (a && b && c) {
                fb.reset(new TableSessionFeedback(info, f[9], gm, amb, wait));
            }
        }

        // Nếu tạo thành công và không trùng ID thì khôi phục trạng thái rồi thêm vào danh sách
        if (fb && findById(fb->getId()) == nullptr) {
            fb->restoreState(status, storeReply, resNote);
            list_.push_back(move(fb));
            ++loadedCount;
        }
    }
    return loadedCount;
}
