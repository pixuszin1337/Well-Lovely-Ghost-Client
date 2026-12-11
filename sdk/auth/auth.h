#pragma once
#include <cstdint>
#include <cstring>

namespace auth {

    inline float bits_to_float(uint32_t bits) {
        float f;
        memcpy(&f, &bits, 4);
        return f;
    }

}
