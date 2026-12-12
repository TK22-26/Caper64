#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace caper {

// Render translated labels into the game's decompressed menu surfaces.
// Indices, dimensions, palette entries and texture allocation sizes stay
// fixed. Animation, selection, tint and the native draw path are unchanged.
class MenuText {
    using Line = std::vector<uint16_t>;
    std::span<uint8_t> data;
    std::span<const Line> labels;
    std::span<const uint8_t> widths, pixels;
    unsigned columns;
    int width, pitch, height, kind, palette;
    static constexpr int dark = 0x401860, blue = 0x004068;
    static constexpr int gold = 0xeee600, green = 0x649d30;
    static constexpr int white = 0xf0e8eb, aqua = 0x0bcada;
    static constexpr int clear = -1;
    static constexpr int navy = 0x082038, brown = 0x282818;

    uint8_t byte(int off) const { return data[off^3]; }
    int half(int off) const { return (int(byte(off))<<8) | byte(off+1); }

    // Find an existing palette color, or use RGBA5551 directly for the
    // controller layout screens. No palette entry is changed.
    int color(int rgb) const {
        const int r = (rgb >> 19)&31, g = (rgb >> 11)&31, b = (rgb >> 3)&31;
        if (kind == 2) return (r<<11) | (g<<6) | (b<<1) | 1;
        int count = std::min(kind ? 256 : 16, (int(data.size())-palette)/2);
        int closest = 0, best = 4096;
        for (int i = 0; i < count; ++i) {
            int p = half(palette+2*i);
            if (!(p & 1)) continue;
            int dr = (p >> 11)-r, dg = ((p>>6)&31)-g, db = ((p>>1)&31)-b;
            int distance = dr*dr + dg*dg + db*db;
            if (distance < best) { closest = i; best = distance; }
        }
        return closest;
    }

