#ifndef AV_READBACK_SHAPE_HPP
#define AV_READBACK_SHAPE_HPP

#include <stdint.h>

namespace av {

class ReadbackShape {
public:
    ReadbackShape();
    ReadbackShape(uint32_t dimension, uint32_t width, uint32_t height, uint32_t depth, uint32_t format, uint64_t bytes);

    bool     matches(const ReadbackShape &other) const;
    uint64_t bytes() const;

private:
    uint32_t dimension_;
    uint32_t width_;
    uint32_t height_;
    uint32_t depth_;
    uint32_t format_;
    uint64_t bytes_;
};

}

#endif
