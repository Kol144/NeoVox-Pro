// Small offline Windows installer. No network, shell execution, host loading,
// registry changes, silent installation or replacement of an existing bundle.
#include <windows.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <stdexcept>
#include <cwchar>
#include <vector>
#include "Payload.h"

namespace {
namespace fs=std::filesystem;
using Bytes=std::span<const unsigned char>;
struct Part { WORD id; const wchar_t* name; const char* hash; };
constexpr Part files[]={
    {101,L"Contents\\x86_64-win\\NeoVox Pro.vst3",digest101},
    {102,L"Contents\\Resources\\moduleinfo.json",digest102},
    {103,L"Contents\\Resources\\ThirdPartyNotices.txt",digest103}
};
constexpr auto title=L"NeoVox Pro";
constexpr auto bundle=L"NeoVox Pro.vst3";
enum class Result { Success, Exists, Integrity, WriteError };

bool verified(Bytes bytes,const char* expected) {
    if(bytes.empty() || bytes.size()>32*1024*1024) return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
    std::array<unsigned char,32> hash{};
    const auto status=BCryptHash(alg,nullptr,0,const_cast<PUCHAR>(bytes.data()),ULONG(bytes.size()),
                                 hash.data(),ULONG(hash.size()));
    BCryptCloseAlgorithmProvider(alg,0);
    if(status<0) return false;
    constexpr char hex[]="0123456789abcdef";
    for(size_t i=0;i<hash.size();++i)
        if(expected[i*2]!=hex[hash[i]>>4] || expected[i*2+1]!=hex[hash[i]&15]) return false;
    return expected[64]==0;
}
Bytes partData(const Part& p) {
    auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(p.id),RT_RCDATA);
    if(!res) return {};
    auto bytes=static_cast<const unsigned char*>(LockResource(LoadResource(nullptr,res)));
    if(!bytes) return {};
    return {bytes,SizeofResource(nullptr,res)};
}
bool checkFile(const fs::path& path,const Part& p) {
    auto size=partData(p).size();
    if(!size || size>32*1024*1024) return false;
    std::vector<unsigned char> data(size);
    std::ifstream input(path,std::ios::binary);
    return input.read(reinterpret_cast<char*>(data.data()),std::streamsize(size)) &&
        input.peek()==std::char_traits<char>::eof() && verified(data,p.hash);
}
bool writePart(const fs::path& root,const Part& p) {
    auto data=partData(p);
    auto path=root/p.name;
    if(!verified(data,p.hash)) return false;
    auto h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD size=0;
    bool ok=WriteFile(h,data.data(),DWORD(data.size()),&size,nullptr) && size==data.size() && FlushFileBuffers(h);
    if(!CloseHandle(h)) return false;
    return ok && checkFile(path,p);
}
fs::path scratch(const fs::path& parent) {
    GUID id{};
    wchar_t text[40]{};
    if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,text,int(std::size(text)))) return {};
    auto path=parent/(std::wstring(L"NeoVox-")+text+L".tmp");
    return CreateDirectoryW(path.c_str(),nullptr)?path:fs::path{};
}
// Only the known payload in a private, freshly created staging directory.
void discard(const fs::path& path) {
    for(auto& p:files) DeleteFileW((path/p.name).c_str());
    for(auto dir:{L"Contents\\Resources",L"Contents\\x86_64-win",L"Contents"})
        RemoveDirectoryW((path/dir).c_str());
    RemoveDirectoryW(path.c_str());
}
Result install(const fs::path& folder) {
    for(const auto& p:files) if(!verified(partData(p),p.hash)) return Result::Integrity;
    fs::create_directories(folder);
    const auto dest=folder/bundle;
    if(fs::exists(fs::symlink_status(dest))) return Result::Exists;
    const auto stage=scratch(folder);
    if(stage.empty()) return Result::WriteError;
    bool ok=CreateDirectoryW((stage/L"Contents").c_str(),nullptr) &&
            CreateDirectoryW((stage/L"Contents\\Resources").c_str(),nullptr) &&
            CreateDirectoryW((stage/L"Contents\\x86_64-win").c_str(),nullptr);
    for(const auto& p:files) if(ok) ok=writePart(stage,p);
    if(ok && MoveFileExW(stage.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)) return Result::Success;
    discard(stage);
    return Result::WriteError;
}
int selfTest() {
    // Does not read the user's VST3 location.
    auto root=scratch(fs::temp_directory_path());
    if(root.empty()) return 10;
    auto dest=root/bundle;
    bool ok=install(root)==Result::Success;
    if(ok) {
        ok=install(root)==Result::Exists;
        for(auto& p:files) ok=ok && checkFile(dest/p.name,p);
        std::array<unsigned char,2> bad{1,2};
        ok=ok && !verified(bad,digest101);
        discard(dest);
    }
    const bool removed=RemoveDirectoryW(root.c_str())!=0;
    return ok && removed?0:11;
}