    int offset_of(int x, int y) const {
        // Each odd row swaps 32-bit halves of the 64-bit texture words.
        return 8 + y*pitch + (((x<<kind)/2) ^ ((y&1)*4));
    }
    void put(int x, int y, int value) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        int offset = offset_of(x,y);
        auto& cell = data[offset^3];
        if (kind == 0) {
            cell = uint8_t((x&1) ? (cell&0xf0)|value : (cell&15)|(value<<4));
        } else if (kind == 1) {
            cell = uint8_t(value);
        } else {
            cell = uint8_t(value>>8);
            data[(offset+1)^3] = uint8_t(value);
        }
    }

    // Preserve the two-tone patterns. For the old lettering, sample nearby
    // texels belonging to the background instead of clearing the whole panel.
    int background(int x, int y, int bg, int fallback) const {
        if (bg == clear) return 0;
        if (x < 0 || x >= width || (bg != navy && bg != brown && bg != dark && bg != blue))
            return fallback;
        constexpr int directions[][2] = {{0,-1},{0,1},{-1,0},{1,0},{-1,-1},{1,1},{1,-1},{-1,1}};
        for (int d = 0; d <= 12; ++d) {
            for (auto& delta : directions) {
                int col = x+d*delta[0], row = y+d*delta[1];
                if (row < 0 || row >= height || col < 0 || col >= width) continue;
                int off = offset_of(col,row);
                int index = kind == 2 ? half(off) : byte(off);
                if (kind != 2 && (kind != 1 || palette+index*2+1 >= int(data.size()))) continue;
                int p = kind == 2 ? index : half(palette+index*2);
                int r = p>>11, g = (p>>6)&31, b = (p>>1)&31;
                if (bg == navy && r <= 1 && g >= 4 && g <= 6 && b >= 7 && b <= 11) return index;
                if (bg == brown && r >= 5 && r <= 12 && g >= 4 && g <= 8 && b == 3) return index;
                if ((bg == dark || bg == blue) && r <= 8 && g <= 8 && (b == 12 || b == 13)) return index;
                if (!d) break;
            }
        }
        return fallback;
    }

    // Coordinates refer to the native texture, with exclusive end points.
    // The glyph atlas is shared with dialogue. Only the ink is resampled.
    void label(int id, int x, int y, int right, int bottom, int bg, int fg, bool angled = false) {
        // Some signs span two 64-pixel textures. Each half crops the same
        // centered run of text so the seam never clips or repeats a glyph.
        if (y < 0 || bottom > height || right <= x || bottom <= y) return;
        const auto& text = labels[id-1];
        int advance = 0;
        for (auto glyph : text) advance += widths[glyph];
        if (advance == 0) return;
        int h = std::min(bottom-y, 28);
        int w = std::min(right-x, (advance*h+8)/16);
        int start = (x+right-w)/2;
        int top = (y+bottom-h)/2;
        std::array<int, 16> ramp{};
        for (int level = 0; level < 16; ++level) {
            int tint = 0;
            for (unsigned channel : {0,8,16}) {
                int a = bg == clear ? 0 : (bg>>channel)&255, b = (fg>>channel)&255;
                tint |= ((a*(15-level) + b*level + 7)/15) << channel;
            }
            ramp[level] = color(tint);
        }
        auto slant = [=](int u) { return angled ? (right-1-u)/8 : 0; };
        std::vector<uint16_t> panel;
        panel.reserve((bottom-y)*(right-x));
        for (int v = y; v < bottom; ++v)
            for (int u = x; u < right; ++u)
                panel.push_back(uint16_t(background(u,v+slant(u),bg,ramp[0])));
        auto it = panel.begin();
        for (int v = y; v < bottom; ++v)
            for (int u = x; u < right; ++u) put(u,v+slant(u),*it++);
        const unsigned stride = columns * 20;
        int pen = 0;
        for (auto glyph : text) {
            auto origin = glyph/columns*18*stride + glyph%columns*20;
            int left = (pen*w+advance/2)/advance;
            pen += widths[glyph];
            int end = (pen*w+advance/2)/advance;
            if (glyph == 0) continue;
            for (int v = 0; v < h; ++v) {
                int row = ((2*v+1)*16)/(2*h);
                for (int u = left; u < end; ++u) {
                    int col = ((2*(u-left)+1)*widths[glyph])/(2*(end-left));
                    unsigned texel = pixels[origin + row*stride + col];
                    unsigned coverage = ((texel >> 4) * (texel & 15) + 7) / 15;
                    if (bg == clear) {
                        if (coverage < 4) continue;
                        if (!kind && top+v+1 < bottom) put(start+u,top+v+1,2);
                        put(start+u,top+v,ramp[15]);
                    } else if (coverage >= 3) {
                        put(start+u,top+v+slant(start+u),ramp[std::min(15u, coverage*5/4)]);
                    }
                }
            }
        }
    }

    void footer(int bg) {
        label(12,106,203,158,220,bg,white);
        label(24,319,203,381,220,bg,white);
    }

    void controls(bool second) {
        int bg = second ? brown : navy;
        int lime = 0xa7ea72;
        label(second ? 26 : 25,115,18,395,44,bg,lime);
        if (second) {
            label(28,132,54,318,72,bg,lime);
            label(29,180,72,298,94,bg,lime);
        } else {
            label(27,132,52,353,74,bg,lime);
        }
        label(30,96,101,221,120,bg,lime);
        label(31,127,124,254,144,bg,lime);
        label(32,113,152,261,173,bg,lime);
        label(33,158,182,391,202,bg,lime);
        footer(bg);
    }

    void save_button(int i, bool selected) {
        int x = selected ? (width-110)/2 : 85;
        int y = selected ? (height-14)/2 : 42+25*i;
        int bg = (i&1) ? (selected ? 0x106008 : 0x084808) : (selected ? 0xd81820 : 0x780810);
        label(13+i,x,y,x+110,y+14,bg,selected ? white : 0xb0b0b0);
    }

    void scenery(int surface) {
        constexpr int wood = 0x805028, sand = 0xb89868;
        constexpr int first = 34;
        if (surface <= 4) {
            // Keep the original hand-lettered title. Add a caption in the
            // lower margin of the same texture using its existing palette.
            int id = first+surface-1, size = 0;
            for (auto glyph : labels[id-1]) size += widths[glyph];
            int half_width = std::min(232, 6+size*9/16);
            label(id,240-half_width,221,240+half_width,239,0x101020,white);
        } else if (surface <= 7) {
            int id = first+4+2*(surface-5);
            label(id,0,0,128,16,clear,0x201818);
            label(id+1,0,16,128,32,clear,0x201818);
        } else if (surface == 8) {
            label(first+10,3,5,126,27,0x987048,0);
        } else if (surface == 9) {
            label(first+11,11,9,64,29,wood,gold);
            label(first+12,67,9,117,29,wood,gold);
        } else if (surface == 10) {
            label(first+13,0,0,64,32,clear,white);
        } else if (surface <= 14) {
            int x = (surface%2) ? 0 : -64;
            bool light = surface <= 12;
            int bg = light ? 0xe8e8f0 : 0x504020, fg = light ? 0x404868 : 0xd0c098;
            label(first+14,x+(light?5:17),7,x+(light?123:111),30,bg,fg);
            label(first+15,x+(light?2:16),34,x+(light?126:112),55,bg,fg);
        } else if (surface == 15) {
            label(first+16,5,12,59,55,wood,gold);
        } else if (surface == 16) {
            label(first+17,4,4,60,15,0xb81810,white);
        } else if (surface <= 18) {
            int x = surface == 17 ? 0 : -64;
            label(first+20,x+7,19,x+122,40,sand,0x302010);
            label(first+18,x+55,36,x+126,54,0xd0c8c8,0xa00808,true);
        } else {
            label(first+19,4,5,60,23,sand,0x302010);
        }
    }

