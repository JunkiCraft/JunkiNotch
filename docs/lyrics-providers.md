# Nguồn lời nhạc — JunkiNotch Pro.195 (bản thử nghiệm)

- Các nguồn đang có: LRCLIB, Better Lyrics và KuGou thông qua Better Lyrics (còn có QQ); đọc các file lyrics cục bộ.
- Mới: lrc.red (TTML theo từ) và Megalobiz (LRC theo dòng). Bật riêng trong Cài đặt → Nhạc và lời nhạc, rồi cho phép tra lời trực tuyến. Mặc định hai nguồn mới tắt. Chỉ tìm dự phòng khi không có lời đồng bộ từ nguồn có sẵn; ưu tiên lời cục bộ. Không thay đổi hoặc ghi đè lời đang hiện bằng dữ liệu không khớp.
- Khi bật: lrc.red nhận tên bài, nghệ sĩ, album, thời lượng; Megalobiz nhận tên bài, nghệ sĩ và thời lượng. Link ghi nguồn xuất hiện ở cạnh lời nhạc. Megalobiz chỉ dành cho cá nhân/phi thương mại, không tải hàng loạt; truy vấn bằng metadata của bài đang phát, không theo URL phản hồi. Tôn trọng giới hạn và không tìm khi offline.
- SimpMusic: API trả 403, chỉ cho phép ứng dụng SimpMusic; chưa tích hợp. YouTube Transcript: API tải caption cần quyền sửa caption của video. YouTube Music: chưa xác minh API lyrics chính thức dành cho ứng dụng bên ngoài. Không thêm lựa chọn giả hoặc dùng token/cookie của ứng dụng khác.
- Tài liệu: https://lrc.red/api ; https://megalobiz.com/developers ; https://docs.betterlyrics.org/ ; https://lrclib.net/docs ; https://developers.google.com/youtube/data/reference/rest/v3/captions/download ; https://github.com/maxrave-dev/lyrics-frontend

## Kiểm thử
Build Windhawk x64 với Clang, công cụ Windhawk 1.7.3, -Werror: đạt. 17 kiểm tra hồi quy bằng dữ liệu tổng hợp: khớp metadata, bài khác, version khác, thời lượng, ID/đường dẫn, nguồn, offline, tắt provider và hủy request. Hai lượt API thực tế trước khi đổi nhãn Pro.195: lrc.red 36 dòng, Megalobiz 60 dòng; không lưu lời bài hát. Bản cuối Pro.195 build và chạy lại 17 test offline thành công.
Chưa thử runtime trong Explorer và chưa cài lên Windhawk đang chạy. PR #9020 giữ nguyên.

Fixture: tests/lyrics_provider_fixture.cpp. Chạy bằng tests/Test-LyricsProviders.ps1 (không gửi dữ liệu ra mạng); chỉ thêm -Live nếu muốn kiểm tra hai bài công khai nêu trong fixture.

## Pro.196: kết quả QQ thiếu thông tin nghệ sĩ

Nếu tên bài khớp chính xác, một tên nghệ sĩ đầy đủ xuất hiện trong danh sách cộng tác viên và mốc thời gian đủ dài, mod có thể đưa ra lựa chọn thủ công “Thử lời QQ (chưa xác minh)” khi không tìm được kết quả tốt hơn. Không tự xác nhận bản thu, không tự áp dụng cho bài khác. Kết quả đã chọn chỉ áp dụng cho phiên đang phát. Nếu không khớp, chuyển bài hoặc tắt tra cứu trực tuyến để loại bỏ ứng viên; có thể chỉnh offset nếu chỉ lệch nhẹ. Bản remix/live hoặc metadata mâu thuẫn bị loại. Build x64 và 10 test hồi quy mới đạt; ca thử API thật cho thấy ứng viên, không tự chọn.

## Pro.197: Automatic

