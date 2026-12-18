# Nhận diện cử chỉ trong Xe đua “Thông thái”

Game dành cho một người trước camera. Hình ảnh được xử lý trên máy trong RAM. Trò chơi không lưu ảnh hay gửi video qua mạng. ONNX Runtime tắt telemetry. Tên camera cùng tùy chọn ẩn và đảo hình được lưu trong options.json.

webcam.cpp lấy tối đa khoảng 20 ảnh mỗi giây qua SDL3. tracker.cpp giữ một khung hình đang xử lý và tối đa một khung chờ mới nhất trên luồng riêng. CPU dùng tối đa hai luồng tính toán cho mỗi phiên ONNX và không chờ bằng vòng lặp liên tục. Tắt xem trước sẽ giải phóng texture video và bỏ qua bước tải ảnh lên GPU.

detector.cpp tìm người, ưu tiên người gần vị trí trước và lấy vùng hình vuông có khoảng trống trên đầu. Mô hình thứ hai trả về vị trí mũi, vai, khuỷu tay và cổ tay. Game đo khoảng cách theo bề ngang hai vai bằng pixel ảnh gốc để tránh sai lệch khi đổi tỉ lệ camera. Game lật hình xem trước như gương. Tùy chọn đảo trái và phải thay đổi đồng thời khung hình và cách gán hai làn ngoài.

gestures.cpp nhận hai tay giơ cao hoặc một tay dang ngang với tay còn lại hạ xuống. Khung hình mất người, cổ tay đang giơ bị khuất, hai tay cùng dang ngang hoặc tư thế không rõ sẽ không chốt đáp án. Cổ tay đang thả có thể ở ngoài khung hình nếu vẫn thấy khuỷu tay hạ xuống. Không dùng chân hay vị trí đứng để chọn làn.

Trước khi đua, giơ hai tay trong 1 giây để bắt đầu. Trong trận, giữ động tác 0,5 giây rồi hạ cả hai tay ít nhất 0,12 giây. Game đo bằng thời gian thu ảnh. Khung trùng không cộng thời gian. Nếu hình bị trễ hơn 350 mili giây, game hủy tiến độ chọn làn và chờ khung mới. Khi ngắt thiết bị, game yêu cầu kết nối lại trước khi tiếp tục.

## Nguồn và giấy phép

- [MediaPipe Person Detector trong OpenCV Zoo](https://github.com/opencv/opencv_zoo/tree/main/models/person_detection_mediapipe), tệp [ONNX tháng 3/2023](https://media.githubusercontent.com/media/opencv/opencv_zoo/main/models/person_detection_mediapipe/person_detection_mediapipe_2023mar.onnx) nguyên bản ở `assets/models/`. Xem [Apache 2.0](../assets/licenses/MediaPipe-Person.txt).
- [MediaPipe Pose Estimation trong OpenCV Zoo](https://github.com/opencv/opencv_zoo/tree/main/models/pose_estimation_mediapipe), tệp [ONNX tháng 3/2023](https://media.githubusercontent.com/media/opencv/opencv_zoo/main/models/pose_estimation_mediapipe/pose_estimation_mediapipe_2023mar.onnx) nguyên bản ở `assets/models/`. Xem [Apache 2.0](../assets/licenses/MediaPipe-Pose.txt).
- [Microsoft.ML.OnnxRuntime 1.20.1](https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime/1.20.1) bản CPU x64, trích từ [gói NuGet](https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.20.1/microsoft.ml.onnxruntime.1.20.1.nupkg). Thư mục `vendor/onnxruntime` chứa `build/native/include/onnxruntime_c_api.h` và thư viện từ `runtimes/{linux-x64,win-x64}/native`. Xem [MIT](../assets/licenses/ONNXRuntime.txt) và [thông báo bên thứ ba](../assets/licenses/ONNXRuntime-ThirdPartyNotices.txt).

Đặt `libonnxruntime.so` trên Linux hoặc `onnxruntime.dll` trên Windows cạnh tệp thực thi. Windows cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe). Bộ nhận diện chỉ nạp thư viện qua đường dẫn tuyệt đối trong thư mục ứng dụng.

| Tệp | SHA-256 |
| --- | --- |
| `person_detection_mediapipe_2023mar.onnx` | `47fd5599d6fa17608f03e0eb0ae230baa6e597d7e8a2c8199fe00abea55a701f` |
| `pose_estimation_mediapipe_2023mar.onnx` | `9d89c599319a18fb7d2e28451a883476164543182bafca5f09eb2cf767ed2f3f` |
| `microsoft.ml.onnxruntime.1.20.1.nupkg` | `9c32108e9a1c78b090a95c2a219f244dd5f067d4caf68fb0f967103f3f20839c` |
| `libonnxruntime.so` | `a5faaf78a37590d3fe640f887620e74f6022d34550172b91ad2131bf0ad77d64` |
| `onnxruntime.dll` | `4cb41e89b8bf30578e1dd95e9c40292d61974a4bfcd666409302c4f0c5aa8ce0` |
