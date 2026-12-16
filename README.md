# STEM Racer

Trò chơi đua xe trả lời câu hỏi tiếng Việt cho Windows và Linux x64. Game dùng C++20, SDL3 và Dear ImGui. Xem [hướng dẫn chơi và soạn câu hỏi](HUONG-DAN.txt).

![Menu chính STEM Racer với xe robot 3D và logo PY Talents](docs/Menu-chinh.png)

## Cài và chơi

Tải [bản phát hành mới nhất](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/latest) hoặc chọn tệp theo hệ điều hành.

| Nền tảng | Tệp | Cách mở |
| --- | --- | --- |
| Windows 10/11 x64 | [**setup.exe**](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/latest/download/setup.exe) | Chạy bộ cài, sau đó mở **STEM Racer** trong Start Menu. |
| Windows x64, bản di động | [STEM-Racer-Windows-x64.zip](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/latest/download/STEM-Racer-Windows-x64.zip) | Giải nén toàn bộ rồi chạy `STEM-Racer.exe`. |
| Linux x86-64, glibc 2.34 trở lên | [STEM-Racer-Linux-x64.tar.gz](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/latest/download/STEM-Racer-Linux-x64.tar.gz) | Giải nén rồi chạy `./STEM-Racer` trong thư mục trò chơi. |

Bộ cài Windows dành cho tài khoản hiện tại, chưa được ký số. Có thể so sánh mã SHA-256 trong `SHA256SUMS.txt` với kết quả của `Get-FileHash .\setup.exe -Algorithm SHA256` trong PowerShell. Khi gỡ ứng dụng, câu hỏi và thiết lập cá nhân vẫn được giữ.

## Menu chính

Khi mở game, dùng chuột hoặc nhấn **↑ / ↓** rồi **Enter** để chọn một trong bốn mục.

- **Chơi ngay** bắt đầu lượt đua và tính giờ cho câu đầu tiên.
- **Bộ câu hỏi** mở trình soạn. Bạn có thể chỉnh bộ mẫu trước khi chơi.
- **Cài đặt** cho phép chọn 10, 15, 30 hoặc 60 giây mỗi câu, trộn câu, bật tắt âm thanh và toàn màn hình. Game tự lưu thời gian, trộn câu và âm thanh. Phím **F11** chuyển chế độ toàn màn hình cho phiên hiện tại.
- **Thoát** đóng trò chơi.

Trong lượt đua, nhấn **Esc** để tạm dừng. Chọn **Menu chính** và xác nhận nếu muốn kết thúc lượt sớm. Khi đã có kết quả, nhấn **Esc** để trở về menu chính hoặc **Enter** để chơi lại.

## Đường đua

Nhấn **A / ←** để chọn làn trái, **W / ↑** để chọn làn giữa hoặc **D / →** để chọn làn phải. Có thể nhấp trực tiếp vào cổng. Xe sẽ giữ làn vừa chọn khi chuyển câu. Mỗi lần nhấn chốt một đáp án. Game có sẵn [10 câu STEM mẫu](assets/stem.json) và chạy ngoại tuyến.

![Màn đua STEM Racer với ba cổng trả lời](docs/STEM-Racer.png)

## Soạn câu hỏi

Mở **Bộ câu hỏi** để sửa từng câu. Dùng hai mũi tên để chuyển câu hoặc nhấn số câu ở giữa để chọn nhanh. Điền ba phương án, nhấn chữ cái hoặc vòng tròn để đánh dấu đáp án đúng. Chọn **Thêm câu** để soạn tiếp hoặc **Lưu và chơi** để bắt đầu. Mỗi bộ có tối đa 200 câu.

![Soạn câu hỏi và chọn đáp án đúng](docs/Bo-cau-hoi.png)

Bản 1.2.0 đọc được bộ câu hỏi và thiết lập đã lưu từ 1.0.0 và 1.1.0. Trình soạn chỉ lưu bộ hiện tại trên máy. Chọn **Tạo bộ mới** hoặc **Bộ mẫu** sẽ thay bản nháp. Game chỉ thay bộ đã lưu khi bạn chọn **Lưu và chơi**.

## Biên dịch

Thư viện SDL3 x64 và các phụ thuộc C++ đi kèm trong `vendor`. Có thể biên dịch mà không cần kết nối mạng. Dùng GNU Make trên Linux với GCC 13 trở lên.

```sh
make -j4
make test
./build/linux/STEM-Racer
```

Bản Linux phát hành được biên dịch với Zig 0.14.1 làm trình điều khiển Clang để dùng được trên glibc 2.34 trở lên.

```sh
make -j4 PLATFORM=portable CXX="zig c++ -target x86_64-linux-gnu.2.34 -mcpu=baseline" LINKFLAGS="-s -Wl,--gc-sections"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/portable/STEM-Racer --self-test
```

