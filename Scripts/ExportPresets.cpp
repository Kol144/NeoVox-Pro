#include "Presets/Factory.h"
#include "Presets/Files.h"
#include <cstdio>

int main(int argc,char** argv) try {
    if(argc!=2) return 2;
    std::filesystem::path folder(argv[1]);
    std::filesystem::create_directories(folder);
    for(const auto& item:nv::factory()) {
        auto path=folder/(std::string(item.name)+".nvx");
        nv::Session data,check;
        data.current()=item.sound;
        if(!nv::Files::write(path,data,true) || !nv::Files::read(path,check) || check.current()!=item.sound)
            return 1;
    }
    std::printf("Exported and decoded %zu immutable factory configurations.\n",nv::factory().size());
} catch(const std::exception& e) {std::fprintf(stderr,"%s\n",e.what());return 1;}
