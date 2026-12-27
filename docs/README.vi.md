# JunkiNotch

Điều khiển nhạc, xem lời bài hát và kiểm tra lịch trong ngày ngay ở cạnh trên màn hình. JunkiCraft phát triển JunkiNotch dưới dạng mod cho [Windhawk](https://windhawk.net/).

**Windows 11 x64** · **Bản thử nghiệm Pro.314** · [English](../README.md)

[![Trình phát nhạc và lời đồng bộ trên nền Liquid Glass](media/cover.jpg)](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/docs/media/JunkiNotch.mp4)

[Xem video 36 giây](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/docs/media/JunkiNotch.mp4) · [Video dọc tiếng Việt](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/docs/media/JunkiNotch-vertical-vi.mp4) · [Phụ đề tiếng Việt](media/JunkiNotch.vi.srt) · [Ảnh của cả 10 trang](media/README.md)

Video dùng dữ liệu mẫu và shader GPU Liquid Glass của Pro.314. Để xem phụ đề, tải tệp SRT về cùng thư mục với video rồi chọn phụ đề tiếng Việt trong trình phát.

## Cài bản phát triển

1. Cài [Windhawk](https://windhawk.net/) trên Windows 11 x64.
2. Nếu đã có bản cũ, sao lưu mã nguồn và cài đặt. Tắt các bản trùng để tránh hiện hai thanh.
3. Tạo mod trong trình soạn thảo Windhawk. Thay toàn bộ mã mẫu bằng [mã nguồn JunkiNotch](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/junkinotch.wh.cpp).
4. Biên dịch và bật mod. Bản này chạy trong Windows Explorer.
5. Nhấn **Ctrl + Alt + S** hoặc chọn bánh răng trong thanh điều hướng để mở cài đặt.

Bản gửi [danh mục Windhawk](https://github.com/ramensoftware/windhawk-mods/pull/9020) có quy trình riêng.

## Dùng thử

Rê chuột lên thanh để mở. Đưa chuột xuống dãy chấm để chọn trang hoặc dùng mũi tên hai bên. Trong **Các trang**, kéo để sắp xếp và tắt những trang ít dùng.

| Nhạc | Lịch |
| --- | --- |
| ![Điều khiển nhạc](media/music.jpg) | ![Lịch tháng và công việc](media/calendar.jpg) |
| Bấm ảnh bìa để đổi nguồn phát. Nút kế tiếp chuyển bài trong cùng nguồn. | Chọn ngày rồi bấm **+** để tạo sự kiện cục bộ. Lịch iCal chỉ cho đọc. |

| Pomodoro | Tài nguyên |
| --- | --- |
| ![Hẹn giờ tập trung](media/pomodoro.jpg) | ![Mức sử dụng CPU, GPU và RAM](media/resources.jpg) |
| Chọn phiên tập trung hoặc nghỉ rồi bấm bắt đầu. | Chọn kiểu hiển thị thu gọn và GPU cần theo dõi. |

- **Nước** ghi lượng nước uống và nhắc theo mục tiêu ngày.
- **Kệ tệp** giữ tham chiếu đến tệp để bạn kéo sang ứng dụng khác.
- **Việc cần làm** lưu công việc và lời nhắc. **Hôm nay** tổng hợp thông báo, lịch tuần và việc dang dở.
- **AI Agents** hiển thị trạng thái ứng dụng được hỗ trợ. **Thời tiết** hiển thị điều kiện tại địa điểm đã chọn.

## Chỉnh Liquid Glass

Chọn màn hình trong **Màn hình**. Mở **Giao diện**, chọn **Liquid Glass** và điều chỉnh sắc độ nền cùng ánh viền. Bật **Khúc xạ thật nâng cao** nếu muốn lấy mẫu nền như video. Tùy chọn này xử lý hình ảnh trong bộ nhớ trên máy và ẩn thanh khi ghi hình. Windows vẫn che nội dung được bảo vệ.

## Nguồn dữ liệu và quyền riêng tư

- **Nhạc và lời** ưu tiên tệp cục bộ. Tra lời trực tuyến gửi thông tin bài hát đến nguồn đã chọn. Tính năng này mặc định tắt. [Chi tiết nguồn lời](lyrics-providers.md)
- **Nghe tiếp (Beta)** mặc định tắt. Khả năng đọc hàng đợi tùy trình phát. BitChord cần [cầu nối riêng](../BitChord/README.md).
- Thông báo ứng dụng cần [Bridge](../Bridge) và quyền Windows. Lời nhắc trong mod hoạt động độc lập. Kiểm tra nội dung xem trước và lịch sử clipboard trước khi chia sẻ màn hình.
- Tra thời tiết có thể gửi địa điểm cho nhà cung cấp. Chế độ tự động theo IP dùng ipwho.is. Hỏi JunkiNotch gửi yêu cầu tới Gemini. Giữ kín khóa API và liên kết lịch riêng.

Xem [cách cài Bridge, xử lý lỗi và ghi công](guide.md) và [giấy phép](licenses).
