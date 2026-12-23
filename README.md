# JunkiNotch

Pro.204 đo chiều rộng chữ ngày, giờ và AM/PM theo font thật, thay vùng cắt cố định. Giữ định dạng giờ và sắc độ kính; chữ M không bị mất ở mép đồng hồ.

Pro.203 đồng bộ cột lời với chiều rộng đang hiển thị khi bật/tắt Show Lyrics liên tiếp. Đảo chiều từ vị trí và vận tốc hiện tại, giữ điểm neo trên màn hình, tránh thu gọn do vùng tương tác đổi trong chuyển động và tránh vẽ trùng khung.

Pro.202: thanh tua nhạc và âm lượng dày lên khi hover/giữ, hồi nhẹ khi thả. Giữ nguyên vùng kéo khi đang nhấn; thanh âm lượng chỉ nhận bấm ở phần nhìn thấy. Thanh tua xem trước vị trí khi kéo, gửi lệnh tua khi thả; không tua nhầm nếu đã đổi bài.

Pro.201 giữ vật liệu nền đã chọn khi bấm chuột phải vùng trống. Đổi vật liệu qua Settings hoặc chọn rõ trong menu; chuột phải lời nhạc vẫn mở các thao tác liên quan. Giữ nguyên sắc độ kính và ánh màu bìa nhạc.

Pro.200 gỡ tính năng Prayer cùng giao diện, widget, nhắc nhở và phần xử lý riêng. Giữ nguyên thứ tự và tùy chọn hiển thị của các trang còn lại khi nâng cấp. Bảy trang trên dock, tám tiện ích JunkiNotch, mười tiện ích desktop.

Pro.199 ẩn nút nguồn lời nhạc, Try QQ và Retry trên giao diện phát. Bấm chuột phải vùng lời nhạc để xem liên kết nguồn hoặc thao tác tìm lại. Nguồn độc lập chạy song song, cache trả ngay khi đổi bài. Áp dụng chung cho Windows Media Session, không cần API riêng của trình phát. [Chi tiết](docs/lyrics-providers.md).

Pro.198 gom các nguồn trong Settings → Nhạc và lời → **Lyrics Source**. Thêm Unison (TTML/LRC/plain), hỗ trợ BiniLyrics/lrc.red và Better Lyrics dạng TTML đồng bộ theo dòng, tách công tắc Portato (QQ), Legato (KuGou) và LRCLIB. [Chi tiết](docs/lyrics-providers.md).

Pro.197 thêm Tự động tìm lời trực tuyến: tự thử các nguồn đã bật theo chất lượng, không dừng ở nguồn lỗi. Có nút Tìm lại từ các nguồn. [Chi tiết](docs/lyrics-providers.md).

Pro.196 cho phép chọn thử kết quả QQ có tên bài khớp và một nghệ sĩ trong danh sách hợp tác nhưng không đủ thông tin bản thu. Không tự phát lời chưa xác minh; mở lời nhạc và bấm nút Thử lời QQ nếu muốn.

Pro.195 thêm hai nguồn lyrics dự phòng lrc.red và Megalobiz. Bật từng nguồn trong Cài đặt → Nhạc và lời nhạc. [Chi tiết và kiểm thử](docs/lyrics-providers.md).

Pro.194 mở Bảng tạm trong Shelf, thời tiết trong Widgets và lịch trong trang Việc cần làm. Trong Giới thiệu → Phím tắt, bạn có thể gán phím mở Bảng tạm. Bốn phím tắt cũ cho Control Center, Launcher, Window Switcher và Companion đã được ẩn và không còn giữ tổ hợp phím.

Từ Pro.193, mở cài đặt bằng **Ctrl + Alt + S** hoặc nút bánh răng trên dock. JunkiNotch vẫn đọc cấu hình cũ khi nâng cấp.

Pro.192 kết nối lại nền Glass sau khi thanh hiện trên màn hình, khi đổi màn hình và khi máy thức dậy. Lớp mờ dùng chung đường bo với thanh.

Pro.191 xử lý song song các pixel khi làm mờ chuyển động và gộp các hàng của vùng bấm trước khi gửi cho Windows.

Khi chuyển từ Music có lời sang Pomodoro hoặc Water, JunkiNotch dùng lại phần nội dung có bố cục cố định trong lúc vỏ co giãn. Khi chuyển trang liên tục, JunkiNotch gộp cập nhật rê và nhả chuột vào khung hình kế tiếp để tránh vẽ trùng.

Morph+ giữ vị trí và vận tốc khi đổi hướng giữa chừng. Nội dung chuyển dần từ khung đang thấy, với hiệu ứng mờ nhẹ khi bật Motion blur (mặc định bật). Reduced Motion bỏ qua hiệu ứng.

Animation của island theo tần số quét của màn hình đang hiển thị, kể cả khi chuyển màn hình. Khi nghỉ, island vẫn giảm nhịp cập nhật.

