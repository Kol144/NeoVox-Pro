#include "Presets/Files.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace nv {
namespace fs=std::filesystem;
namespace {
bool regular(const fs::path& path) {
    std::error_code e;
    return fs::is_regular_file(fs::symlink_status(path,e)) && !e;
}
bool makeFolder(const fs::path& path) {
    std::error_code ec;
    fs::create_directories(path,ec);
    return !ec && fs::is_directory(fs::symlink_status(path,ec)) && !ec;
}
bool publish(const fs::path& from,const fs::path& to,bool replace) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0))!=0;
#else
    if(replace) return ::rename(from.c_str(),to.c_str())==0;
    if(::link(from.c_str(),to.c_str())!=0) return false;
    return ::unlink(from.c_str())==0;
#endif
}
}
bool Files::validName(const Path& stem) {
    if(stem.empty() || stem.has_parent_path() || stem.has_root_path()) return false;
    std::u8string s;
    try { s=stem.u8string(); }
    catch(const fs::filesystem_error&) { return false; }
    if(s.size()>120 || s.front()==u8'.' || s.front()==u8' ' || s.back()==u8'.' || s.back()==u8' ') return false;
    for(auto ch:s) if(ch<32 || std::u8string_view(u8"<>:\"/\\|?*").find(ch)!=std::u8string_view::npos) return false;
    // Win32 also recognizes device aliases before a file extension,
    // with padding spaces and with the superscript digits 1, 2 and 3.
    s=s.substr(0,s.find(u8'.'));
    while(!s.empty() && s.back()==u8' ') s.pop_back();
    for(auto& c:s) if(c>=u8'a' && c<=u8'z') c-=32;
    if(s==u8"CON" || s==u8"PRN" || s==u8"AUX" || s==u8"NUL" || s==u8"CONIN$" || s==u8"CONOUT$") return false;
    if(s.starts_with(u8"COM")||s.starts_with(u8"LPT")) {
        const auto suffix=std::u8string_view(s).substr(3);
        if((suffix.size()==1 && suffix[0]>=u8'0' && suffix[0]<=u8'9') ||
           suffix==u8"¹" || suffix==u8"²" || suffix==u8"³") return false;
    }
    return true;
}
bool Files::read(const Path& path,Session& out,bool preset) {
    std::error_code ec;
    if(!validName(path.stem()) || !regular(path)) return false;
    auto size=fs::file_size(path,ec);
    if(ec || size>codec::limit || size<codec::headerSize) return false;
    std::ifstream input(path,std::ios::binary);
    codec::Packet p;
    p.size=size_t(size);
    if(!input.read(reinterpret_cast<char*>(p.bytes.data()),std::streamsize(p.size))) return false;
    if(input.peek()!=std::char_traits<char>::eof()) return false;
    return codec::decode(p.data(),out,preset);
}

bool Files::write(const Path& path,const Session& s,bool replace,bool preset) {
    if(path.empty() || !validName(path.stem()) || (preset && path.extension()!=".nvx")) return false;
    std::error_code ec;
    if(fs::exists(path,ec) && (!replace || !regular(path))) return false;
    const auto packet=codec::encode(s,preset);
    static std::atomic<uint32_t> counter{};
    auto tmp=path;
#ifdef _WIN32
    tmp+=".tmp-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(counter++);
    auto handle=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(handle==INVALID_HANDLE_VALUE) return false;
    DWORD bytes=0;
    bool ok=WriteFile(handle,packet.bytes.data(),DWORD(packet.size),&bytes,nullptr) && bytes==packet.size;
    if(!CloseHandle(handle)) ok=false;
#else
    tmp+=".tmp-"+std::to_string(::getpid())+"-"+std::to_string(counter++);
    const int fd=::open(tmp.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0) return false;
    bool ok=::write(fd,packet.bytes.data(),packet.size)==ssize_t(packet.size);
    if(::close(fd)) ok=false;
#endif
    if(ok && publish(tmp,path,replace)) return true;
    fs::remove(tmp,ec);
    return false;
}

bool Files::save(const Path& name,const Settings& cfg) const {
    if(root_.empty() || !validName(name) || !makeFolder(root_/"Presets")) return false;
    // An entry that cannot be reached from the menu must not be stored.
    if(list().size()>=maxSlots) return false;
    Session s;
    s.current()=cfg;
    return write(file(name),s);
}
bool Files::load(const Path& name,Settings& cfg) const {
    if(root_.empty() || !validName(name)) return false;
    Session s;
    if(!read(file(name),s)) return false;
    cfg=s.current();
    return true;
}
bool Files::rename(const Path& name,const Path& dest) const {
    if(root_.empty() || !validName(name) || !validName(dest) || !regular(file(name))) return false;
    return publish(file(name),file(dest),false);
}
bool Files::erase(const Path& name) const {
    if(root_.empty() || !validName(name) || !regular(file(name))) return false;
    std::error_code ec;
    return fs::remove(file(name),ec) && !ec;
}
std::vector<Files::Path> Files::list() const {
    std::vector<Path> paths;
    if(root_.empty()) return paths;
    std::error_code ec;
    auto it=fs::directory_iterator(root_/"Presets",ec);
    for(;!ec && it!=fs::directory_iterator{};it.increment(ec)) {
        const auto& p=it->path();
        if(p.extension()==".nvx" && validName(p.stem()) && regular(p)) paths.push_back(p.stem());
        if(paths.size()>=maxSlots) break;
    }
    std::sort(paths.begin(),paths.end());
    return paths;
}
DisplayOptions Files::readPreferences() const {
    Session s;
    if(!root_.empty()) read(root_/"display.nvx",s,false);
    return s.ui;
}
bool Files::savePreferences(const DisplayOptions& p) const {
    if(root_.empty() || !makeFolder(root_)) return false;
    Session s;
    s.ui=p;
    return write(root_/"display.nvx",s,true,false);
}
} // namespace nv
