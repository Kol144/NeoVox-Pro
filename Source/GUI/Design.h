#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace nv::ui {
using Ink=uint32_t;
struct Point {float x=0,y=0;};
constexpr Ink rgb(unsigned v) { return v|0xff000000u; }
constexpr Ink alpha(Ink v,unsigned opacity) { return (v&0xffffffu)|(opacity<<24); }
Ink blend(Ink a,Ink b,float t);
struct Palette {
    Ink canvas,panel,well,raised,line,dim,text,accent,blue,violet,hot,onAccent;
};
const Palette& palette(int index);
struct Box {
    float x=0,y=0,w=0,h=0;
    float right() const { return x+w; }
    float bottom() const { return y+h; }
    float cx() const { return x+w*.5f; }
    float cy() const { return y+h*.5f; }
    bool has(float px,float py) const { return px>=x && px<right() && py>=y && py<bottom(); }
    Box inset(float d) const { return {x+d,y+d,w-d*2,h-d*2}; }
    Box expand(float x1,float y1) const { return {x-x1,y-y1,w+x1*2,h+y1*2}; }
};
inline Box around(float x,float y,float size) { return {x-size*.5f,y-size*.5f,size,size}; }
enum class Symbol { Power,Prev,Next,Down,Undo,Redo,Pause,Play,Tuning,Settings,Grip,Resize,Reset,Magic,Check,Wave };
enum class Align { Left,Center,Right };
struct Buffer {
    struct Text;
    std::vector<Ink> pixels;
    int width=0,height=0;
    std::unique_ptr<Text> text;
    Buffer();
    ~Buffer();
    void size(int w,int h);
    void show(HDC dc) const;
    void clear();
};
class Canvas {
    Buffer& buffer_;
    float scale_;
    void rect(Box b,Ink a,Ink z,float corner,float border,bool vertical);
    void pixel(int x,int y,Ink c,float coverage);
    void span(int x,int end,int y,Ink c);
public:
    Canvas(Buffer& b,float scale):buffer_(b),scale_(scale) {}
    void image(Box,const Ink* source,int w,int h);
    void area(Box,const Point* path,int count,Ink top,Ink bottom);
    void clear(Ink);
    void fill(Box,Ink,float corner=0);
    void edge(Box,Ink,float thickness=1,float corner=0);
    void gradient(Box,Ink,Ink,bool vertical=true,float corner=0);
    void line(float x,float y,float x2,float y2,Ink,float thickness=1);
    void stroke(const Point* points,int count,Ink,float thickness=1);
    void dot(float x,float y,float radius,Ink);
    void arc(Box,float from,float sweep,Ink,float thickness=1);
    void label(Box,std::wstring_view,float size,Ink,bool bold=false,Align=Align::Left);
    void symbol(Box,Symbol,Ink,float thickness=1.65f);
};
std::wstring number(float value,int decimals=0);
std::wstring hz(float frequency,bool suffix=true);
} // namespace nv::ui