Lớp mờ Glass phủ cả hai góc dưới để chữ phía sau không lọt qua mép cong. Settings và About hiển thị phiên bản do Windhawk cung cấp. Thanh thu gọn giữ nguyên lớp kính. Glass dùng một lớp nền liên tục của Windows và cắt theo đường bo của thanh. Độ mờ của lớp này do Windows điều khiển. Thanh thu gọn và bảng mở rộng vẫn dùng chung sắc độ kính.

Khi bật Glass, thanh thu gọn dùng cùng độ mờ và sắc độ kính với bảng mở rộng. Mắt linh vật vẫn chuyển động trên nền kính. Tắt Glass để dùng lại nền xanh tím khi nghỉ.

Mod Windhawk cho Windows 11 x64. JunkiNotch nằm ở cạnh trên màn hình để bạn điều khiển nhạc, theo dõi lời bài hát, quản lý công việc và mở nhanh các tiện ích.

**Phiên bản thử nghiệm** · 3.9.0-rc.3-pro.204 · JunkiCraft


**HUD và thông báo** có thể hiện tên ngôn ngữ, khu vực và mã VI hoặc EN khi đổi bàn phím. JunkiNotch chỉ kiểm tra mã ngôn ngữ của cửa sổ đang dùng. Tên tai nghe được ẩn trong thông báo Bluetooth. Mở **Chỉ báo khác** để cấu hình micrô và giới hạn thông báo Bluetooth ở tai nghe.

Trong **Cài đặt → Các trang → Thanh điều hướng và trang**, bạn có thể bật dock hoặc đặt lại thứ tự và trạng thái hiển thị. Vào **Việc cần làm → Google Calendar** để quản lý liên kết lịch iCal.

Trong Cài đặt, dùng **Chung → Ngày và giờ** để ẩn hoặc hiện đồng hồ. Đổi định dạng 24 giờ tại **Màn hình → Đồng hồ, pin và linh vật**. Các tùy chọn chu kỳ nằm trong **Pomodoro → Tùy chọn phiên**. Để xóa tiến độ uống nước hôm nay, bấm **Đặt lại** rồi xác nhận. Nhấn Esc để hủy.

![Bốn trang Music, Pomodoro, Water và Shelf với dữ liệu mẫu](docs/junki-preview.png)

## Cài đặt

