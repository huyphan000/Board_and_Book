// ============================================================================
// HEADER GUARD: Ngăn lỗi biên dịch "redefinition" nếu file được #include nhiều lần
// ============================================================================
#ifndef FEEDBACK1_H
#define FEEDBACK1_H

#include <iostream>  // Cung cấp std::cout, std::cin để in/nhập dữ liệu
#include <memory>    // Cung cấp con trỏ thông minh std::unique_ptr (tự giải phóng bộ nhớ)
#include <string>    // Cung cấp kiểu chuỗi ký tự std::string
#include <vector>    // Cung cấp mảng động std::vector

using namespace std;

// ============================================================================
// ENUM CLASS: Trạng thái xử lý của một bài đánh giá
// Dùng 'enum class' để an toàn kiểu dữ liệu và tránh trùng tên hằng số.
// ============================================================================
enum class FeedbackStatus {
    Pending = 0,    // Chờ duyệt (mặc định khi vừa tạo)
    Approved = 1,   // Đã duyệt công khai (không có sự cố nghiêm trọng)
    Escalated = 2,  // Cảnh báo cần xử lý gấp (khi mức nghiêm trọng >= High)
    Resolved = 3    // Đã giải quyết xong sự cố (kèm ghi chú xử lý)
};

// Mức độ nghiêm trọng của sự cố phát sinh từ bài đánh giá
enum class SeverityLevel {
    Normal = 0,     // Bình thường, không có vấn đề
    Low = 1,        // Mức thấp, cần theo dõi cải thiện
    High = 2,       // Mức cao, cần nhân viên liên hệ xử lý sớm
    Critical = 3    // Nghiêm trọng (sách rách nặng, thiếu quân board game...) -> xử lý ngay
};

// Các hàm tiện ích chuyển giá trị enum sang chuỗi chữ để hiển thị đẹp ra màn hình
string statusToString(FeedbackStatus status);//chuyển đổi trạng thái FeedbackStatus sang chuỗi
string severityToString(SeverityLevel level);//chuyển đổi mức độ nghiêm trọng SeverityLevel sang chuỗi

// ============================================================================
// STRUCT: FeedbackInfo (Parameter Object)
// Tác dụng: Gom 5 thông tin chung của mọi đánh giá vào 1 gói duy nhất để hàm
// khởi tạo (constructor) của các lớp con ngắn gọn, dễ đọc, tránh truyền quá nhiều tham số.
// ============================================================================
struct FeedbackInfo {
    string id;            // Mã định danh duy nhất của đánh giá (VD: "FB01")
    string reviewerName;  // Tên khách hàng viết đánh giá (VD: "Nguyen Minh An")
    string targetName;    // Tên cuốn truyện / bộ board game / chi nhánh được đánh giá
    int rating;           // Số sao tổng quan khách chấm (1..5)
    string comment;       // Nội dung bình luận (có thể để rỗng)
};

// ============================================================================
// LỚP CHA TRỪU TƯỢNG (ABSTRACT BASE CLASS): Feedback
// Đủ 4 tính chất OOP:
//  1. ĐÓNG GÓI (Encapsulation): Toàn bộ biến dữ liệu đặt ở `private`, chỉ sửa qua hàm kiểm soát.
//  2. TRỪU TƯỢNG (Abstraction): Có các hàm thuần ảo (`= 0`), không tạo trực tiếp Feedback được.
//  3. KẾ THỪA (Inheritance): RentalFeedback và 5 lớp con kế thừa phần chung từ lớp này.
//  4. ĐA HÌNH (Polymorphism): FeedbackManager lưu unique_ptr<Feedback> và gọi hàm ảo ở runtime.
// ============================================================================
class Feedback {
private:
    // ------------------------------------------------------------------------
    // PHẠM VI PRIVATE (ƯU TIÊN SỐ 1 TRONG DỰ ÁN THỰC TẾ!)
    // Toàn bộ dữ liệu cốt lõi đặt ở `private` (KHÔNG đặt `protected`) để kể cả
    // lớp con cũng không thể gán bừa làm hỏng dữ liệu (VD: gán rating_ = 99
    // hay tự ý đổi status_ bỏ qua quy trình). Lớp con muốn đọc thì gọi getter!
    // ------------------------------------------------------------------------
    string id_;              // Mã bài đánh giá
    string reviewerName_;    // Tên người đánh giá
    string targetName_;      // Tên sản phẩm / chi nhánh được đánh giá
    int rating_;             // Số sao tổng quan (được ép an toàn trong [1..5])
    string comment_;         // Nội dung bình luận của khách
    FeedbackStatus status_;  // Trạng thái xử lý (mặc định: Pending)
    string storeReply_;      // Phản hồi từ phía cửa hàng (rỗng nếu chưa trả lời)
    string resolutionNote_;  // Ghi chú kết quả xử lý sự cố (rỗng nếu chưa resolve)

protected:
    // ------------------------------------------------------------------------
    // PHẠM VI PROTECTED (CHỈ DÙNG Ở LỚP CHA CHO ĐÚNG 2 TRƯỜNG HỢP):
    //  (1) Hàm tiện ích dùng chung (clampRating, clampScore) mà các lớp con
    //      cần gọi lại, nhưng bên ngoài (main/Manager) không cần gọi trực tiếp.
    //  (2) Các hàm thuần ảo phụ trợ (displayDetails, getTag, serializeDetails)
    //      để hàm display() và serialize() của lớp cha gọi theo Template Method.
    // ------------------------------------------------------------------------
    // Từ khóa `static`: hàm thuộc về cả lớp, không cần đối tượng (this) vẫn gọi được.
    static int clampRating(int value);       // Ép điểm nguyên luôn nằm trong [1, 5]
    static double clampScore(double score);  // Ép điểm thực tính toán nằm trong [1.0, 5.0]

