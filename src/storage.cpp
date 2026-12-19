#include "race.h"
#include "json.hpp"
#include <fstream>
#include <cstdio>
#include <random>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace storage {
using nlohmann::json;
using std::runtime_error;
string utf8(const fs::path& path) {
    auto u=path.u8string();
    return string(u.begin(),u.end());
}
static string trim(const string& s) {
    auto begin=s.find_first_not_of(" \t\r\n");
    return begin==string::npos ? "" : s.substr(begin,s.find_last_not_of(" \t\r\n")-begin+1);
}
static int length(const string& s) {
    return std::count_if(s.begin(),s.end(),[](unsigned char c){return (c&192)!=128;});
}
static bool controlChars(const string& s) {
    return std::any_of(s.begin(),s.end(),[](unsigned char x){return x<32 || x==127;});
}
string error(const Question& q) {
    if(trim(q.text).empty()) return "Hãy nhập nội dung câu hỏi.";
    if(length(q.text)>120 || controlChars(q.text)) return "Câu hỏi tối đa 120 ký tự trên một dòng.";
    if(q.key<0 || q.key>2) return "Chọn đáp án đúng A, B hoặc C.";
    for(int i=0;i<3;++i) {
        auto s=trim(q.answers[i]);
        if(s.empty()) return "Hãy nhập đủ ba đáp án.";
        if(length(q.answers[i])>40 || controlChars(q.answers[i])) return "Mỗi đáp án tối đa 40 ký tự trên một dòng.";
        for(int j=0;j<i;++j) if(s==trim(q.answers[j])) return "Các đáp án phải khác nhau.";
    }
    return {};
}
static json read(const fs::path& path) {
    std::error_code ec;
    if(!fs::is_regular_file(path,ec)) throw runtime_error("Không tìm thấy tệp dữ liệu.");
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    const std::streamoff bytes=file.tellg();
    if(bytes<0) throw runtime_error("Không đọc được tệp.");
    if(bytes>1024*1024) throw runtime_error("Tệp lớn hơn 1 MB.");
    // Bound the actual read as well as the initial size check. Stop before
    // building a large tree from a deeply nested or unusually dense file.
    string input(static_cast<size_t>(bytes),'\0');
    file.seekg(0);
    if(!file.read(input.data(),bytes) || file.peek()!=std::char_traits<char>::eof())
        throw runtime_error("Không thể đọc hết tệp. Hãy thử lại.");
    int events=0;
    auto limit=[&](int depth,json::parse_event_t,json&) {
        if(depth>6 || ++events>maxQuestions*24)
            throw runtime_error("Cấu trúc dữ liệu quá phức tạp cho bộ câu hỏi.");
        return true;
    };
    auto value=json::parse(input,limit,false);
    if(value.is_discarded()) throw runtime_error("Dữ liệu JSON không hợp lệ.");
    return value;
}
static void save(const fs::path& path,const json& value) {
    string contents;
    try { contents=value.dump(2)+'\n'; }
    catch(const json::exception&) { throw runtime_error("Nội dung cần dùng mã hóa UTF-8."); }
    // Exclusive creation in the destination directory prevents following a
    // pre-existing symlink or truncating someone else's .tmp file. Do not
    // remove anything unless this call created the temporary file.
    std::random_device random;
    for(int attempt=0;attempt<8;attempt++) {
        auto temp=path.parent_path()/(".stem-"+std::to_string(random())+"-"+std::to_string(random())+".tmp");
#ifdef _WIN32
        HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE) {
            if(GetLastError()==ERROR_FILE_EXISTS) continue;
            break;
        }
        DWORD written=0;
        bool ok=WriteFile(file,contents.data(),static_cast<DWORD>(contents.size()),&written,nullptr)
             && written==contents.size() && FlushFileBuffers(file);
        if(!CloseHandle(file)) ok=false;
        if(ok && MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            return;
        DeleteFileW(temp.c_str());
#else
        int fd=::open(temp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
        if(fd<0) {
            if(errno==EEXIST) continue;
            break;
        }
        size_t written=0;
        while(written<contents.size()) {
            auto n=::write(fd,contents.data()+written,contents.size()-written);
            if(n<0 && errno==EINTR) continue;
            if(n<=0) break;
            written+=size_t(n);
        }
        bool ok=written==contents.size() && ::fsync(fd)==0;
        if(::close(fd)!=0) ok=false;
        if(ok && ::rename(temp.c_str(),path.c_str())==0) return;
        ::unlink(temp.c_str());
#endif
        break;
    }
    throw runtime_error("Không thể lưu. Hãy kiểm tra quyền ghi và dung lượng đĩa.");
}
Deck load(const fs::path& path) {
    auto data=read(path);
    if(!data.is_array() || data.empty() || data.size()>maxQuestions)
        throw runtime_error("Cần một danh sách có từ 1 đến 200 câu.");
    Deck result;
    for(auto& item:data) {
        string prefix="Câu "+std::to_string(result.size()+1)+" – ";
        try {
            const auto& choices=item.at("answers");
            auto key=item.at("correct").get<string>();
            if(!choices.is_array() || choices.size()!=3 || key.size()!=1)
                throw runtime_error(prefix+"Cần ba đáp án và một chữ cái A, B hoặc C.");
            Question q{item.at("question").get<string>(),choices.get<std::array<string,3>>(),key[0]-'A'};
            auto msg=error(q);
            if(!msg.empty()) throw runtime_error(prefix+msg);
            result.push_back(q);
        } catch(const json::exception&) {
            throw runtime_error(prefix+"Kiểm tra các trường question, answers, correct.");
        }
    }
    return result;
}
void write(const fs::path& path,const Deck& deck) {
    if(deck.empty() || deck.size()>maxQuestions) throw runtime_error("Cần từ 1 đến 200 câu.");
    json data=json::array();
    for(auto q:deck) {
        auto msg=error(q);
        if(!msg.empty()) throw runtime_error(msg);
        for(auto& a:q.answers) a=trim(a);
        data.push_back({{"question",trim(q.text)},{"answers",q.answers},{"correct",string(1,'A'+q.key)}});
    }
    save(path,data);
}
void write(const fs::path& path,Options o) {
    save(path,{{"seconds",o.seconds},{"audio",o.audio},{"shuffle",o.shuffle},{"count",o.count},
               {"showCamera",o.showCamera},{"reverseCamera",o.reverseCamera},{"camera",o.camera}});
}
void write(const fs::path& path,const DrawHistory& history) {
    save(path,{{"deck",history.deckId},{"cycle",history.cycle},{"previous",history.previous}});
}
DrawHistory history(const fs::path& path,const Deck& deck) {
    // A stable, order-sensitive fingerprint invalidates indices after edits
    // or imports, even for two decks with the same number of questions.
    std::uint64_t id=14695981039346656037ULL;
    auto add=[&](const string& s) {
        for(unsigned char c:s) id=(id^c)*1099511628211ULL;
        id*=1099511628211ULL;
    };
    for(const auto& q:deck) {
        add(q.text);
        for(const auto& answer:q.answers) add(answer);
        id=(id^std::uint64_t(q.key+1))*1099511628211ULL;
    }
    DrawHistory empty{id,int(deck.size()),{},{}};
    try {
        auto data=read(path);
        if(data.at("deck")!=id) return empty;
        auto result=empty;
        auto indices=[&](const json& list,std::vector<int>& out){
            if(!list.is_array() || list.size()>deck.size()) return false;
            std::vector<bool> seen(deck.size());
            for(const auto& item:list) {
                if(!item.is_number_integer() || item<0 || item>=deck.size()) return false;
                int i=item.get<int>();
                if(seen[i]) return false;
                seen[i]=true;
                out.push_back(i);
            }
            return true;
        };
        if(!indices(data.at("cycle"),result.cycle) || result.cycle.size()>=deck.size() ||
           !indices(data.at("previous"),result.previous) || result.previous.empty()) return empty;
        return result;
    } catch(...) {return empty;}
}
Options settings(const fs::path& path) {
    try {
        auto data=read(path);
        int sec=data.at("seconds");
        if(sec!=10 && sec!=15 && sec!=30 && sec!=60) return {};
        Options o{sec,data.at("audio"),data.at("shuffle")};
        auto n=data.find("count");
        if(n!=data.end() && n->is_number_integer() && *n>0 && *n<=maxQuestions)
            o.count=n->get<int>();
        if(data["showCamera"].is_boolean()) o.showCamera=data["showCamera"];
        if(data["reverseCamera"].is_boolean()) o.reverseCamera=data["reverseCamera"];
        if(data["camera"].is_string()) o.camera=data["camera"].get<string>();
        return o;
    } catch(...) { return {}; }
}
}
