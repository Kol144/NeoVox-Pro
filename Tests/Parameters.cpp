#include "Test.h"
#include "Plugin/ParameterExchange.h"
#include <thread>

using namespace nv;
int main() {
    ParameterExchange bridge;
    Settings sound;
    REQUIRE(!bridge.automate(MasterMix,51));
    REQUIRE(bridge.beginBlock(sound) && sound==Settings{});
    REQUIRE(bridge.automate(MasterMix,77));
    REQUIRE(bridge.automate(MasterMix,20));
    REQUIRE(bridge.read(MasterMix)==20);
    REQUIRE(bridge.edit(MasterMix,43)==20);
    REQUIRE(bridge.edit(MasterMix,20)==43);
    REQUIRE(!bridge.automate(MasterMix,80));
    REQUIRE(!bridge.automate(MasterMix,10));
    REQUIRE(bridge.read(MasterMix)==20);
    REQUIRE(bridge.automate(Trim,1)); // unrelated parameter still belongs to this block
    Settings a,b;
    a.set(MasterMix,20);
    a.set(Trim,1);
    a.set(Order,6721);
    b.set(MasterMix,82);
    b.set(Trim,-15);
    b.set(Crossovers+3,4333);
    b.set(Order,326831);
    b.set(DeHum,Enabled,1);
    bridge.replace(a);
    REQUIRE(!bridge.automate(Trim,-23));
    REQUIRE(bridge.beginBlock(sound) && sound==a);
    REQUIRE(bridge.automate(Trim,-17));
    bridge.replace(b);
    REQUIRE(!bridge.automate(Trim,0));
    REQUIRE(bridge.beginBlock(sound) && sound==b);
    std::atomic<bool> start=false,finished=false;
    std::thread writer([&]{
        while(!start.load()) std::this_thread::yield();
        for(int i=0;i<80000;++i) bridge.replace((i&1)?b:a);
        finished=true;
    });
    start=true;
    int attempts=0,accepted=0;
    do {
        auto previous=sound;
        if(bridge.beginBlock(sound)) ++accepted;
        else REQUIRE(sound==previous);
        REQUIRE(sound==a || sound==b);
        ++attempts;
    } while(!finished.load());
    writer.join();
    REQUIRE(bridge.beginBlock(sound) && sound==b);
    std::printf("80000 concurrent bank swaps, %d/%d stable reads, no torn settings or stale automation.\n",
                accepted,attempts);
}