1. Cài [Windhawk](https://windhawk.net/) và mở trình chỉnh sửa mod.
2. Tạo mod mới, thay toàn bộ mã mẫu bằng nội dung [junkinotch.wh.cpp](junkinotch.wh.cpp), rồi biên dịch và bật mod. Nếu đã có mod cùng ID, hãy sao lưu mã hiện tại trước khi cập nhật.
3. Nhấn **Ctrl + Alt + S** để mở cài đặt. Rê chuột lên dãy chấm ở đáy bảng để chuyển trang.

## Dùng thử

| Trang | Thao tác |
| --- | --- |
| Music | Rê chuột lên thanh tua để mở rộng thanh, hoặc lên loa để chỉnh âm lượng. Phát nhạc trong ứng dụng hỗ trợ điều khiển đa phương tiện Windows. Bấm ảnh bìa để đổi nguồn phát khi có nhiều nguồn. |
| Pomodoro | Bấm tên pha khi đồng hồ đang dừng để đổi giữa tập trung và nghỉ. Khi Pomodoro chạy, thanh thu gọn hiển thị pin, giờ hệ thống và vòng màu chuyển theo chiều kim đồng hồ. Vòng tím báo tập trung, xanh báo nghỉ ngắn, cam–hồng báo nghỉ dài. Các đoạn màu giãn hoặc thu cùng lúc khi đổi vòng. Chế độ giảm chuyển động bỏ qua hiệu ứng này. Bấm số hoặc đoạn dài để chọn vòng tập trung, khoảng ngắn giữa hai vòng để nghỉ ngắn và Long (Dài) để nghỉ dài. Khi đồng hồ đang chạy, chọn đoạn khác sẽ đếm lại ngay. Khi đang tạm dừng, đoạn mới sẽ chờ bạn bấm Start. Bảng hiển thị vòng cuối theo độ dài chu kỳ, ví dụ 4/4, và giữ nguyên số phiên thực sự đã hoàn thành. Bấm thanh để xem thời gian còn lại và giờ dự kiến kết thúc. Start và Resume đổi màu theo pha. Pause dùng nền xám. Kéo ra ngoài nút rồi thả để hủy thao tác. Reset đặt lại thời gian của pha hiện tại và giữ số phiên đã hoàn thành. Chế độ giảm chuyển động giữ vòng đứng yên. |
| Shelf | Kéo tệp vào thanh để mở khay nhận. Thả để thêm thẻ tên và dung lượng hoặc kéo ra để hủy. Quầng sáng bám sát con trỏ khi kéo. Khi thả, sóng sáng lan từ đáy khay, mờ dần về phía trên khi thẻ trượt xuống. Rê chuột lên thẻ để hiện nút × gỡ thẻ. Bấm tiêu đề Shelf hoặc Clipboard để đổi chế độ nếu Clipboard đang bật. Nhấn **Chọn (Select)** để đánh dấu nhiều thẻ, **Gỡ (Remove)** để gỡ các thẻ đã chọn hoặc **Xong (Done)** để bỏ chọn. Gỡ thẻ giữ nguyên tệp gốc. Dùng **Ctrl + Alt + T** để chọn vùng OCR. Xem phím thực tế trong Shelf nếu có xung đột. |
| Today | Hiển thị hai thông báo mới nhất trong ngày. Lăn chuột hoặc cuộn hai ngón trên danh sách để xem từng thẻ. Cuộn ở đầu hoặc cuối danh sách vẫn giữ trang Today. Thẻ ứng dụng giữ nguyên danh sách khi bấm. Thẻ lời nhắc nội bộ mở chi tiết. Chọn **+N khác** để xem tiếp và **Mới nhất** để quay lại. **Xóa** chỉ gỡ lịch sử hôm nay trong JunkiNotch, giữ nguyên thông báo của Windows. Lịch tuần chỉ hiển thị ngày. Bấm thẻ công việc để mở To-do. Nếu To-do bị ẩn, JunkiNotch mở phần Các trang để bạn bật lại. |
| Widgets | Dùng mũi tên dưới mỗi thẻ để đổi tiện ích. Bấm vào thẻ để mở trang tương ứng. |

Trong **Cài đặt → Thông báo**, bạn có thể bật trang Hôm nay và xem trước nội dung. Mở **Lịch sử JunkiNotch và đổi bài** để bật lịch sử và chọn ngày đầu tuần riêng cho Today (mặc định thứ Hai). Tắt xem trước để ẩn chi tiết thông báo và tên việc trên Today. Kết nối Bridge 1.0.169.0 để hiện tên ứng dụng và biểu tượng 22 px. Bridge xử lý lần lượt tối đa 16 thông báo đang chờ, bỏ mục chờ cũ nhất khi đầy. Khi dùng giao diện tối, thông báo ứng dụng trên thanh thu gọn có dải kính xanh lá chuyển sang xanh dương ở mép dưới. Khi bật xem trước, Today nhận từng thẻ. Thanh thu gọn đợi 1,6 giây cho thẻ đơn. Khi nhận nhiều thẻ liên tiếp, thanh hiện thông báo mới nhất sau 1,15 giây kể từ thẻ cuối, tối đa 2,2 giây từ thẻ đầu tiên. Tiêu đề, tên và logo ứng dụng chỉ giữ trong bộ nhớ đến khi khóa máy, tắt xem trước hoặc gỡ mục khỏi lịch sử. Không nhập lịch sử từ Trung tâm thông báo Windows.

## Thông báo Windows tùy chọn

[Bridge](Bridge) chứa mã nguồn ứng dụng JunkiNotch Notifications 1.0.169.0. Tính năng nhận thông báo từ ứng dụng khác cần biên dịch và đăng ký gói này riêng. Kho không kèm tệp thực thi.

### Windhawk catalog build

For [Windhawk PR #9020](https://github.com/ramensoftware/windhawk-mods/pull/9020), build the bridge in the Bridge directory from an x64 Native Tools Command Prompt with the Windows SDK and C++/WinRT. The catalog mod runs in a dedicated Windhawk process and uses a local named pipe. The previous helper cannot deliver to this build.

```bat
cl /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE /DJUNKINOTCH_CATALOG bridge.cpp /Fe:JunkiNotchBridge.exe /link /SUBSYSTEM:WINDOWS user32.lib windowsapp.lib
```

Với bản gửi lên kho Windhawk, dùng lệnh trên để biên dịch helper hỗ trợ tiến trình riêng. Nếu đang dùng bản phát triển chạy trong Explorer, bỏ `/DJUNKINOTCH_CATALOG` để dùng Bridge 1.0.169.0 với Explorer. Chỉ đăng ký một bản helper tại một thời điểm.

Trên máy phát triển cho phép đăng ký gói chưa đóng gói, chạy `Add-AppxPackage -Register .\AppxManifest.xml` trong Windows PowerShell tại cùng thư mục. Giữ thư mục này tại chỗ sau khi đăng ký.

Mở **JunkiNotch Notifications**, chọn **Connect** và cấp quyền nếu bạn muốn nhận thông báo mới. Thu nhỏ để duy trì kết nối. Chọn **Disconnect** để dừng.

## Quyền riêng tư

- Bật xem trước thông báo có thể hiển thị tin nhắn trên màn hình.
- Tra lời trực tuyến có thể gửi tên bài, nghệ sĩ, album và thời lượng tới dịch vụ tra cứu. Có thể dùng tệp lời cục bộ trong Music/Lyrics.
- Nhập thông tin kết nối cá nhân trong cài đặt trên máy. Không đưa khóa API hoặc token vào mã nguồn hay báo cáo lỗi.

Mã mod Windhawk khai báo giấy phép MIT trong phần đầu tệp nguồn.
