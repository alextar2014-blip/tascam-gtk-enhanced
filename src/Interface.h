#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ui {
inline bool demo() { return std::getenv("TGE_DEMO") != nullptr; }
inline bool readOnly() { return std::getenv("TGE_READ_ONLY") != nullptr; }
inline bool ru() {
    const auto lang = std::getenv("TGE_LANGUAGE");
    return lang && !std::strcmp(lang,"ru");
}
inline const char* tr(const char* en, const char* ruText) {
    return ru() ? ruText : en;
}
inline int percent() {
    const char* v = std::getenv("TGE_SCALE");
    int n = v ? std::atoi(v) : 150;
    return n == 100 || n == 125 || n == 200 ? n : 150;
}
inline double factor() { return percent() / 150.; }
inline int px(int size) {
    return size > 0 ? std::max(1,int(std::lround(size*factor()))) : size;
}
}