    // 3 hàm thuần ảo nội bộ (chỉ lớp cha gọi bên trong display() và serialize())
    virtual void displayDetails() const = 0;     // In phần tiêu chí riêng của từng loại feedback
    virtual string getTag() const = 0;           // Nhãn định danh khi lưu file (VD: "COMIC_RENTAL")
    virtual string serializeDetails() const = 0; // Đóng gói các biến riêng thành chuỗi ngăn cách '|'

public:
    // `explicit`: chặn ép kiểu ngầm định (VD cấm `Feedback f = info;`), chỉ cho khởi tạo rõ ràng
    explicit Feedback(const FeedbackInfo& info);

    // Destructor ảo (BẮT BUỘC ở lớp cha đa hình): đảm bảo khi xóa con trỏ lớp cha
    // unique_ptr<Feedback>, hàm hủy của lớp con chạy trước để tránh rò rỉ bộ nhớ!
    virtual ~Feedback() {}

    // Các hàm Getter chỉ đọc (`const` ở cuối cam kết không thay đổi dữ liệu đối tượng)
    string getId() const { return id_; }
    string getReviewerName() const { return reviewerName_; }
    string getTargetName() const { return targetName_; }
    int getRating() const { return rating_; }
    string getComment() const { return comment_; }
    FeedbackStatus getStatus() const { return status_; }
    string getStoreReply() const { return storeReply_; }
    string getResolutionNote() const { return resolutionNote_; }

    // Các hàm thay đổi trạng thái có kiểm soát (thay vì mở status_ ra ngoài)
    void approve();                                 // Duyệt công khai (Pending -> Approved)
    void escalate();                                // Gắn cờ xử lý gấp (-> Escalated)
    void replyByStore(const string& reply);         // Cửa hàng phản hồi (bỏ qua nếu chuỗi rỗng)
    bool resolve(const string& note);               // Đóng sự cố (-> Resolved, cần ghi chú không rỗng)
    void restoreState(FeedbackStatus status,        // Phục hồi trạng thái khi đọc từ file
                      const string& reply,
                      const string& note);

    // 4 hàm thuần ảo chính (Đa hình lúc chạy — mỗi lớp con có công thức nghiệp vụ riêng)
    virtual string getType() const = 0;             // Tên loại đánh giá tiếng Anh
    virtual double calculateScore() const = 0;      // Tính điểm tổng hợp theo trọng số riêng (1..5)
    virtual SeverityLevel evaluateSeverity() const = 0; // Tự đánh giá mức độ nghiêm trọng của sự cố
    virtual string generateActionPlan() const = 0;  // Gợi ý hành động xử lý cụ thể cho nhân viên

    // Template Method Pattern (KHÔNG virtual): cố định khung hiển thị & lưu file chung,
    // bên trong tự động gọi các hàm ảo displayDetails(), getTag(), serializeDetails()
    void display() const;
    string serialize() const;
};

// ============================================================================
// LỚP TRUNG GIAN CẤP 2: RentalFeedback (Kế thừa từ Feedback)
// Vai trò: Gom thuộc tính chung của 2 nghiệp vụ THUÊ (Thuê truyện & Thuê board game)
// để tránh lặp lại code (nguyên tắc DRY).
// ============================================================================
class RentalFeedback : public Feedback {
private:
    // Đặt ở `private` (thay vì `protected`) để bảo vệ rentalDays_ luôn >= 1 thông qua setRentalDays()!
    // Lớp con (ComicRentalFeedback, BoardGameRentalFeedback) đọc qua getRentalDays() / isDurationEnough().
    int rentalDays_;        // Số ngày thuê (bắt buộc >= 1)
    bool durationEnough_;   // Thời hạn thuê có đủ để đọc/chơi hết không?

public:
    RentalFeedback(const FeedbackInfo& info, int rentalDays, bool durationEnough);
    int getRentalDays() const { return rentalDays_; }
    bool isDurationEnough() const { return durationEnough_; }
    bool setRentalDays(int rentalDays);          // Setter có kiểm tra: từ chối nếu <= 0
    void setDurationEnough(bool durationEnough); // Cập nhật đánh giá thời lượng thuê
};

