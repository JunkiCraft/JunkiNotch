# JunkiNotch

JunkiNotch là mod Windhawk dành cho Windows 11 x64, giúp điều khiển nhạc, xem lời đồng bộ, quản lý công việc và các tiện ích từ cạnh trên màn hình.

## Cài đặt bản phát triển

1. Cài Windhawk.
2. Mở trình chỉnh sửa mod, tạo mod mới và thay mã mẫu bằng [junkinotch.wh.cpp](../junkinotch.wh.cpp).
3. Biên dịch và bật mod. Nếu đã có bản JunkiNotch, sao lưu mã nguồn và cấu hình trước khi cập nhật. Không chạy hai mod notch cùng lúc.
4. Nhấn **Ctrl + Alt + S** hoặc nút bánh răng trên dock để mở Settings.

## Cài đặt

- **Chung:** ngôn ngữ, phím tắt, kích thước, trạng thái nghỉ, linh vật, đồng hồ, chuông nhắc, ẩn khi toàn màn hình.
- **Màn hình:** chọn màn hình hiển thị, vòng trạng thái, định dạng giờ và linh vật.
- **Giao diện:** Classic/Floating, Glass, sắc độ kính, **Theme bổ sung** (Matte Solid, Frosted Acrylic và Clear Liquid Glass); Clear có tùy chọn **Khúc xạ thật (GPU cục bộ)** mặc định tắt, rê chuột hoặc bấm để mở, chuyển động và chế độ giảm chuyển động.
- **Các trang:** kéo để sắp xếp lại và bật/tắt các trang.
- **Nhạc và lời:** điều khiển nhạc, ảnh bìa, sóng nhạc, lời thu gọn, độ lệch, karaoke và **Lyrics Source**.
- **Thông báo, HUD:** xem trước, Today, lịch sử và các chỉ báo hệ thống.
- **Tiện ích:** Widgets, Hỏi JunkiNotch, Việc cần làm, Pomodoro, Nước và Kệ tệp.

## Nhạc và lời

Phát nhạc trong ứng dụng hỗ trợ phiên đa phương tiện Windows (SMTC). Bấm ảnh bìa để đổi nguồn phát nếu có nhiều nguồn hợp lệ. Nút Next đổi bài trong nguồn hiện tại. Rê chuột lên thanh tua và loa để điều chỉnh. Bấm icon lời nhạc để mở panel. Bật **Lyrics Source > Tự động** và chọn các nguồn cần dùng. Lời cục bộ được ưu tiên. Xem [nguồn lyrics](lyrics-providers.md) để biết định dạng, quyền riêng tư và giới hạn.

## Tích hợp tùy chọn

- Gemini: nhập API key tại Hỏi JunkiNotch; yêu cầu được gửi đến Google Gemini.
- Google Calendar: thêm địa chỉ iCal riêng tại Việc cần làm. Mod chỉ đọc lịch, không chỉnh sửa lịch Google.
- Thời tiết: chọn vị trí tại Tiện ích > Thời tiết > Vị trí thời tiết; dữ liệu từ Open-Meteo.
- Thông báo ứng dụng Windows cần Bridge riêng. Nhắc việc nội bộ hoạt động không cần Bridge.

Xem [README tiếng Anh](../README.md) để biết cách biên dịch Bridge, quyền riêng tư và cách xử lý lỗi. Bản phát triển cục bộ không đồng nghĩa với việc bản gửi Windhawk đã được công bố.

### Khúc xạ thật và quyền riêng tư

Chỉ dành cho Clear Liquid Glass. Khi bật, GPU nhận khung hình màn hình đang chọn tạm thời và chỉ đọc vùng Island cùng biên quang học để dựng kính. Không lưu hoặc gửi hình ảnh. Clear Glass có lựa chọn GPU rời hoặc CPU; tự dùng CPU nếu không xác minh được GPU rời. Adapter điều khiển màn hình vẫn đảm nhiệm việc lấy ảnh nền khi bật khúc xạ thật. Bật **Stream** trong Extra themes để tạm dừng lấy ảnh màn hình và cho phép Island xuất hiện khi chia sẻ toàn màn hình; chia sẻ riêng cửa sổ ứng dụng có thể không bao gồm Island. Nội dung được Windows bảo vệ vẫn bị che; mod không tìm cách khôi phục chúng. Island được loại khỏi ảnh chụp/ghi hình khi hoạt động. Nếu không xác minh được loại trừ hoặc capture lỗi, mod quay về kính Windows; tắt capture khi khóa máy, ẩn toàn màn hình hoặc chụp màn hình. Tắt tùy chọn để Island hiện lại trong OBS/ảnh chụp; theme khác không thay đổi.


Clear Liquid Glass dùng shader gốc [WacIsland](wac-shader-port.md) trên GPU rời khi chọn kiểu Pill, độ đục Island 100% và bật Khúc xạ thật. Chế độ Stream, CPU và hình dạng notch khác vẫn dùng đường dựng tương thích. Giấy phép MIT của WacIsland và liquid-rust có trong [licenses](licenses) và mã nguồn mod.
