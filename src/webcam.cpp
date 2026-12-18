#include "webcam.h"
#include "stb_image.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>

namespace {
constexpr const char* denied = "Camera bị từ chối quyền truy cập. Hãy cho phép ứng dụng dùng camera rồi thử lại.";
constexpr const char* missing = "Không tìm thấy camera. Hãy kiểm tra kết nối rồi thử lại.";
constexpr const char* lost = "Camera đã ngắt kết nối. Hãy cắm lại và chọn camera.";
constexpr int maxPixels = 1920 * 1080;

bool fits(int w, int h) {
    return w > 0 && h > 0 && w <= 2048 && h <= 2048 && w*h <= maxPixels;
}

// Prefer a responsive native stream over a larger, slower one. USB cameras
// often offer 720p at 30 Hz only as MJPEG, but 5–10 Hz uncompressed.
double cost(const SDL_CameraSpec& s) {
    double hz = s.framerate_denominator > 0
        ? double(s.framerate_numerator)/s.framerate_denominator : 0;
    double rate = hz <= 0 ? 100 : hz > 30.1 ? 250 + (hz-30)*6 : (30-hz)*28;
    int w=std::max(s.width,s.height), h=std::min(s.width,s.height);
    double size = std::abs(w-640)*.4 + std::abs(h-480)*.6;
    return size + rate + (s.format == SDL_PIXELFORMAT_MJPG ? 180 : 0);
}

struct Frame {
    SDL_Camera* camera;
    SDL_Surface* surface;
    bool locked = false;
    ~Frame() {
        if(locked) SDL_UnlockSurface(surface);
        if(surface) SDL_ReleaseCameraFrame(camera,surface);
    }
};

// Some UVC cameras send abbreviated baseline JPEG frames. They assume
// the standard DC/AC tables from ITU-T T.81 Annex K, Tables K.3–K.6.
// Without them stb_image can silently return a uniform gray frame.
constexpr unsigned char huffman[] = {
    0xff,0xc4,0x00,0x1f,0x00,0x00,0x01,0x05,0x01,0x01,0x01,0x01,0x01,0x01,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,
    0x0b,0xff,0xc4,0x00,0xb5,0x10,0x00,0x02,0x01,0x03,0x03,0x02,0x04,0x03,0x05,0x05,
    0x04,0x04,0x00,0x00,0x01,0x7d,0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,
    0x41,0x06,0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,0x23,0x42,
    0xb1,0xc1,0x15,0x52,0xd1,0xf0,0x24,0x33,0x62,0x72,0x82,0x09,0x0a,0x16,0x17,0x18,
    0x19,0x1a,0x25,0x26,0x27,0x28,0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,
    0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,
    0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x83,
    0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,
    0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,
    0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,
    0xd7,0xd8,0xd9,0xda,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,
    0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,0xff,0xc4,0x00,0x1f,0x01,0x00,0x03,0x01,
    0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x02,
    0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0xff,0xc4,0x00,0xb5,0x11,0x00,0x02,
    0x01,0x02,0x04,0x04,0x03,0x04,0x07,0x05,0x04,0x04,0x00,0x01,0x02,0x77,0x00,0x01,
    0x02,0x03,0x11,0x04,0x05,0x21,0x31,0x06,0x12,0x41,0x51,0x07,0x61,0x71,0x13,0x22,
    0x32,0x81,0x08,0x14,0x42,0x91,0xa1,0xb1,0xc1,0x09,0x23,0x33,0x52,0xf0,0x15,0x62,
    0x72,0xd1,0x0a,0x16,0x24,0x34,0xe1,0x25,0xf1,0x17,0x18,0x19,0x1a,0x26,0x27,0x28,
    0x29,0x2a,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,
    0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,
    0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,
    0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,
    0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,
    0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe2,0xe3,
    0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,
};

int missingTables(const unsigned char* p,int n) {
    if(n<4 || p[0]!=0xff || p[1]!=0xd8) return 0;
    bool baseline=false;
    for(int i=2;i<n-3;) {
        int start=i;
        if(p[i++]!=0xff) break;
        while(i<n && p[i]==0xff) ++i;
        if(i>=n-2) break;
        int marker=p[i++];
        if(marker==0xc4) return 0; // Keep the camera's own tables.
        if(marker==0xc0) baseline=true;
        if(marker==0xda) return baseline ? start : 0;
        int length=256*p[i]+p[i+1];
        if(length<2 || length>n-i) break;
        i+=length;
    }
    return 0;
}

// A camera owns its surfaces. Copy or convert before handing them back;
// in particular a pitch can include padding even for native RGB24.
bool convert(SDL_Surface& src, std::vector<unsigned char>& rgb) {
    const int w=src.w,h=src.h;
    if(!fits(w,h) || !src.pixels || !src.pitch) return false;
    const auto* pixels=static_cast<const unsigned char*>(src.pixels);
    const size_t bytes=size_t(w)*h*3;
    if(src.format == SDL_PIXELFORMAT_MJPG) {
        // SDL defines MJPG pitch as the compressed frame's byte count.
        // Validate dimensions before asking the decoder to allocate memory.
        int jw=0,jh=0;
        if(src.pitch<4 || src.pitch>12*1024*1024 ||
           !stbi_info_from_memory(pixels,src.pitch,&jw,&jh,nullptr) || jw!=w || jh!=h)
            return false;
        int size=src.pitch;
        std::vector<unsigned char> repaired;
        if(int cut=missingTables(pixels,size)) {
            repaired.reserve(size+sizeof(huffman));
            repaired.insert(repaired.end(),pixels,pixels+cut);
            repaired.insert(repaired.end(),huffman,huffman+sizeof(huffman));
            repaired.insert(repaired.end(),pixels+cut,pixels+size);
            pixels=repaired.data();
            size=int(repaired.size());
        }
        std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> decoded(
            stbi_load_from_memory(pixels,size,&jw,&jh,nullptr,3),stbi_image_free);
        if(!decoded || jw!=w || jh!=h) return false;
        rgb.assign(decoded.get(),decoded.get()+bytes);
        return true;
    }

    const int stride=w*3;
    const int minPitch=w*std::max(1,int(SDL_BYTESPERPIXEL(src.format)));
    if(std::abs(static_cast<long long>(src.pitch)) < minPitch) return false;
    rgb.resize(bytes);
    if(src.format == SDL_PIXELFORMAT_RGB24) {
        if(src.pitch == stride) std::memcpy(rgb.data(),pixels,bytes);
        else for(int y=0;y<h;++y)
            std::memcpy(rgb.data()+y*stride,pixels+std::ptrdiff_t(y)*src.pitch,stride);
        return true;
    }
    auto space=SDL_GetSurfaceColorspace(&src);
    return SDL_ConvertPixelsAndColorspace(w,h,src.format,space,0,pixels,src.pitch,
               SDL_PIXELFORMAT_RGB24,SDL_COLORSPACE_SRGB,0,rgb.data(),stride)
        || SDL_ConvertPixels(w,h,src.format,pixels,src.pitch,
               SDL_PIXELFORMAT_RGB24,rgb.data(),stride);
}
}