Để tạo bản Windows, thêm thư mục `bin` của LLVM-MinGW UCRT vào PATH và chạy lệnh sau. Bản phát hành dùng LLVM-MinGW 20251216. Bật chế độ mặc định hỗ trợ UTF-8 trong bộ công cụ.

```sh
make -j4 PLATFORM=windows
```

Tệp chạy Windows nằm tại `build/windows/STEM-Racer.exe`. Chép cả SDL3.dll và assets khi di chuyển.

## Đóng gói

Bộ cài dùng NSIS 3.11 trở lên trên Linux với hỗ trợ `amd64-unicode`. Đặt `makensis` trong PATH. Sau khi biên dịch bản Windows, chạy `bash scripts/installer.sh` để tạo riêng `release/setup.exe`.

Khi đã có cả `build/portable` và `build/windows`, chạy `bash scripts/package.sh --installer` để tạo bộ cài, các gói di động, mã nguồn và tệp SHA-256 trong `release`. Bỏ `--installer` nếu chỉ cần các gói nén.

## Kiểm tra

Tham số `--self-test` mở cửa sổ ẩn, dùng thư mục tạm và kiểm tra menu chính, cài đặt, luồng chơi, camera, góc chiếu khi đổi làn, trình soạn câu hỏi, lưu dữ liệu và âm thanh. Có thể thêm tên thư mục để lưu ảnh BMP. Đặt `STEM_TEST_GPU=1` để SDL chọn trình kết xuất thay cho chế độ phần mềm. Chạy `bash scripts/demo.sh --menu` để quay 12 giây mở game, duyệt menu và vào đường đua. Bỏ `--menu` để quay cả lượt đua mẫu. Script dùng bản Linux portable và FFmpeg, xuất video 60 hình/giây và in đường dẫn tới các khung hình tạm. Cần khoảng 3 GB trống cho bản ngắn hoặc 11 GB cho bản đầy đủ.

## Kết cấu

- `home.cpp` vẽ menu chính và điều khiển hiệu ứng ánh sáng quanh xe 3D. `menu.cpp` quản lý cài đặt, tạm dừng và kết quả.
- `race.cpp` quản lý thời gian, khóa phím lặp, tính điểm và chuyển câu.
- `storage.cpp` kiểm tra JSON và ghi qua tệp tạm. `editor.cpp` tách bản nháp và dữ liệu đã lưu.
- `camera.h` chiếu tọa độ trong không gian lên màn hình. `race.cpp` cập nhật quãng đường, tốc độ và độ trễ của camera khi xe đổi làn.
- `road.cpp`, `campus.cpp` và `track.cpp` dựng mặt đường, dải phân cách, công trình hai bên đường và cổng đáp án. Cảnh xa dùng hình bầu trời. Cây và bụi hoa là các ảnh có nền trong suốt đặt ở nhiều vị trí trong không gian, tạo bằng `scripts/greenery.cpp`.
- `kart.cpp` dựng xe, bánh và tài xế bằng lưới tam giác. `wing.cpp` chiếu logo theo góc xoay của cánh gió. `fabric.cpp` và `fabric.h` tạo chuyển động của cờ và vải áo. Ảnh xe cũ chỉ dùng cho biểu tượng cửa sổ.
- `devices.cpp` tổng hợp tín hiệu stereo khi có sự kiện. Không có tiến trình web, phần nhận diện webcam hay dịch vụ nền.
- `main.cpp` giới hạn 60 FPS ở menu chính và khi chơi, giảm tần suất vẽ khi mở hộp thoại và ngừng vẽ khi thu nhỏ hoặc mất tiêu điểm. Trình biên tập dùng chung bộ đệm hình ảnh. Kết quả thực tế phụ thuộc phần cứng và trình điều khiển.
- Hình ảnh đã biên dịch sẵn trong `assets/art`. Để thay đổi đồ họa vector, có thể chạy lại `scripts/art.cjs` và `scripts/showroom.cjs` với Node.js và `@resvg/resvg-js` 2.6.2. Biểu trưng trong `scripts/brand.svg` được vẽ lại theo mẫu PY Talents. Phiên bản gọn trên áo dùng chữ PY. Logo ở đuôi xe có nhiều độ phân giải để hạn chế răng cưa.

## Thành phần đi kèm

- [SDL3](https://github.com/libsdl-org/SDL/releases/tag/release-3.2.30) cấp tiêu đề và thư viện Windows. Thư viện Linux được lấy từ [ppy.SDL3-CS 2025.1205.0](https://www.nuget.org/packages/ppy.SDL3-CS/2025.1205.0).
- [Dear ImGui 1.92.5](https://github.com/ocornut/imgui/releases/tag/v1.92.5), [nlohmann/json 3.12.0](https://github.com/nlohmann/json), [stb_image](https://github.com/nothings/stb).
- Nunito và Exo 2 từ Google Fonts, SIL OFL. Giấy phép thành phần trong `assets/licenses`.
