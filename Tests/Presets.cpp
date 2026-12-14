#include "Test.h"
#include "Presets/Factory.h"
#include "Presets/Edits.h"
#include "Presets/Files.h"
#include "DSP/Engine.h"
#include <fstream>
#include <random>

using namespace nv;
struct Editor : Controller {
    Session s;
    Telemetry t;
    int begun=0,ended=0;
    Session snapshot() const noexcept override { return s; }
    void restore(const Session& next,bool) override { s=next; }
    void begin(int) override { ++begun; }
    void end(int) override { ++ended; }
    void change(int p,float v) override { s.current().set(p,v); }
    void preferences(const DisplayOptions& ui) override { s.ui=ui; }
    Telemetry& telemetry() noexcept override { return t; }
};
int main(int argc,char** argv) {
    namespace fs=std::filesystem;
    REQUIRE(argc==2);
    auto e=std::make_unique<Editor>();
    auto edits=std::make_unique<Edits>(*e);
    edits->start(MasterMix);
    for(int i=0;i<60;++i) edits->move(float(i));
    e->s.current().set(Trim,-5);
    edits->finish();
    REQUIRE(e->begun==1 && e->ended==1);
    edits->undo();
    REQUIRE(e->s.current()[Trim]==-5 && e->s.current()[MasterMix]==100);
    edits->redo();
    REQUIRE(e->s.current()[MasterMix]==59);
    edits->select(1);
    auto b=factory()[5].sound;
    b.set(Order,342);b.set(BandSolo+5,1);
    edits->apply(b);
    edits->copy(1);
    REQUIRE(e->s.banks[0]==b);
    edits->undo();
    REQUIRE(e->s.banks[0][MasterMix]==59 && e->s.banks[1]==b);
    edits->redo();edits->select(0);
    REQUIRE(e->s.current()==b);
    for(int i=0;i<120;++i) edits->set(MasterMix,float(i%101));
    int undos=0;
    while(edits->canUndo()) { edits->undo(); ++undos; }
    REQUIRE(undos==64);
    edits->set(MasterMix,78);
    REQUIRE(!edits->canRedo());

    auto tmp=fs::path(argv[1])/("preset-tests-"+std::to_string(std::random_device{}()));
    Files store(tmp);
    REQUIRE(!store.save("../test",b) && !store.save("CON",b) && !store.save("weird.",b));
    for(const auto* name:{u8"CON .take",u8"nUl .x",u8"aux.v2",u8"Com¹",u8"lPt².Vocal",u8"COM³",
                          u8"CONOUT$",u8"x:y",u8"   ",u8"..",u8"LPT7 .alias"})
        REQUIRE(!Files::validName(fs::path(name)));
    const fs::path unicode(u8"Canción n.º 3 — voz");
    REQUIRE(Files::validName(unicode) && Files::validName("complete.1"));
    REQUIRE(store.save(unicode,b) && store.erase(unicode));
    REQUIRE(store.save("A",b) && !store.save("A",b));
    REQUIRE(store.rename("A","B") && !store.rename("A","C"));
    Settings other;
    REQUIRE(store.load("B",other) && other==b);
    REQUIRE(store.save("copy",other));
    REQUIRE(store.list().size()==2);
    REQUIRE(!store.rename("B","copy"));
    REQUIRE(store.erase("B") && store.erase("copy"));
    REQUIRE(store.list().empty());
    // Simulate a full library without performing 256 directory scans.
    auto numbered=[](size_t i) {return "entry-"+std::to_string(i);};
    for(size_t i=0;i<Files::maxSlots;++i) {
        const auto filename=tmp/"Presets"/(numbered(i)+".nvx");
        REQUIRE(Files::write(filename,e->s));
    }
    REQUIRE(store.list().size()==Files::maxSlots);
    REQUIRE(!store.save("unreachable",b) && !store.load("unreachable",other));
    REQUIRE(store.erase(numbered(0)) && store.save("replacement",b));
    REQUIRE(store.erase("replacement"));
    for(size_t i=1;i<Files::maxSlots;++i) REQUIRE(store.erase(numbered(i)));
    auto path=tmp/"export.nvx";
    REQUIRE(Files::write(path,e->s));
    Session imported;
    REQUIRE(Files::read(path,imported) && imported.current()==e->s.current());
    { std::ofstream out(path,std::ios::binary); out<<std::string(8193,'A'); }
    REQUIRE(!Files::read(path,imported));
    { std::ofstream out(path,std::ios::binary); out<<"NVX1bad input"; }
    REQUIRE(!Files::read(path,imported));
    DisplayOptions prefs;
    prefs.theme=3; prefs.language=1; prefs.width=1540;
    REQUIRE(store.savePreferences(prefs) && store.readPreferences()==prefs);

    auto engine=std::make_unique<Engine>();
    std::mt19937 rng(401);
    std::vector<float> noise(18000),result(18000);
    for(auto& v:noise) v=std::uniform_real_distribution<float>(-.08f,.08f)(rng);
    int index=0;
    for(const auto& preset:factory()) {
        REQUIRE(findPreset(preset.sound)==index++);
        Session s;
        s.current()=preset.sound;
        REQUIRE(codec::decode(codec::encode(s,true).data(),imported,true));
        REQUIRE(imported.current()==preset.sound);
        engine->prepare(48000,1,preset.sound.quality());
        const float* in=noise.data(); float* out=result.data();
        engine->process(&in,&out,int(noise.size()),preset.sound);
        float sum=0;
        for(auto sample:result) { REQUIRE(std::isfinite(sample)); sum+=sample*sample; }
        REQUIRE(sum>1e-4);
    }
    // Own temporary fixture paths under the CTest build directory only.
    fs::remove(path);fs::remove(tmp/"display.nvx");fs::remove(tmp/"Presets");fs::remove(tmp);
    std::puts("16 factory presets, bounded gestures, A/B persistence, file operations and invalid inputs passed.");
}