Webcam::~Webcam() {
    if(initialized && SDL_WasInit(SDL_INIT_CAMERA)) {
        close();
        SDL_QuitSubSystem(SDL_INIT_CAMERA);
    }
}

bool Webcam::initialize() {
    if(!initialized) initialized=SDL_InitSubSystem(SDL_INIT_CAMERA);
    if(!initialized) error="Không thể khởi tạo camera. Hãy kiểm tra thiết bị và quyền truy cập.";
    return initialized;
}

std::vector<CameraChoice> Webcam::list() {
    std::vector<CameraChoice> choices;
    error.clear();
    if(!initialize()) return choices;
    int count=0;
    std::unique_ptr<SDL_CameraID,decltype(&SDL_free)> devices(SDL_GetCameras(&count),SDL_free);
    if(devices) {
        for(int i=0;i<count;++i) {
            SDL_CameraID id=devices.get()[i];
            const char* name=SDL_GetCameraName(id);
            choices.push_back({id,name && *name ? name : "Camera "+std::to_string(i+1)});
        }
    }
    if(choices.empty()) error=missing;
    return choices;
}

bool Webcam::open(SDL_CameraID id) {
    close();
    error.clear();
    if(!initialize()) return false;
    if(!id) {
        auto choices=list();
        if(choices.empty()) return false;
        id=choices.front().id;
    }

    int count=0;
    SDL_CameraSpec** formats=SDL_GetCameraSupportedFormats(id,&count);
    const SDL_CameraSpec* best=nullptr;
    const SDL_CameraSpec* raw=nullptr;
    for(int i=0;formats && i<count;++i) {
        const auto* s=formats[i];
        if(!fits(s->width,s->height) || s->format==SDL_PIXELFORMAT_UNKNOWN ||
           s->format==SDL_PIXELFORMAT_EXTERNAL_OES || SDL_ISPIXELFORMAT_INDEXED(s->format))
            continue;
        if(!best || cost(*s)<cost(*best)) best=s;
        if(s->format!=SDL_PIXELFORMAT_MJPG && (!raw || cost(*s)<cost(*raw))) raw=s;
    }
    // Some virtual cameras don't enumerate any modes. Let SDL negotiate
    // and scale those devices instead of accepting an unbounded default.
    const SDL_CameraSpec request{SDL_PIXELFORMAT_RGB24,SDL_COLORSPACE_SRGB,640,480,30,1};
    camera=SDL_OpenCamera(id,best?best:&request);
    if(!camera && raw && best!=raw) camera=SDL_OpenCamera(id,raw);
    SDL_free(formats);
    if(!camera) {
        error="Không mở được camera. Hãy đóng ứng dụng khác đang dùng camera và kiểm tra quyền truy cập.";
        return false;
    }
    current=id;
    if(SDL_GetCameraPermissionState(camera)<0) fail(denied);
    return camera!=nullptr;
}