fs::path location(bool allUsers) {
    PWSTR dir=nullptr;
    if(FAILED(SHGetKnownFolderPath(allUsers?FOLDERID_ProgramFilesCommon:FOLDERID_LocalAppData,
                                    KF_FLAG_DEFAULT,nullptr,&dir))) return {};
    fs::path base(dir);
    CoTaskMemFree(dir);
    if(!allUsers) base/=L"Programs\\Common";
    return base/L"VST3";
}
int interactive(bool es) {
    const bool all=IsUserAnAdmin()!=FALSE;
    const auto folder=location(all);
    if(folder.empty()) throw std::runtime_error("VST3 path");
    std::wstring msg=std::wstring(L"NeoVox Pro ")+version+L"  ·  VST3 x64\n\n";
    if(all) msg+=es?L"Instalar para todos los usuarios en\n":L"Install for all users in\n";
    else msg+=es?L"Instalar para tu usuario en\n":L"Install for your account in\n";
    msg+=(folder/bundle).wstring()+L"\n\n";
    msg+=es?L"Cierra tu DAW antes de continuar. Se comprobarán los archivos y se conservará cualquier instalación previa."
           :L"Close your DAW before continuing. Files will be verified and existing installations will be preserved.";
    if(!all) msg+=es?L"\n\nPara usar la carpeta global, cancela y ejecuta el instalador como administrador."
                    :L"\n\nTo use the system folder, cancel and run the installer as administrator.";
    if(MessageBoxW(nullptr,msg.c_str(),title,MB_ICONINFORMATION|MB_OKCANCEL|MB_DEFBUTTON2)!=IDOK) return 0;
    const auto result=install(folder);
    switch(result) {
        case Result::Success:
            msg=es?L"Instalación terminada. En FL Studio, abre Options → Manage plugins → Find installed plugins."
                  :L"Installation complete. In FL Studio, open Options → Manage plugins → Find installed plugins.";
            break;
        case Result::Exists:
            msg=es?L"Ya existe una instalación. No se modificó. Cierra el DAW y mueve la carpeta existente fuera de VST3 antes de actualizar."
                  :L"An installation already exists. It was left unchanged. Close the DAW and move the existing bundle outside VST3 before updating.";
            break;
        case Result::Integrity:
            msg=es?L"No se pudo verificar el contenido. Instalación cancelada."
                  :L"Payload verification failed. Installation stopped.";
            break;
        case Result::WriteError:
            msg=es?L"No se pudo escribir o verificar la copia. Revisa los permisos y el espacio disponible."
                  :L"Could not write or verify the copy. Check permissions and free space.";
            break;
    }
    msg+=L"\n\n"+(folder/bundle).wstring();
    MessageBoxW(nullptr,msg.c_str(),title,MB_OK|(result==Result::Success?MB_ICONINFORMATION:MB_ICONWARNING));
    return int(result);
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR command,int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    const bool test=std::wcscmp(command,L"--self-test")==0;
    const bool es=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_SPANISH;
    try {
        if(test) return selfTest();
        return interactive(es);
    } catch(...) {
        if(!test) MessageBoxW(nullptr,es?L"Comprueba los permisos y la carpeta de destino."
                                      :L"Check permissions and the destination folder.",title,MB_ICONERROR);
        return 12;
    }
}
