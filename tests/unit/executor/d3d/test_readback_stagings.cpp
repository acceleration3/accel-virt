#include "executor/d3d/readback_stagings.hpp"
#include "executor/host_ram_ledger.hpp"
#include "harness/executor/counted_object.hpp"
#include "harness/framework/test_registry.hpp"

#include <cstdint>

using av::CountedObject;
using av::HostRamLedger;
using av::ReadbackShape;
using av::ReadbackStagings;

namespace {

constexpr std::uint32_t texture2d = 3u;
constexpr std::uint32_t bgra = 87u;
constexpr std::uint64_t frame_bytes = 2560ull * 1440ull * 4ull;

ReadbackShape frame(std::uint32_t width = 2560u, std::uint32_t format = bgra, std::uint64_t bytes = frame_bytes)
{ return ReadbackShape(texture2d, width, 1440u, 1u, format, bytes); }

}

TEST(readback_stagings, a_kept_copy_is_handed_back_once_to_a_read_of_its_shape_and_no_other)
{ CountedObject     copy;
  ReadbackStagings stagings;
  CHECK(stagings.take(frame()) == nullptr);
  stagings.keep(frame(), &copy);
  CHECK_EQ(stagings.kept(), 1u);
  CHECK_EQ(stagings.kept_bytes(), frame_bytes);
  CHECK(stagings.take(frame(1280u)) == nullptr);
  CHECK(stagings.take(frame()) == &copy);
  CHECK(stagings.take(frame()) == nullptr);
  CHECK_EQ(stagings.kept(), 0u);
  CHECK_EQ(stagings.kept_bytes(), 0u);
  CHECK_EQ(copy.references(), 1u);
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, the_oldest_copy_is_released_to_make_room_for_one_more_than_it_keeps)
{ CountedObject     copies[ReadbackStagings::most_kept + 1u];
  ReadbackStagings stagings;
  for (std::uint32_t index = 0u; index <= ReadbackStagings::most_kept; index++)
      stagings.keep(frame(100u + index, bgra, 1024u), &copies[index]);
  CHECK_EQ(stagings.kept(), ReadbackStagings::most_kept);
  CHECK_EQ(copies[0].references(), 0u);
  CHECK(stagings.take(frame(100u, bgra, 1024u)) == nullptr);
  for (std::uint32_t index = 1u; index <= ReadbackStagings::most_kept; index++) {
      CHECK_EQ(copies[index].references(), 1u);
      CHECK(stagings.take(frame(100u + index, bgra, 1024u)) == &copies[index]);
  }
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, copies_are_released_oldest_first_to_stay_under_the_byte_cap_and_a_copy_above_it_is_not_kept)
{ constexpr std::uint64_t third = ReadbackStagings::most_bytes / 3u;
  CountedObject     first, second, third_copy, oversized;
  ReadbackStagings  stagings;
  stagings.keep(frame(1u, bgra, third), &first);
  stagings.keep(frame(2u, bgra, third), &second);
  stagings.keep(frame(3u, bgra, third + 2u), &third_copy);
  CHECK(stagings.kept_bytes() <= ReadbackStagings::most_bytes);
  CHECK_EQ(stagings.kept(), 2u);
  CHECK_EQ(first.references(), 0u);
  CHECK_EQ(second.references(), 1u);
  stagings.keep(frame(4u, bgra, ReadbackStagings::most_bytes + 1u), &oversized);
  CHECK_EQ(oversized.references(), 0u);
  CHECK_EQ(stagings.kept(), 2u);
  stagings.keep(frame(5u, bgra, 0u), nullptr);
  CHECK_EQ(stagings.kept(), 2u);
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, clearing_or_destroying_the_cache_releases_every_kept_copy)
{ CountedObject a, b, c;
  { ReadbackStagings stagings;
    stagings.keep(frame(1u, bgra, 16u), &a);
    stagings.keep(frame(2u, bgra, 16u), &b);
    stagings.clear();
    CHECK_EQ(a.references(), 0u);
    CHECK_EQ(b.references(), 0u);
    CHECK_EQ(stagings.kept(), 0u);
    CHECK_EQ(stagings.kept_bytes(), 0u);
    stagings.keep(frame(3u, bgra, 16u), &c);
    CHECK(stagings.invariants_hold()); }
  CHECK_EQ(c.references(), 0u); }

