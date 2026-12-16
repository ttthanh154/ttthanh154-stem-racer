#include "race.h"
#include "json.hpp"
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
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
    return std::any_of(s.begin(),s.end(),[](unsigned char x){return x<32;});
}
string error(const Question& q) {
    if(trim(q.text).empty()) return "Hãy nhập nội dung câu hỏi.";
    if(length(q.text)>120 || controlChars(q.text)) return "Câu hỏi tối đa 120 ký tự trên một dòng.";
    if(q.key<0 || q.key>2) return "Chọn đáp án đúng A, B hoặc C.";
    for(int i=0;i<3;++i) {
        auto s=trim(q.answers[i]);
        if(s.empty()) return "Hãy nhập đủ ba đáp án.";
        if(length(q.answers[i])>40 || controlChars(s)) return "Mỗi đáp án tối đa 40 ký tự trên một dòng.";
        for(int j=0;j<i;++j) if(s==trim(q.answers[j])) return "Các đáp án phải khác nhau.";
    }
    return {};
}
static json read(const fs::path& path) {
    std::ifstream file(path,std::ios::binary);
    if(!file) throw runtime_error("Không đọc được tệp.");
    file.seekg(0,std::ios::end);
    if(file.tellg()>1024*1024) throw runtime_error("Tệp lớn hơn 1 MB.");
    file.seekg(0);
    auto value=json::parse(file,nullptr,false);
    if(value.is_discarded()) throw runtime_error("Tệp JSON không hợp lệ.");
    return value;
}
static void save(const fs::path& path,const json& value) {
    auto temp=path;
    temp+=".tmp";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    if(!out) throw runtime_error("Không mở được tệp để ghi.");
    out<<value.dump(2)<<'\n';
    out.close();
    if(!out) throw runtime_error("Không ghi được tệp. Hãy kiểm tra dung lượng đĩa.");
#ifdef _WIN32
    bool ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
#else
    std::error_code error;
    fs::rename(temp,path,error);
    bool ok=!error;
#endif
    if(!ok) throw runtime_error("Không thể lưu. Hãy kiểm tra quyền ghi tệp.");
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
    save(path,{{"seconds",o.seconds},{"audio",o.audio},{"eco",o.eco},{"shuffle",o.shuffle}});
}
Options settings(const fs::path& path) {
    try {
        auto data=read(path);
        int sec=data.at("seconds");
        if(sec!=10 && sec!=15 && sec!=30 && sec!=60) return {};
        return {sec,data.at("audio"),data.at("eco"),data.at("shuffle")};
    } catch(...) { return {}; }
}
}