Bật **Tự động tìm lời trực tuyến** trong Nhạc và lời nhạc khi muốn tra tự động theo từng bài (chia sẻ metadata bài hiện tại với các nguồn đã bật; mặc định tắt cho cài mới). Local LRC/TTML/VTT của người dùng vẫn ưu tiên. Các nguồn online được thử theo thứ tự Better Lyrics → LRCLIB → lrc.red → QQ → KuGou → Megalobiz, bỏ qua nguồn không bật, lỗi hoặc không có kết quả phù hợp. Khi đã có lời đồng bộ theo dòng, chỉ thử các nguồn có thể nâng chất lượng theo từ; kết quả đã kiểm chứng theo từ hoặc bản instrumental xác minh sẽ kết thúc tìm kiếm. Không ghi đè lời đã khớp bằng lời không chắc. Chỉ các kết quả QQ khớp một phần vẫn cần xác nhận thủ công. Nếu hết lượt trên Better Lyrics, tạm ngừng các endpoint cùng máy chủ, vẫn thử nguồn độc lập. Nút Tìm lại từ các nguồn chỉ xuất hiện khi cho phép tìm trực tuyến và chưa có kết quả. Dừng khi đổi bài, không gửi truy vấn của bài cũ. LRCLIB thử thêm tên bài nếu tìm theo tên và ca sĩ không có bản khớp; tiêu chí chấp nhận không nới lỏng.

Build x64 (-Werror), 37 test offline, 2 ca gọi API thật trên hai bài công khai đạt. Chưa có API hợp lệ cho SimpMusic/YouTube Transcript/YouTube Music; không tự tạo lyric, giả mốc đồng bộ hoặc bỏ qua quyền truy cập.

## Pro.198: Lyrics Source

Mở Ctrl+Alt+S → Nhạc và lời → Lyrics Source. Các nguồn có công tắc riêng: Better Lyrics TTML (âm tiết/dòng), Unison (TTML, LRC, plain), BiniLyrics/lrc.red (TTML âm tiết/dòng), Better Lyrics Portato/QQ (từ), LRCLIB (dòng/plain), Better Lyrics Legato/KuGou (dòng), Megalobiz (dòng, cá nhân/phi thương mại). Automatic ưu tiên nguồn theo thứ tự này nhưng chỉ thay lời đang có bằng kết quả xác minh có chất lượng cao hơn. BiniLyrics chuyển sang lrc.red; tra metadata trước, tìm theo tên/nghệ sĩ khi chưa có bản khớp, thử tối đa 2 ISRC đã xác minh. Unison sử dụng API công khai (tên bài, nghệ sĩ, album, thời lượng); ghi tên người gửi và hai liên kết tới Unison/song và curator. Bật riêng Unison nếu chấp nhận tra trực tuyến. Lời TTML theo dòng giữ nguyên thời điểm dòng, không tự tạo mốc theo từ. Musixmatch cần quyền/API key; YouTube Music chưa có API phù hợp, chỉ hiển thị trạng thái chưa khả dụng. Không giả lập nguồn.

Tài liệu: https://docs.betterlyrics.org/unison ; https://docs.betterlyrics.org/braccato/provider ; https://lrc.red/api ; https://github.com/musixmatch/musixmatch-sdk

Kiểm thử: 48 ca offline, 3 API thực tế với các bài công khai, một ca TTML theo dòng trên bài thử được người dùng yêu cầu, tất cả đạt. Layout Lyrics Source được vẽ và kiểm tra bằng fixture biệt lập ở DPI 100/125/150% (EN/VI); tất cả 6 đạt. Test UI không đọc cấu hình thật.

## Pro.199: giao diện gọn và tải nhanh khi đổi bài

Ẩn nút nguồn, Try QQ, Retry và badge ghi nguồn trong phần phát. Bấm chuột phải vùng lời nhạc để mở liên kết nguồn và người đóng góp, thử ứng viên QQ hoặc tìm lại khi phù hợp. Các công tắc trong Lyrics Source vẫn giữ nguyên.

Các nhóm nguồn độc lập tìm song song; Better Lyrics, Portato và Legato dùng chung máy chủ nên vẫn tìm tuần tự trong nhóm. Kết quả đã xác minh đầu tiên có thể hiển thị ngay và chỉ được nâng cấp bằng kết quả chất lượng cao hơn. Cache hợp lệ được đưa vào giao diện ngay khi đổi bài. Khi đổi bài, kết quả cũ không được áp dụng. Không đọc danh sách phát hoặc bật điều khiển từ xa của trình phát; Windows Media Session chỉ cung cấp thông tin bài hiện tại.

Kiểm thử: build x64 với -Werror, 60 ca offline đạt. Kiểm tra cài đặt xác nhận DLL mới được nạp trong cả hai tiến trình Explorer; chưa kiểm thử phát trực tiếp trên từng trình nghe nhạc.
