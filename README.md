# Xe đua “Thông thái” · PY Talents

**Bản 1.5.7** dùng nền bán trong suốt cho menu, cài đặt và bộ câu hỏi. Mục đang chọn được đánh dấu bằng màu vàng trên cả hai bản điều khiển.

**Bản 1.5.6** thêm khóa người chơi cho bản Cử chỉ và cải thiện nhận diện ba động tác khi học viên có vai hẹp hoặc đứng xa. Bản Bàn phím giữ nguyên cách chơi.

**Bản 1.5.5** cải thiện nhận diện tay cho người có vai hẹp và kiểm tra lại khi mô hình nhầm hai vai. Cả hai bản có biểu tượng xe và ảnh tổng kết mang logo PY Talents.

**Bản 1.5.4** xáo ngẫu nhiên ba phương án của từng câu khi bật **Trộn câu và đáp án**. Đáp án đúng đi theo nội dung. Bộ đề lưu và xuất vẫn giữ thứ tự gốc.

Chọn một trong hai cách điều khiển xe robot. Có thể cài cả hai phiên bản trên cùng máy. Hai bản dùng chung bộ đề và thiết lập của tài khoản hiện tại.

**Bản 1.5.3** ghi nhớ các câu đã xuất hiện khi bật trộn ở cả hai phiên bản. Bản Cử chỉ cải thiện nhận diện tay dang ngang và báo bên tay nào chưa rõ trên màn [Thử camera](#lái-xe-bằng-cử-chỉ). Đóng game và chạy bộ cài 1.5.7 tương ứng để nâng cấp. Game giữ nguyên bộ đề và thiết lập cũ.

| Bản trên GitHub (1.5.7) | Windows 10/11 x64 | Linux x64 | Chọn làn |
| --- | --- | --- | --- |
| **Bàn phím** | [Tải bộ cài](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/setup-ban-phim.exe) · [ZIP](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/Xe-dua-Thong-thai-Ban-phim-Windows-x64.zip) | [Tải gói Linux](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/Xe-dua-Thong-thai-Ban-phim-Linux-x64.tar.gz?download=1) | A / W / D hoặc ← / ↑ / → |
| **Cử chỉ** | [Tải bộ cài](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/setup-cu-chi.exe) · [ZIP](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/Xe-dua-Thong-thai-Cu-chi-Windows-x64.zip) | [Tải gói Linux](https://github.com/ttthanh154/ttthanh154-stem-racer/releases/download/v1.5.7/Xe-dua-Thong-thai-Cu-chi-Linux-x64.tar.gz?download=1) | Tay trái ngang vai / hai tay giơ cao / tay phải ngang vai |

![Robot PY Talents trên bục vô địch](docs/Vo-dich.png)

## Cài và chơi

- **Windows** — Đóng game, chạy `setup-ban-phim.exe` hoặc `setup-cu-chi.exe` rồi chọn đúng bản trong **Start → PY Talents**. Cài và gỡ từng bản độc lập. Bản Bàn phím nâng cấp trực tiếp từ 1.4.1.
- **Bản giải nén** — Giải nén từng gói vào thư mục riêng. Mở `Xe-dua-Thong-thai.exe` trên Windows hoặc chạy `./Xe-dua-Thong-thai` trên Linux x86-64 với glibc 2.34 trở lên.
- **Bản Cử chỉ** cần webcam, camera USB hoặc camera ảo mà máy tính nhận được. Trên Windows, cài [Microsoft Visual C++ x64](https://aka.ms/vs/17/release/vc_redist.x64.exe) nếu bộ cài báo thiếu thư viện.

Bộ cài Windows dành cho tài khoản hiện tại, chưa ký số. Dùng PowerShell, chẳng hạn `Get-FileHash .\setup-ban-phim.exe -Algorithm SHA256`, để so với `SHA256SUMS.txt` cùng phiên bản. Xem [hướng dẫn chơi và soạn bộ đề](HUONG-DAN.txt).

## Menu chính

![Menu chính với xe robot 3D](docs/Menu-chinh.png)

Khi mở game, dùng chuột hoặc nhấn **↑ / ↓** rồi **Enter** để chọn một trong bốn mục.

- **Chơi ngay** đưa xe vào vạch xuất phát. Bản Cử chỉ mở màn thử camera trước khi đua.
- **Bộ câu hỏi** mở trình soạn. Bạn có thể chỉnh bộ mẫu trước khi chơi.
- **Cài đặt** cho phép chọn số câu mỗi lượt, thời gian mỗi câu (10, 15, 30 hoặc 60 giây), trộn câu, âm thanh và toàn màn hình. Game tự lưu các thiết lập câu hỏi và âm thanh. Phím **F11** chuyển chế độ toàn màn hình cho phiên hiện tại.
- **Thoát** đóng trò chơi.

Trong lượt đua, nhấn **Esc** để tạm dừng. Chọn **Menu chính** và xác nhận nếu muốn kết thúc lượt sớm. Khi đã có kết quả, nhấn **Esc** để trở về menu chính hoặc **Enter** để chơi lại.

## Số câu mỗi lượt

Trong **Bộ câu hỏi**, chọn **15**, đặt **Trộn câu** ở trạng thái **Bật** rồi nhấn **Lưu và chơi**. Bạn cũng có thể bật **Trộn câu và đáp án** trong **Cài đặt**. Trộn mặc định bật khi cài mới. Khi nâng cấp, game giữ thiết lập đã lưu. Tắt trộn để chơi 15 câu đầu theo thứ tự đã soạn.

Với bộ 137 câu, sau 9 lượt đủ 15 câu, bạn đã gặp 135 câu khác nhau. Lượt thứ 10 bắt đầu với 2 câu còn lại rồi rút ngẫu nhiên 13 câu từ vòng mới. Một mục chỉ xuất hiện một lần trong mỗi lượt. Game tránh lặp câu của lượt liền trước nếu còn đủ câu khác.

Khi bật trộn, game ghi các vị trí câu đã hiện vào `shuffle.json` lúc kết thúc, chơi lại, về menu hoặc thoát bình thường. Bạn có thể dừng sớm mà vẫn giữ những câu chưa hiện cho lần sau. Hủy ở màn thử camera hoặc đếm ngược không làm mất câu. Thay đổi nội dung hoặc thứ tự trong bộ đề sẽ bắt đầu vòng mới. File đề và đáp án gốc được giữ nguyên.

![Chọn ngẫu nhiên 15 trong 137 câu](docs/Cai-dat.png)

- **Tất cả** là mặc định, kể cả khi nâng cấp. Các nút chọn nhanh thay đổi theo độ dài bộ đề. Dùng **−** và **+** để chỉnh từng câu, giữ nút để chỉnh liên tục hoặc cuộn trên con số. Trong **Cài đặt** và **Tạm dừng** cũng có thể dùng phím **← / →**.
- Số câu tối thiểu là 1. Khi bộ đề ngắn hơn giới hạn đã lưu, trò chơi dùng hết các câu có sẵn. Chọn **Tất cả** để bỏ giới hạn cho cả những bộ đề lớn hơn sau này.
- Trong **Bộ câu hỏi**, chọn số câu trước khi nhấn **Lưu và chơi**. Game luôn lưu và xuất toàn bộ đề.
- Thay đổi trong **Tạm dừng** có hiệu lực khi chọn **Chơi lại** hoặc bắt đầu lượt mới. **Tiếp tục** giữ nguyên lượt hiện tại.

## Lái xe bằng bàn phím

Chọn làn trái bằng **A / ←**, làn giữa bằng **W / ↑**, làn phải bằng **D / →**. Có thể bấm trực tiếp vào cổng hoặc mũi tên trên màn hình. Bản này không dùng camera.

![Bản Bàn phím với các phím chọn làn ở góc trái](docs/Ban-phim.png)

## Lái xe bằng cử chỉ

![Thử cử chỉ trước khi đua](docs/Cu-chi.png)

Đứng một mình, nhìn thẳng vào camera và lùi lại để thấy hai cổ tay cả khi dang ngang lẫn giơ cao. Camera không cần thấy chân. Chọn **Đổi camera** để chuyển thiết bị. Thử đưa tay trái ngang vai. Nếu cổng C sáng, chọn **Đảo trái / phải**.

| Động tác | Cổng | Làn |
| --- | --- | --- |
| Đưa tay trái ngang vai, hạ tay phải | A | Trái |
| Giơ cả hai tay lên trên đầu | B | Giữa |
| Đưa tay phải ngang vai, hạ tay trái | C | Phải |

1. Chọn **Chơi ngay** để vào màn **Thử camera**. Đứng giữa khung hình để khóa tự động. Nếu có nhiều người, bấm vào thân học viên trên màn xem thử. Thử các động tác theo thứ tự tùy ý. Tên làn và cổng sáng cho biết game đang nhận động tác nào, kể cả khi ẩn video. Nếu game báo một tay chưa rõ, kiểm tra khuỷu tay và cổ tay bên đó trong hình. Nên chiếu sáng từ phía trước và chọn nền tương phản với áo.
2. Giữ mỗi động tác **0,5 giây** đến khi cổng có dấu tích. Hạ cả hai tay rồi thử làn tiếp theo. Đồng hồ và điểm số giữ nguyên. **Thử lại**, **Đổi camera** và **Đảo trái / phải** đều xóa các dấu tích để bạn kiểm tra từ đầu.
3. Khi đủ **3/3**, hạ hai tay rồi giơ lại qua đầu trong **1 giây** hoặc bấm **Bắt đầu đua**. Nếu đã quen, bạn có thể bấm **Bỏ qua và đua** ngay khi camera nhận ra bạn.

Hạ hai tay trong lúc đếm ngược. Khi câu hỏi xuất hiện, giữ cử chỉ **0,5 giây** đến khi vòng tròn sáng đầy. Hạ cả hai tay sau mỗi lần chọn. Xe giữ làn vừa chọn trong lúc chờ câu tiếp theo. Chỉ cử chỉ mới chọn được đáp án.

Khi mất dấu, đồng hồ câu hỏi tạm dừng. Hãy trở lại vị trí cũ. Sau 2,5 giây mất dấu, nhấn **R** để khóa lại từ giữa hình, hoặc bấm vào người chơi ở màn thử camera.

Bấm khung hình góc dưới bên trái để ẩn. Bấm **Hiện** để mở lại. Game vẫn nhận cử chỉ khi ẩn và ghi nhớ thiết lập. Khi tạm dừng, vào trình soạn, về menu hoặc kết thúc, game đóng camera. Nếu camera bị ngắt, đồng hồ tạm dừng. Chọn **Thử lại** hoặc **Đổi camera**, rồi giơ hai tay hoặc bấm **Tiếp tục**.

## Đường đua

**3 – 2 – 1 – Xuất phát!** Đèn chuyển xanh, xe tăng tốc và câu hỏi đầu tiên xuất hiện. Thời gian làm bài chỉ bắt đầu khi bảng đèn rời khỏi màn hình. Bạn có thể thấy drone, taxi bay và đoàn tàu trên cao trong suốt cuộc đua.

![Đếm ngược trên vạch xuất phát](docs/Xuat-phat.png)

Game có sẵn [10 câu STEM mẫu](assets/stem.json) và chạy ngoại tuyến.

![Màn đua Xe đua “Thông thái” với ba cổng trả lời](docs/Duong-dua.png)

![Khi ẩn hình, vòng báo tiến độ chọn làn vẫn hoạt động](docs/An-camera.png)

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

Cả hai bản mở bộ đề và cài đặt của STEM Racer từ cùng thư mục dữ liệu. Mở lại game để đọc thay đổi vừa lưu từ bản kia. Tránh sửa đồng thời một bộ đề ở hai cửa sổ. Gỡ từng bản vẫn giữ dữ liệu cá nhân. Trong trình soạn, **Tạo bộ mới** hoặc **Bộ mẫu** thay bản nháp. Game chỉ thay bộ đề đã lưu khi bạn chọn **Lưu và chơi**.

## Biên dịch

Game dùng C++20, SDL3 và Dear ImGui. Thư viện đi kèm trong `vendor`. Trên Linux với GCC 13 trở lên, dùng GNU Make. Chọn `EDITION=keys` cho Bàn phím và `EDITION=gestures` cho Cử chỉ (mặc định).

```sh
make -j4 EDITION=keys test
make -j4 EDITION=gestures test
./build/linux-keys/Xe-dua-Thong-thai
./build/linux/Xe-dua-Thong-thai
```

Bản Linux phát hành dùng Zig 0.14.1 làm trình điều khiển Clang cho glibc 2.34 trở lên. Bản Windows dùng LLVM-MinGW UCRT 20251216. Thêm thư mục `bin` của LLVM-MinGW vào PATH trước khi biên dịch.

```sh
for edition in keys gestures; do
    make -j4 EDITION="$edition" PLATFORM=windows
    make -j4 EDITION="$edition" PLATFORM=portable CXX="zig c++ -target x86_64-linux-gnu.2.34 -mcpu=baseline" LINKFLAGS="-s -Wl,--gc-sections"
done
```

## Đóng gói

Bộ cài dùng NSIS 3.11 trở lên với hỗ trợ `amd64-unicode`. Đặt `makensis` trong PATH. Sau khi biên dịch hai bản Windows, chạy `bash scripts/installer.sh keys` hoặc `bash scripts/installer.sh gestures` để tạo riêng từng bộ cài.

Khi đã biên dịch cả hai bản trên cả hai nền tảng, chạy `bash scripts/package.sh --installer` để tạo hai bộ cài, các gói giải nén, mã nguồn và tệp SHA-256 trong `release`. Bỏ `--installer` nếu chỉ cần các gói nén.

## Kiểm tra

Dùng `bash tests/webcam.sh` trên Linux để kiểm tra quyền camera, mất kết nối, chuyển đổi định dạng và giải mã MJPEG với thiết bị mô phỏng. `--self-test` của bản Cử chỉ nạp hai mô hình, xử lý khung hình trống, thử các tọa độ khớp tay dựng sẵn, kiểm tra từng làn, cử chỉ lặp lại, mất dấu người chơi, đảo hướng, ẩn video, bỏ qua phần thử và khóa phím chọn làn. Trường hợp giơ hai tay để thử làn giữa được kiểm tra cả ở đầu và cuối lượt thử. Hai bài kiểm tra này không mở webcam vật lý.

Tham số `--self-test` mở cửa sổ ẩn, dùng thư mục tạm và kiểm tra menu chính, cài đặt, luồng chơi, camera, góc chiếu khi đổi làn, trình soạn câu hỏi, lưu dữ liệu và âm thanh. Có thể thêm tên thư mục để lưu ảnh BMP. Đặt `STEM_TEST_GPU=1` để SDL chọn trình kết xuất thay cho chế độ phần mềm. Các bài kiểm tra bao gồm giới hạn và trộn câu trên bộ 137 mục, đếm ngược ở nhiều tần số khung hình, chấm điểm, trao cúp, bỏ qua hoạt cảnh, nhập và xuất tệp JSON, hủy thao tác và xác nhận ghi đè.

Chạy `bash scripts/demo.sh --highlights` để quay lượt một câu từ lúc xuất phát đến lễ trao cúp và mở trình soạn, hoặc `bash scripts/demo.sh --menu` để quay riêng menu. Bỏ tham số để quay cả lượt đua mẫu. Script dùng bản Linux portable và FFmpeg, xuất video 60 hình/giây và in đường dẫn tới các khung hình tạm. Cần khoảng 4 GB trống cho bản ngắn hoặc 14 GB cho bản đầy đủ.

## Kết cấu

- `home.cpp` vẽ menu chính và điều khiển hiệu ứng ánh sáng quanh xe 3D. `menu.cpp` quản lý cài đặt, tạm dừng và kết quả.
- `celebration.cpp` dựng đèn xuất phát và lễ trao cúp. `finish_line.cpp` chiếu cổng đích và vạch ca-rô theo camera. `metro.cpp` và `traffic.cpp` dựng tàu, cầu cạn, drone và taxi bay.
- `race.cpp` quản lý thời gian, tính điểm và chuyển câu.
- `storage.cpp` kiểm tra JSON và ghi qua tệp tạm. `question_files.cpp` nhận kết quả chọn tệp qua hàng đợi SDL. `editor.cpp` tách bản nháp và dữ liệu đã lưu.
- `camera.h` chiếu tọa độ trong không gian lên màn hình. `race.cpp` cập nhật quãng đường, tốc độ và độ trễ của camera khi xe đổi làn.
- `road.cpp`, `campus.cpp` và `track.cpp` dựng mặt đường, dải phân cách, công trình hai bên đường và cổng đáp án. Cảnh xa dùng hình bầu trời. Cây và bụi hoa là các ảnh có nền trong suốt đặt ở nhiều vị trí trong không gian, tạo bằng `scripts/greenery.cpp`.
- `kart.cpp` dựng xe, bánh và tài xế bằng lưới tam giác. `wing.cpp` chiếu logo theo góc xoay của cánh gió. `fabric.cpp` và `fabric.h` tạo chuyển động của cờ và vải áo. Ảnh xe cũ dùng cho biểu tượng cửa sổ và màn kết quả khi chưa đạt cúp.
- `devices.cpp` tổng hợp tín hiệu stereo và chuẩn bị nhạc trao cúp trong lúc chơi.
- [Nhận diện cử chỉ](docs/detector.md) dùng SDL3, MediaPipe và ONNX Runtime cục bộ. Ảnh chỉ xử lý trong RAM.
- `main.cpp` giới hạn 60 FPS ở menu chính và khi chơi, giảm tần suất vẽ khi mở hộp thoại và ngừng vẽ khi thu nhỏ hoặc mất tiêu điểm. Trình biên tập dùng chung bộ đệm hình ảnh. Kết quả thực tế phụ thuộc phần cứng và trình điều khiển.
- Hình ảnh đã biên dịch sẵn trong `assets/art`. Để thay đổi đồ họa vector, có thể chạy lại `scripts/art.cjs`, `scripts/showroom.cjs`, `scripts/finish.cjs`, `scripts/podium.cjs` và `scripts/trophy.cjs` với Node.js và `@resvg/resvg-js` 2.6.2. Biểu trưng trong `scripts/brand.svg` được vẽ lại theo mẫu PY Talents. Phiên bản gọn trên áo dùng chữ PY. Logo ở đuôi xe có nhiều độ phân giải để hạn chế răng cưa.

## Thành phần đi kèm

- [MediaPipe Person Detector, Pose Estimation và ONNX Runtime 1.20.1](docs/detector.md) với giấy phép Apache 2.0 cho hai mô hình và MIT cho ONNX Runtime.
- [SDL3](https://github.com/libsdl-org/SDL/releases/tag/release-3.2.30) cấp tiêu đề và thư viện Windows. Thư viện Linux được lấy từ [ppy.SDL3-CS 2025.1205.0](https://www.nuget.org/packages/ppy.SDL3-CS/2025.1205.0).
- [Dear ImGui 1.92.5](https://github.com/ocornut/imgui/releases/tag/v1.92.5), [nlohmann/json 3.12.0](https://github.com/nlohmann/json), [stb_image](https://github.com/nothings/stb).
- Nunito và Exo 2 từ Google Fonts, SIL OFL. Giấy phép thành phần trong `assets/licenses`.
