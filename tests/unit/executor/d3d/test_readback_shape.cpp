#include "executor/d3d/readback_shape.hpp"
#include "harness/framework/test_registry.hpp"

#include <cstdint>

using av::ReadbackShape;

namespace {

constexpr std::uint32_t texture2d = 3u;
constexpr std::uint32_t bgra = 87u;
constexpr std::uint64_t frame_bytes = 2560ull * 1440ull * 4ull;

ReadbackShape frame(std::uint32_t width = 2560u, std::uint32_t format = bgra, std::uint64_t bytes = frame_bytes)
{ return ReadbackShape(texture2d, width, 1440u, 1u, format, bytes); }

}

TEST(readback_shape, a_shape_matches_only_the_same_dimension_extent_and_format_whatever_its_bytes)
{ CHECK(frame().matches(frame()));
  CHECK(frame().matches(frame(2560u, bgra, 7u)));
  CHECK(!frame().matches(frame(2559u)));
  CHECK(!frame().matches(frame(2560u, bgra + 1u)));
  CHECK(!frame().matches(ReadbackShape(texture2d + 1u, 2560u, 1440u, 1u, bgra, frame_bytes)));
  CHECK(!frame().matches(ReadbackShape(texture2d, 2560u, 1439u, 1u, bgra, frame_bytes)));
  CHECK(!frame().matches(ReadbackShape(texture2d, 2560u, 1440u, 2u, bgra, frame_bytes)));
  CHECK_EQ(frame().bytes(), frame_bytes);
  CHECK_EQ(ReadbackShape().bytes(), 0u);
  CHECK(ReadbackShape().matches(ReadbackShape())); }
