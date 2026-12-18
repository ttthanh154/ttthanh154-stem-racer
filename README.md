# Xe đua “Thông thái” 1.4.1 · PY Talents

Đây là tên mới của **STEM Racer**. Người chơi lái xe robot bằng bàn phím để trả lời câu hỏi tiếng Việt trên Windows và Linux x64. Game dùng C++20, SDL3 và Dear ImGui. Xem [hướng dẫn chơi và soạn câu hỏi](HUONG-DAN.txt).

![Robot PY Talents trên bục vô địch](docs/Vo-dich.png)

## Cài và chơi

Bảng dưới đây áp dụng từ bản 1.4.1. Nếu tải từ [GitHub](https://github.com/ttthanh154/ttthanh154-stem-racer/releases), hãy kiểm tra số phiên bản trước khi tải.

| Nền tảng | Tệp | Cách mở |
| --- | --- | --- |
| Windows 10/11 x64 | `setup.exe` | Chạy bộ cài, sau đó mở **Xe đua “Thông thái”** trong Start Menu. |
| Windows x64, bản di động | `Xe-dua-Thong-thai-Windows-x64.zip` | Giải nén toàn bộ rồi chạy `Xe-dua-Thong-thai.exe`. |
| Linux x86-64, glibc 2.34 trở lên | `Xe-dua-Thong-thai-Linux-x64.tar.gz` | Giải nén rồi chạy `./Xe-dua-Thong-thai` trong thư mục trò chơi. |

Bộ cài Windows dành cho tài khoản hiện tại, chưa được ký số. Có thể so sánh mã SHA-256 trong `SHA256SUMS.txt` với kết quả của `Get-FileHash .\setup.exe -Algorithm SHA256` trong PowerShell. Khi gỡ ứng dụng, câu hỏi và thiết lập cá nhân vẫn được giữ.

## Menu chính

![Menu chính với xe robot 3D](docs/Menu-chinh.png)

Khi mở game, dùng chuột hoặc nhấn **↑ / ↓** rồi **Enter** để chọn một trong bốn mục.

- **Chơi ngay** đưa xe vào vạch xuất phát.
- **Bộ câu hỏi** mở trình soạn. Bạn có thể chỉnh bộ mẫu trước khi chơi.
- **Cài đặt** cho phép chọn số câu mỗi lượt, thời gian mỗi câu (10, 15, 30 hoặc 60 giây), trộn câu, âm thanh và toàn màn hình. Game tự lưu các thiết lập câu hỏi và âm thanh. Phím **F11** chuyển chế độ toàn màn hình cho phiên hiện tại.
- **Thoát** đóng trò chơi.

Trong lượt đua, nhấn **Esc** để tạm dừng. Chọn **Menu chính** và xác nhận nếu muốn kết thúc lượt sớm. Khi đã có kết quả, nhấn **Esc** để trở về menu chính hoặc **Enter** để chơi lại.

## Số câu mỗi lượt

Trong **Cài đặt**, chọn **15** và bật **Trộn thứ tự câu hỏi** để chơi 15 câu ngẫu nhiên trong bộ 137 câu. Trò chơi chọn từ toàn bộ đề và chỉ lấy mỗi mục một lần trong lượt. Tắt trộn để chơi 15 câu đầu theo thứ tự đã soạn.

![Chọn ngẫu nhiên 15 trong 137 câu](docs/Cai-dat.png)

- **Tất cả** là mặc định, kể cả khi nâng cấp. Các nút chọn nhanh thay đổi theo độ dài bộ đề. Dùng **−** và **+** để chỉnh từng câu, giữ nút để chỉnh liên tục hoặc cuộn trên con số. Trong **Cài đặt** và **Tạm dừng** cũng có thể dùng phím **← / →**.
- Số câu tối thiểu là 1. Khi bộ đề ngắn hơn giới hạn đã lưu, trò chơi dùng hết các câu có sẵn. Chọn **Tất cả** để bỏ giới hạn cho cả những bộ đề lớn hơn sau này.
- Trong **Bộ câu hỏi**, chọn số câu trước khi nhấn **Lưu và chơi**. Game luôn lưu và xuất toàn bộ đề.
- Thay đổi trong **Tạm dừng** có hiệu lực khi chọn **Chơi lại** hoặc bắt đầu lượt mới. **Tiếp tục** giữ nguyên lượt hiện tại.

## Đường đua

**3 – 2 – 1 – Xuất phát!** Đèn chuyển xanh, xe tăng tốc và câu hỏi đầu tiên xuất hiện. Thời gian làm bài chỉ bắt đầu khi bảng đèn rời khỏi màn hình. Bạn có thể thấy drone, taxi bay và đoàn tàu trên cao trong suốt cuộc đua.

![Đếm ngược trên vạch xuất phát](docs/Xuat-phat.png)

Nhấn **A / ←** để chọn làn trái, **W / ↑** để chọn làn giữa hoặc **D / →** để chọn làn phải. Có thể nhấp trực tiếp vào cổng. Xe sẽ giữ làn vừa chọn khi chuyển câu. Mỗi lần nhấn chốt một đáp án. Game có sẵn [10 câu STEM mẫu](assets/stem.json) và chạy ngoại tuyến.

![Màn đua Xe đua “Thông thái” với ba cổng trả lời](docs/Duong-dua.png)

Mỗi câu trả lời đúng mang lại 100 điểm. Sai hoặc hết giờ mất một lượt. Khi hoàn thành các câu trong lượt đua với ít nhất 100 điểm và còn lượt, xe lao qua cổng đích và robot nhận cúp. Đúng tất cả các câu sẽ nhận danh hiệu **Vô địch**. Chọn **Bỏ qua** hoặc nhấn **Esc**, **Enter** hay phím cách để xem ngay kết quả.

## Soạn câu hỏi

Mở **Bộ câu hỏi** để sửa từng câu. Dùng hai mũi tên để chuyển câu hoặc nhấn số câu ở giữa để chọn nhanh. Điền ba phương án, nhấn chữ cái hoặc vòng tròn để đánh dấu đáp án đúng. Chọn **Thêm câu** để soạn tiếp hoặc **Lưu và chơi** để bắt đầu. Mỗi bộ có tối đa 200 câu.

![Soạn câu hỏi và chọn đáp án đúng](docs/Bo-cau-hoi.png)

### Nhập và xuất bộ đề

- **Nhập đề** đọc tệp `.json` vào bản nháp. Nếu bạn đang sửa câu hỏi, trò chơi hỏi trước khi thay nội dung. Có thể kiểm tra đề rồi nhấn **Lưu và chơi**.
- **Xuất đề** ghi bộ đang soạn vào tệp riêng. Có thể xuất nhiều bộ vào các tệp khác nhau và dùng chung giữa Windows và Linux.
- Nếu hệ thống không mở được cửa sổ chọn tệp, nhập đường dẫn đầy đủ. Tệp cần dùng UTF-8, tối đa 1 MiB, có 1–200 câu. Trường `correct` nhận chữ hoa `A`, `B` hoặc `C` theo thứ tự ba đáp án.

```json
[
  {
    "question": "Một byte gồm bao nhiêu bit?",
    "answers": ["4 bit", "8 bit", "16 bit"],
    "correct": "B"
  }
]
```

Bản 1.4.1 vẫn dùng thư mục dữ liệu của STEM Racer để đọc bộ đề và cài đặt cũ. Trên Windows, game nằm ở `%LOCALAPPDATA%\Programs\PY Talents\STEM Racer`. Bản 1.4.1 sửa tên game trong bản 1.4.0 và tạo lối tắt mới trong Start → PY Talents. Chọn **Tạo bộ mới** hoặc **Bộ mẫu** sẽ thay bản nháp. Game chỉ thay bộ đã lưu khi bạn chọn **Lưu và chơi**.

## Biên dịch

Thư viện SDL3 x64 và các phụ thuộc C++ đi kèm trong `vendor`. Có thể biên dịch mà không cần kết nối mạng. Dùng GNU Make trên Linux với GCC 13 trở lên.

```sh
make -j4
make test
./build/linux/Xe-dua-Thong-thai
```

Bản Linux phát hành được biên dịch với Zig 0.14.1 làm trình điều khiển Clang để dùng được trên glibc 2.34 trở lên.

```sh
make -j4 PLATFORM=portable CXX="zig c++ -target x86_64-linux-gnu.2.34 -mcpu=baseline" LINKFLAGS="-s -Wl,--gc-sections"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/portable/Xe-dua-Thong-thai --self-test
```

Để tạo bản Windows, thêm thư mục `bin` của LLVM-MinGW UCRT vào PATH và chạy lệnh sau. Bản phát hành dùng LLVM-MinGW 20251216. Bật chế độ mặc định hỗ trợ UTF-8 trong bộ công cụ.

```sh
make -j4 PLATFORM=windows
```

Tệp chạy Windows nằm tại `build/windows/Xe-dua-Thong-thai.exe`. Chép cả SDL3.dll và assets khi di chuyển.

## Đóng gói

Bộ cài dùng NSIS 3.11 trở lên trên Linux với hỗ trợ `amd64-unicode`. Đặt `makensis` trong PATH. Sau khi biên dịch bản Windows, chạy `bash scripts/installer.sh` để tạo riêng `release/setup.exe`.

Khi đã có cả `build/portable` và `build/windows`, chạy `bash scripts/package.sh --installer` để tạo bộ cài, các gói di động, mã nguồn và tệp SHA-256 trong `release`. Bỏ `--installer` nếu chỉ cần các gói nén.

## Kiểm tra

Tham số `--self-test` mở cửa sổ ẩn, dùng thư mục tạm và kiểm tra menu chính, cài đặt, luồng chơi, camera, góc chiếu khi đổi làn, trình soạn câu hỏi, lưu dữ liệu và âm thanh. Có thể thêm tên thư mục để lưu ảnh BMP. Đặt `STEM_TEST_GPU=1` để SDL chọn trình kết xuất thay cho chế độ phần mềm. Các bài kiểm tra bao gồm giới hạn và trộn câu trên bộ 137 mục, đếm ngược ở nhiều tần số khung hình, chấm điểm, trao cúp, bỏ qua hoạt cảnh, nhập và xuất tệp JSON, hủy thao tác và xác nhận ghi đè.

Chạy `bash scripts/demo.sh --highlights` để quay lượt một câu từ lúc xuất phát đến lễ trao cúp và mở trình soạn, hoặc `bash scripts/demo.sh --menu` để quay riêng menu. Bỏ tham số để quay cả lượt đua mẫu. Script dùng bản Linux portable và FFmpeg, xuất video 60 hình/giây và in đường dẫn tới các khung hình tạm. Cần khoảng 4 GB trống cho bản ngắn hoặc 14 GB cho bản đầy đủ.

## Kết cấu

- `home.cpp` vẽ menu chính và điều khiển hiệu ứng ánh sáng quanh xe 3D. `menu.cpp` quản lý cài đặt, tạm dừng và kết quả.
- `celebration.cpp` dựng đèn xuất phát và lễ trao cúp. `finish_line.cpp` chiếu cổng đích và vạch ca-rô theo camera. `metro.cpp` và `traffic.cpp` dựng tàu, cầu cạn, drone và taxi bay.
- `race.cpp` quản lý thời gian, khóa phím lặp, tính điểm và chuyển câu.
- `storage.cpp` kiểm tra JSON và ghi qua tệp tạm. `question_files.cpp` nhận kết quả chọn tệp qua hàng đợi SDL. `editor.cpp` tách bản nháp và dữ liệu đã lưu.
- `camera.h` chiếu tọa độ trong không gian lên màn hình. `race.cpp` cập nhật quãng đường, tốc độ và độ trễ của camera khi xe đổi làn.
- `road.cpp`, `campus.cpp` và `track.cpp` dựng mặt đường, dải phân cách, công trình hai bên đường và cổng đáp án. Cảnh xa dùng hình bầu trời. Cây và bụi hoa là các ảnh có nền trong suốt đặt ở nhiều vị trí trong không gian, tạo bằng `scripts/greenery.cpp`.
- `kart.cpp` dựng xe, bánh và tài xế bằng lưới tam giác. `wing.cpp` chiếu logo theo góc xoay của cánh gió. `fabric.cpp` và `fabric.h` tạo chuyển động của cờ và vải áo. Ảnh xe cũ dùng cho biểu tượng cửa sổ và màn kết quả khi chưa đạt cúp.
- `devices.cpp` tổng hợp tín hiệu stereo và chuẩn bị nhạc trao cúp trong lúc chơi. Không có tiến trình web, phần nhận diện webcam hay dịch vụ nền.
- `main.cpp` giới hạn 60 FPS ở menu chính và khi chơi, giảm tần suất vẽ khi mở hộp thoại và ngừng vẽ khi thu nhỏ hoặc mất tiêu điểm. Trình biên tập dùng chung bộ đệm hình ảnh. Kết quả thực tế phụ thuộc phần cứng và trình điều khiển.
- Hình ảnh đã biên dịch sẵn trong `assets/art`. Để thay đổi đồ họa vector, có thể chạy lại `scripts/art.cjs`, `scripts/showroom.cjs`, `scripts/finish.cjs`, `scripts/podium.cjs` và `scripts/trophy.cjs` với Node.js và `@resvg/resvg-js` 2.6.2. Biểu trưng trong `scripts/brand.svg` được vẽ lại theo mẫu PY Talents. Phiên bản gọn trên áo dùng chữ PY. Logo ở đuôi xe có nhiều độ phân giải để hạn chế răng cưa.

## Thành phần đi kèm

- [SDL3](https://github.com/libsdl-org/SDL/releases/tag/release-3.2.30) cấp tiêu đề và thư viện Windows. Thư viện Linux được lấy từ [ppy.SDL3-CS 2025.1205.0](https://www.nuget.org/packages/ppy.SDL3-CS/2025.1205.0).
- [Dear ImGui 1.92.5](https://github.com/ocornut/imgui/releases/tag/v1.92.5), [nlohmann/json 3.12.0](https://github.com/nlohmann/json), [stb_image](https://github.com/nothings/stb).
- Nunito và Exo 2 từ Google Fonts, SIL OFL. Giấy phép thành phần trong `assets/licenses`.
