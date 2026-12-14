#include "DSP/Bands.h"
namespace nv {
void Bands::update(const Geometry& g,const Settings& s) noexcept {
    const auto edges=s.edges(g.rate);
    if(edges!=lastEdges_ || lastHz_!=g.binHz() || lastN_!=g.length) {
        lastHz_=g.binHz(); lastEdges_=edges; lastN_=g.length;
        for(int i=0;i<g.bins();++i) {
            const float f=i*g.binHz();
            Weight w{5,0};
            for(int j=0;j<5;++j) {
                const float left=j?edges[j-1]:0;
                const float right=j<4?edges[j+1]:g.rate*.5f;
                const float width=std::min({(edges[j]-left)*.45f,(right-edges[j])*.45f,
                                            std::max(g.binHz(),edges[j]*.12f)});
                if(f<edges[j]+width) {
                    w.index=static_cast<unsigned char>(j);
                    w.next=smoothStep((f-edges[j]+width)/(2*width));
                    break;
                }
            }
            weights_[i]=w;
        }
    }
    float d[7]{},l[7]{};
    active=solo=false;
    for(int i=0;i<6;++i) {
        d[i]=s[BandEnabled+i]*s[BandDepth+i]*.01f;
        l[i]=s[BandSolo+i];
        solo |= l[i]>.5f;
        active |= d[i]>0;
    }
    for(int i=0;i<g.bins();++i) {
        const auto w=weights_[i];
        reduction[i]=mix(d[w.index],d[w.index+1],w.next);
        listen[i]=solo?mix(l[w.index],l[w.index+1],w.next):1;
    }
}
void Bands::energy(const Spectra& spec,const Geometry& g,std::array<float,6>& sum) const noexcept {
    sum.fill(0);
    for(int i=0;i<g.bins();++i) {
        const auto w=weights_[i];
        float e=std::norm(spec[0][i]);
        if(g.channels==2) e+=std::norm(spec[1][i]);
        sum[w.index]+=e*(1-w.next);
        if(w.index<5) sum[w.index+1]+=e*w.next;
    }
}
} // namespace nv