// ============================================================================
// 5 LỚP CON CỤ THỂ (Đúng nghiệp vụ cửa hàng: Mua/Thuê truyện & CHỈ Thuê Board Game)
// Lưu ý thực tế dự án:
//  - Ở các lớp con cuối cùng (lớp lá - không ai kế thừa tiếp), ngay cả 3 hàm override
//    nội bộ `displayDetails()`, `getTag()`, `serializeDetails()` cũng đặt ở `private:`
//    (chuẩn NVI - Non-Virtual Interface). Lớp cha Feedback::display() / serialize() vẫn
//    gọi được bình thường qua cơ chế đa hình, còn bên ngoài không gọi nhầm trực tiếp được!
// ============================================================================

// ----------------------------------------------------------------------------
// LỚP CON 1: Đánh giá sau khi MUA truyện tranh
// ----------------------------------------------------------------------------
class ComicPurchaseFeedback : public Feedback {
private:
    int printQuality_;        // Điểm chất lượng giấy & mực in (1..5)
    int packaging_;           // Điểm đóng gói chống móp góc/cong gáy (1..5)
    int story_;               // Điểm độ hay của cốt truyện (1..5)
    bool isCollectorEdition_; // Có phải bản đặc biệt/sưu tầm không?

    // 3 hàm override nội bộ đặt ở private (chuẩn đóng gói tối đa cho lớp lá)
    void displayDetails() const override;
    string getTag() const override { return "COMIC_PURCHASE"; }
    string serializeDetails() const override;

public:
    ComicPurchaseFeedback(const FeedbackInfo& info, int printQuality,
                          int packaging, int story, bool isCollectorEdition);

    string getType() const override;                 // "Collector Comic Purchase" hoặc "Comic Purchase Feedback"
    double calculateScore() const override;          // Bản sưu tầm ưu tiên in+đóng gói; bản thường ưu tiên cốt truyện
    SeverityLevel evaluateSeverity() const override; // Bản sưu tầm lỗi in/đóng gói <= 2 -> mức High
    string generateActionPlan() const override;      // Gợi ý đổi trả bản lỗi hoặc tặng voucher xin lỗi
};

// ----------------------------------------------------------------------------
// LỚP CON 2: Đánh giá sau khi THUÊ truyện tranh (Kế thừa từ RentalFeedback)
// ----------------------------------------------------------------------------
class ComicRentalFeedback : public RentalFeedback {
private:
    int bookCondition_;   // Điểm độ mới/sạch của sách khi nhận thuê (1..5)
    bool reportedDamage_; // Khách có báo sách bị rách trang / bung gáy không?
    string damageNote_;   // Mô tả chi tiết chỗ hư hỏng

    void displayDetails() const override;
    string getTag() const override { return "COMIC_RENTAL"; }
    string serializeDetails() const override;

public:
    ComicRentalFeedback(const FeedbackInfo& info, int rentalDays, bool durationEnough,
                        int bookCondition, bool reportedDamage, const string& damageNote = "");

    string getType() const override { return "Comic Rental Feedback"; }
    double calculateScore() const override;          // Ưu tiên độ mới sách, trừ điểm nếu có hư hỏng
    SeverityLevel evaluateSeverity() const override; // Báo hỏng + sách nát (<=1) -> Critical
    string generateActionPlan() const override;      // Gợi ý rút sách khỏi kệ thuê để sửa chữa/thay mới
};

// ----------------------------------------------------------------------------
// LỚP CON 3: Đánh giá sau khi THUÊ Board Game (Kế thừa từ RentalFeedback)
// (Cửa hàng CHỈ CHO THUÊ Board Game, KHÔNG bán đứt Board Game)
// ----------------------------------------------------------------------------
class BoardGameRentalFeedback : public RentalFeedback {
private:
    int completeness_;      // Điểm độ đầy đủ quân cờ/lá bài/xúc xắc (1..5)
    int rulebookClarity_;   // Điểm độ rõ ràng của tờ hướng dẫn luật chơi (1..5)
    string missingPieces_;  // Ghi chú linh kiện bị thiếu (để rỗng nếu đầy đủ)

    void displayDetails() const override;
    string getTag() const override { return "BG_RENTAL"; }
    string serializeDetails() const override;

public:
    BoardGameRentalFeedback(const FeedbackInfo& info, int rentalDays, bool durationEnough,
                            int completeness, int rulebookClarity, const string& missingPieces = "");