public:
    static int scene(std::string_view name) {
        constexpr std::string_view names[] = {
            "NEK90914E00","NES90915E00","NET90916E00","NEC90917E00",
            "NEU90942T01","NEU90942T02","NEU90942T03","NESA0195T01",
            "NESG0624T01","NETQ0631T02","NEKC0180T03","NEKC0180T04",
            "NEKC0180T14","NEKC0180T15","NESG0623T01","NEC70819T09",
            "NEKN0254T03","NEKN0254T04","NEKN0254T05"
        };
        auto it = std::find(std::begin(names),std::end(names),name);
        return it == std::end(names) ? 0 : 1+int(it-std::begin(names));
    }

    MenuText(std::span<uint8_t> bytes, std::span<const Line> lines, std::span<const uint8_t> advances,
             std::span<const uint8_t> atlas, unsigned cols)
        : data(bytes), labels(lines), widths(advances), pixels(atlas), columns(cols) {}

    bool render(std::string_view name) {
        if (data.size() < 8 || data.size()%4 || labels.size() < 54) return false;
        width = half(0);
        pitch = half(2);
        height = half(4);
        kind = byte(6);
        if (width < 1 || width > 480 || height < 1 || height > 240 ||
            kind > 2 || pitch%8 || pitch*2 < (width<<kind)) return false;
        palette = 8 + height*pitch;
        if (size_t(palette + (kind == 2 ? 0 : 4)) > data.size()) return false;

        // The background and its focus sprites both contain text. Keep the
        // original title logo, controller illustrations and button symbols.
        if (int index = scene(name)) {
            scenery(index);
        } else if (name == "NEU90834E00") {
            label(3,181,38,302,69,dark,aqua);
            label(6,183,90,298,110,blue,green);
            label(7,183,110,298,130,blue,green);
            label(8,183,130,298,149,blue,green);
            footer(dark);
        } else if (name == "NEU90848E00") {
            label(6,151,36,331,69,blue,aqua);
            label(10,115,97,183,118,blue,green);
            label(11,140,142,183,162,blue,green);
            footer(blue);
        } else if (name == "NAU90919E00") {
            for (int i = 0; i < 6; ++i) save_button(i,false);
            label(23,241,152,340,185,0x301850,aqua);
            footer(0);
        } else if (name == "NAU90927E01" || name == "NAU90927E02") {
            controls(name.back() == '2');
        } else if (name.size() == 11 && name[8] == 'T' &&
                   name[9] >= '0' && name[9] <= '9' && name[10] >= '0' && name[10] <= '9') {
            int i = 10*(name[9]-'0')+name[10]-'0';
            auto group = name.substr(0,8);
            if (group == "NAU90919" && i >= 4 && i <= 9) save_button(i-4,true);
            else if (group == "NAU90919" && i >= 18 && i <= 21)
                label(i+1,11,122,111,155,0x301850,aqua);
            else if (group == "NAU90930" && i >= 1 && i <= 5)
                label(1+i/2,0,0,width,height,0,i==3 || i==5 ? green : gold);
            else if (group == "NEU90834" && i >= 1 && i <= 10 && i != 9) {
                constexpr int actions[] = {0,4,4,5,5,6,7,8,9,0,9};
                label(actions[i],0,0,width,height,blue,(i==1 || i==4 || i==10) ? green : gold);
            } else if (group == "NEU90848" && i >= 1 && i <= 3)
                label(9+i,0,0,width,height,blue,gold);
            else return false;
        } else return false;
        return true;
    }
};
} // namespace caper