TEST(readback_stagings, the_invariant_holds_through_a_keep_and_the_take_that_empties_it)
{ CountedObject    copy;
  ReadbackStagings stagings;
  stagings.keep(frame(1u, bgra, 64u), &copy);
  CHECK(stagings.invariants_hold());
  CHECK(stagings.take(frame(1u, bgra, 64u)) == &copy);
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, a_kept_copy_is_charged_to_the_ledger_until_it_is_taken_released_or_cleared)
{ CountedObject    first, second;
  HostRamLedger    ledger;
  ReadbackStagings stagings;
  ledger.budget(1u << 20u);
  stagings.charge_to(&ledger);
  stagings.keep(frame(1u, bgra, 4096u), &first);
  CHECK_EQ(ledger.used(), 4096u);
  CHECK(stagings.take(frame(1u, bgra, 4096u)) == &first);
  CHECK_EQ(ledger.used(), 0u);
  stagings.keep(frame(1u, bgra, 4096u), &first);
  stagings.keep(frame(2u, bgra, 8192u), &second);
  CHECK_EQ(ledger.used(), 4096u + 8192u);
  for (std::uint32_t index = 0u; index < ReadbackStagings::most_kept - 1u; index++) {
      CountedObject filler;
      stagings.keep(frame(10u + index, bgra, 16u), &filler);
      CHECK(stagings.take(frame(10u + index, bgra, 16u)) == &filler);
  }
  CountedObject pusher[ReadbackStagings::most_kept - 1u];
  for (std::uint32_t index = 0u; index < ReadbackStagings::most_kept - 1u; index++)
      stagings.keep(frame(20u + index, bgra, 16u), &pusher[index]);
  CHECK_EQ(first.references(), 0u);
  CHECK_EQ(ledger.used(), 8192u + (ReadbackStagings::most_kept - 1u) * 16u);
  stagings.clear();
  CHECK_EQ(ledger.used(), 0u);
  CHECK_EQ(second.references(), 0u);
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, a_copy_the_ledger_refuses_is_released_and_not_kept)
{ CountedObject    kept, refused;
  HostRamLedger    ledger;
  ReadbackStagings stagings;
  ledger.budget(8192u);
  stagings.charge_to(&ledger);
  stagings.keep(frame(1u, bgra, 4096u), &kept);
  stagings.keep(frame(2u, bgra, 8192u), &refused);
  CHECK_EQ(refused.references(), 0u);
  CHECK_EQ(kept.references(), 1u);
  CHECK_EQ(stagings.kept(), 1u);
  CHECK_EQ(stagings.kept_bytes(), 4096u);
  CHECK_EQ(ledger.used(), 4096u);
  CHECK(stagings.take(frame(2u, bgra, 8192u)) == nullptr);
  CHECK(stagings.invariants_hold()); }

TEST(readback_stagings, moving_to_another_ledger_moves_what_is_kept_and_none_is_released)
{ CountedObject    copy;
  HostRamLedger    before, after;
  ReadbackStagings stagings;
  before.budget(1u << 20u);
  after.budget(1u << 20u);
  stagings.keep(frame(1u, bgra, 4096u), &copy);
  stagings.charge_to(&before);
  CHECK_EQ(before.used(), 4096u);
  stagings.charge_to(&before);
  CHECK_EQ(before.used(), 4096u);
  stagings.charge_to(&after);
  CHECK_EQ(before.used(), 0u);
  CHECK_EQ(after.used(), 4096u);
  CHECK_EQ(copy.references(), 1u);
  stagings.charge_to(nullptr);
  CHECK_EQ(after.used(), 0u);
  CHECK(stagings.take(frame(1u, bgra, 4096u)) == &copy);
  CHECK(stagings.invariants_hold()); }