    string getType() const override { return "Board Game Rental Feedback"; }
    double calculateScore() const override;          // Ưu tiên độ đầy đủ linh kiện, trừ 1.0đ nếu thiếu quân
    SeverityLevel evaluateSeverity() const override; // Thiếu linh kiện -> Critical (không thể cho thuê tiếp)
    string generateActionPlan() const override;      // Gợi ý cách ly hộp game và bổ sung đúng quân bị thiếu
};

// ----------------------------------------------------------------------------
// LỚP CON 4: Đánh giá khi BÁN LẠI truyện cũ cho cửa hàng (Buyback)
// ----------------------------------------------------------------------------
class BuybackFeedback : public Feedback {
private:
    string itemKind_;     // Loại hàng bán lại (VD: "Comic Set", "Manga Vol 1-20")
    int priceFairness_;   // Điểm độ hợp lý của giá thu mua (1..5)
    int staffAttitude_;   // Điểm thái độ nhân viên định giá (1..5)
    bool wouldSellAgain_; // Khách có muốn bán lại cho cửa hàng lần sau không?

    void displayDetails() const override;
    string getTag() const override { return "BUYBACK"; }
    string serializeDetails() const override;

public:
    BuybackFeedback(const FeedbackInfo& info, const string& itemKind,
                    int priceFairness, int staffAttitude, bool wouldSellAgain);

    string getType() const override { return "Buyback Feedback (" + itemKind_ + ")"; }
    double calculateScore() const override;          // Độ hợp lý giá chiếm 50%, thái độ 30%, sao gốc 20%
    SeverityLevel evaluateSeverity() const override; // Thái độ nhân viên <= 2 -> mức High
    string generateActionPlan() const override;      // Gợi ý rà soát bảng giá thu mua hoặc đào tạo nhân viên
};

// ----------------------------------------------------------------------------
// LỚP CON 5: Đánh giá trải nghiệm chơi tại bàn / không gian đọc (Table Session)
// ----------------------------------------------------------------------------
class TableSessionFeedback : public Feedback {
private:
    string tableCode_;     // Mã số bàn (VD: "B04")
    int gameMasterRating_; // Điểm nhân viên hướng dẫn luật / hỗ trợ tìm truyện (1..5)
    int ambienceRating_;   // Điểm không gian quán, ánh sáng, điều hòa (1..5)
    int waitTimeMinutes_;  // Thời gian khách phải chờ bàn / chờ thanh toán tính bằng phút (>= 0)

    void displayDetails() const override;
    string getTag() const override { return "TABLE_SESSION"; }
    string serializeDetails() const override;

public:
    TableSessionFeedback(const FeedbackInfo& info, const string& tableCode,
                         int gameMasterRating, int ambienceRating, int waitTimeMinutes);

    string getType() const override { return "Table Session Feedback"; }
    double calculateScore() const override;          // Tự trừ điểm nếu thời gian chờ > 15 hoặc > 30 phút
    SeverityLevel evaluateSeverity() const override; // Nhân viên <= 2 hoặc chờ > 30 phút -> mức High
    string generateActionPlan() const override;      // Gợi ý điều phối thêm nhân sự giờ cao điểm
};

// ============================================================================
// LỚP QUẢN LÝ: FeedbackManager (Quan hệ Hợp thành - Composition HAS-A)
// ============================================================================
class FeedbackManager {
private:
    // Chứa danh sách con trỏ thông minh tới lớp cha Feedback -> lưu chung cả 5 lớp con
    // trong 1 vector duy nhất (Đa hình) và tự động giải phóng bộ nhớ khi hủy.
    vector<unique_ptr<Feedback>> list_;

public:
    bool addFeedback(unique_ptr<Feedback> fb);          // Thêm đánh giá mới (tự kiểm trùng ID & phân loại trạng thái)
    Feedback* findById(const string& id) const;         // Tìm đánh giá theo mã ID (trả nullptr nếu không thấy)
    bool resolveFeedback(const string& id, const string& note); // Đóng sự cố của bài đánh giá theo mã ID

    double calculateAverageScore() const;               // Tính điểm trung bình của toàn bộ danh sách
    void displayAll() const;                            // In tất cả bài đánh giá (gọi đa hình display())
    void displayUrgentIssues() const;                   // Lọc & in danh sách các sự cố đang cần xử lý gấp
    void displaySummaryReport() const;                  // In bảng thống kê tổng quan cửa hàng

    // Lưu và nạp đa hình toàn bộ danh sách đánh giá ra/vào file text
    bool saveToFile(const string& filePath) const;
    int loadFromFile(const string& filePath);
};

#endif
