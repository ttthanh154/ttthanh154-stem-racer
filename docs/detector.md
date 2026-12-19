# Nhận diện cử chỉ trong Xe đua “Thông thái”

Mỗi lượt dành cho một người chơi. Hình ảnh được xử lý trên máy trong RAM. Trò chơi không lưu ảnh hay gửi video qua mạng. ONNX Runtime tắt telemetry. Tên camera cùng tùy chọn ẩn và đảo hình được lưu trong options.json.

## Khóa học viên trong một phiên camera

Game khóa tự động sau ít nhất ba quan sát ổn định trong tối thiểu 150 mili giây ở giữa hình. Giáo viên có thể bấm vào phần thân trên của học viên trong hình xem thử. Tọa độ chuột được chuyển về ảnh camera gốc, bao gồm phần đệm và chế độ gương. Việc chọn lại hủy các kết quả còn chờ từ lần khóa trước.

Khi có nhiều người, game so sánh vị trí, kích thước ước lượng và hai mẫu màu trên áo. Các mẫu chỉ tồn tại trong RAM của phiên camera. Game không ghi khuôn mặt hay lưu hồ sơ nhận dạng. Nếu bị che hoặc có hai ứng viên tương đương, game bỏ qua quan sát. Khi mất dấu liên tục 2,5 giây, cần chọn lại bằng phím **R** hoặc bấm vào người chơi trên màn xem thử. Tắt camera, tạm dừng hay đổi thiết bị sẽ kết thúc phiên khóa.

Nên đặt camera ngang tầm học viên. Tránh để người khác đứng sát ngay sau lưng hoặc đi cắt ngang, nhất là khi mặc đồng phục giống nhau. Khóa dựa trên tín hiệu hình ảnh có thể nhầm nếu nhiều người che nhau ở cùng vị trí.


webcam.cpp lấy tối đa khoảng 20 ảnh mỗi giây qua SDL3. tracker.cpp giữ một khung hình đang xử lý và tối đa một khung chờ mới nhất trên luồng riêng. CPU dùng tối đa hai luồng tính toán cho mỗi phiên ONNX và không chờ bằng vòng lặp liên tục. Tắt xem trước sẽ giải phóng texture video và bỏ qua bước tải ảnh lên GPU.

detector.cpp tìm người, ưu tiên người gần vị trí trước và lấy vùng ảnh có khoảng trống trên đầu. Mô hình thứ hai trả về vị trí mũi, vai, khuỷu tay và cổ tay. Game đo khoảng cách theo bề ngang hai vai bằng pixel ảnh gốc để tránh sai lệch khi đổi tỉ lệ camera. Game lật hình xem trước như gương. Tùy chọn đảo trái và phải thay đổi đồng thời khung hình và cách gán hai làn ngoài.

Khi ảnh có độ tương phản thấp, game dùng phân bố độ sáng để điều chỉnh ảnh đầu vào của hai mô hình trong bước thu phóng. Hình xem trước giữ nguyên màu. Nếu mất dấu, game dừng nhận cử chỉ cho đến khi thấy lại đúng mục tiêu. Mô hình tư thế vẫn phải tìm các khớp từ ảnh hiện tại.

Nếu mất dấu người trên khung ngang, mỗi khung hình mới thử thêm một vùng phóng to, tại hai mức phóng đại quanh vị trí dự kiến hoặc ở các làn khác. Trường hợp chỉ khoanh được một vùng rất nhỏ quanh mặt, game tìm lại phần thân quanh vị trí đó để thấy cả hai tay khi hạ xuống. Nếu hai vai bị đảo hoặc quá sát nhau dù mũi và vai đều rõ, game lấy mẫu lại phần thân với độ phân giải ngang cao hơn. Mọi khớp đều được đổi về tọa độ ảnh camera trước khi xét động tác. Hai cổ tay gần như trùng nhau khi một cổ tay mờ sẽ chưa đủ để chọn làn giữa.

gestures.cpp nhận hai tay giơ cao hoặc một tay dang ngang với tay còn lại hạ xuống. Góc dang tay được tính theo độ vươn thực tế từ vai đến cổ tay để người có vai hẹp vẫn có thể đưa tay hơi chếch. Tay chọn làn cần có cả khuỷu và cổ tay. Khi một khớp hơi mờ, game kiểm tra thêm độ tin cậy của khớp còn lại và hướng cánh tay. Cổ tay đang thả có thể nằm ngoài khung nếu vẫn thấy khuỷu tay hạ xuống. Cổ tay thả sát thân, thấy rõ, cũng giúp nhận biết tay nghỉ khi khuỷu tay khó thấy. Với khoảng cách hai vai dưới 16 điểm ảnh, game đòi hỏi cả hai vai và mũi có độ tin cậy cao hơn. Khi mô hình đảo hai vai, chỉ tư thế giơ cả hai tay rõ ràng ở hai bên đầu mới được phép chọn làn giữa. Chỉ động tác tay quyết định làn.

Màn **Thử camera** hiển thị làn theo tư thế hiện tại. Các dấu tích chỉ ghi nhận những làn đã giữ đủ 0,5 giây trong lượt thử này. Lặp lại cùng một động tác chỉ được tính một lần. Khi đổi thiết bị, đảo hướng hoặc chọn **Thử lại**, trò chơi xóa kết quả thử. Ẩn video vẫn giữ các dấu tích và hiển thị làn.

Trong cả lượt thử và cuộc đua, người chơi hạ tay ít nhất 0,12 giây giữa hai động tác. Sau khi đã thử đủ ba làn, người chơi cần hạ tay rồi giơ lại cả hai tay trong 1 giây để xuất phát bằng cử chỉ. Giữ nguyên động tác thử làn giữa sẽ không kích hoạt đếm ngược. Khi kết nối lại giữa cuộc đua, có thể tiếp tục ngay bằng cách giơ hai tay trong 1 giây hoặc bấm **Tiếp tục**.

Game đo bằng thời gian thu ảnh. Nếu tư thế tạm thời chưa rõ, vòng giữ dừng tối đa 160 mili giây. Khoảng này không cộng thời gian hay chốt đáp án. Chỉ tiếp tục khi thấy lại đúng tư thế kịp thời. Mất người, hạ tay hoặc chuyển làn sẽ hủy tiến độ cũ ngay. Dang ngang cả hai tay không chọn làn. Khung trùng không cộng thời gian. Nếu hình bị trễ hơn 350 mili giây, game hủy tiến độ giữ hiện tại và chờ khung mới. Khi ngắt thiết bị, game yêu cầu kết nối lại trước khi tiếp tục.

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