void Webcam::event(const SDL_Event& e) {
    // SDL can deliver blank frames indefinitely after a hot unplug.
    if(!camera) return;
    if(e.type==SDL_EVENT_CAMERA_DEVICE_REMOVED && e.cdevice.which==current) fail(lost);
    if(e.type==SDL_EVENT_CAMERA_DEVICE_DENIED && e.cdevice.which==current &&
       SDL_GetCameraPermissionState(camera)<0) fail(denied);
}

bool Webcam::poll(std::vector<unsigned char>& rgb,int& width,int& height) {
    if(!camera) return false;
    const int permission=SDL_GetCameraPermissionState(camera);
    if(permission<0) { fail(denied); return false; }
    if(permission==0) return false;
    Uint64 now=SDL_GetTicksNS();
    if(now<nextCapture) return false;
    if(!lastGood) lastGood=now;

    bool received=false;
    {
        Frame frame{camera,SDL_AcquireCameraFrame(camera,nullptr)};
        if(frame.surface) {
            received=true;
            // Keep latency low after a slow display frame or a paused menu.
            for(int i=0;i<4;++i) {
                auto* newer=SDL_AcquireCameraFrame(camera,nullptr);
                if(!newer) break;
                SDL_ReleaseCameraFrame(camera,frame.surface);
                frame.surface=newer;
            }
            auto* surface=frame.surface;
            if((!SDL_MUSTLOCK(surface) || (frame.locked=SDL_LockSurface(surface)))
               && convert(*surface,rgb)) {
                width=surface->w;
                height=surface->h;
                lastGood=now;
                // Cap work even on 60/120 Hz devices without waiting for I/O.
                constexpr Uint64 period=SDL_NS_PER_SECOND/20;
                nextCapture=std::max(nextCapture+period,now+period*3/4);
                return true;
            }
        }
    }
    if(now-lastGood>SDL_SECONDS_TO_NS(5))
        fail(received ? "Không đọc được hình ảnh. Hãy chọn camera khác." :
                        "Camera không gửi hình ảnh. Hãy kiểm tra kết nối rồi thử lại.");
    return false;
}

void Webcam::fail(const char* message) {
    close();
    error=message;
}

void Webcam::close() {
    if(camera) SDL_CloseCamera(camera);
    camera=nullptr;
    current=0;
    lastGood=nextCapture=0;
}
