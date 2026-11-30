#include "executor/d3d/readback_shape.hpp"

#include "core/trace/function_scope.hpp"

namespace av {

ReadbackShape::ReadbackShape() : dimension_(0u), width_(0u), height_(0u), depth_(0u), format_(0u), bytes_(0u)
{
    AV_SCOPE("ReadbackShape::ReadbackShape");
}

ReadbackShape::ReadbackShape(uint32_t dimension, uint32_t width, uint32_t height, uint32_t depth, uint32_t format,
                             uint64_t bytes)
    : dimension_(dimension), width_(width), height_(height), depth_(depth), format_(format), bytes_(bytes)
{
    AV_SCOPE("ReadbackShape::ReadbackShape");
}

bool ReadbackShape::matches(const ReadbackShape &other) const
{
    AV_SCOPE("ReadbackShape::matches");
    return dimension_ == other.dimension_ && width_ == other.width_ && height_ == other.height_ &&
           depth_ == other.depth_ && format_ == other.format_;
}

uint64_t ReadbackShape::bytes() const
{
    AV_SCOPE("ReadbackShape::bytes");
    return bytes_;
}

}
