// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>
#include "Config.h"

namespace nature {
class Scene {
public:
    bool begin(int width,int height);
    void update(uint32_t dt);
    void trigger() { mode_^=1; }
    void setTime(uint32_t seconds);
    uint32_t seconds() const { return clock_/1000; }
    uint32_t timeMillis() const { return clock_; }
    void restoreMillis(uint32_t ms) { clock_=ms%86400000; }
    void edit();
    void advance();
    int editing() const { return edit_; }
    void nextTheme() { theme_=(theme_+1)%3; }
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const { return sizeof(*this)+240*135*2; }
    void composeRows(int y,int count,uint16_t* out,bool swap=false) const;

private:
    int w_=0,h_=0,theme_=0;
    int edit_=0;
    uint32_t clock_=0;
    int mode_=0;
    std::unique_ptr<uint16_t[]> pixels_;
    void draw();
    void digits(uint32_t sec,int* values) const;
    void add(int x,int y,int r,int g,int b);
    void glow(int x,int y,int radius,int r,int g,int b);
};
}
