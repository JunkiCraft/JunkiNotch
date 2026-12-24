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

Clear Liquid Glass mặc định hiển thị khi chia sẻ toàn màn hình, với lớp kính trong và viền phản sáng theo hình học. Kiểu Pill dùng thấu kính phóng đại tuyến tính native của Windows khi được hỗ trợ; mod không đọc điểm ảnh màn hình hoặc tự chuyển sang kính mờ. Thấu kính giữ nguyên nguồn khi bung hoặc thu, chỉ cập nhật vùng hiển thị. Viền phản sáng dùng độ phân giải pixel vật lý. Chuyển động Pill Clear dùng thông số lò xo gốc của WacIsland. Đây vẫn là phóng đại tuyến tính, không phải khúc xạ cong theo shader gốc. Chia sẻ riêng một cửa sổ có thể không bao gồm Island. Tùy chọn Khúc xạ thật nâng cao mặc định tắt; khi chủ động bật, hình ảnh được xử lý cục bộ và Island bị loại khỏi capture. Trong mục **Dựng hình nâng cao**, Auto tự chọn GPU nối màn hình và xử lý vùng ảnh trực tiếp trên cùng GPU. Bạn vẫn có thể chọn dGPU hoặc CPU. Auto được khuyên dùng cho máy có nhiều GPU. Nếu Windows từ chối cung cấp ảnh, mod dùng kính trong dự phòng với cùng sắc độ. Các theme khác không đổi.

Clear Liquid Glass sử dụng [shader WacIsland](wac-shader-port.md) nguyên bản ở chế độ khúc xạ thật nâng cao; mặc định dùng lớp kính trong cho capture.

### Tài nguyên (Resources)

Mở **Tài nguyên** từ Trung tâm điều khiển hoặc mục Hiệu năng trong danh sách điều hướng cũ. Khi thu gọn, chọn Tài nguyên bằng điều hướng hoạt động. Trong Cài đặt → Tiện ích → Tài nguyên có sáu kiểu thu gọn và ba kiểu mở rộng giống WacIsland. Kiểu Cũ giữ các thông tin pin, mạng và ổ đĩa trước đây.

CPU, GPU và RAM được đo bằng bộ đếm Windows; ma trận gom các luồng xử lý thành tối đa 10 cột. GPU hiển thị mức sử dụng engine bận nhất của adapter được tự động chọn (dung lượng chuyên dụng cao nhất) và VRAM chuyên dụng khi có dữ liệu. Dấu gạch ngang nghĩa là chưa có dữ liệu, khác với 0%. Thống kê chỉ xử lý trên máy, không gửi đi. GPU dùng để dựng kính và GPU được đo là hai thiết lập độc lập.

Giao diện Tài nguyên tham khảo WacIsland (MIT, Ryenryen), commit 1cd5c82.
