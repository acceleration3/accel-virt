#ifndef AV_READBACK_STAGINGS_HPP
#define AV_READBACK_STAGINGS_HPP

#include "executor/d3d/readback_shape.hpp"

#include <stdint.h>

struct IUnknown;

namespace av {

class ByteLedger;

// The CPU-readable copies a guest's reads go through, kept between reads: a guest that reads every frame back reads
// the same shape each time, and creating the copy cost 0.4 to 2.5 ms of every read, more on a GPU without LLC, where
// the driver sets up and flushes every page of a new buffer.
class ReadbackStagings {
public:
    static constexpr uint32_t most_kept = 4u;
    // A session keeps at most this much; what it keeps is also charged to the host-RAM ledger every session shares,
    // so the copies of many sessions together stay within the host's budget.
    static constexpr uint64_t most_bytes = uint64_t{64} << 20u;

    ReadbackStagings();
    ~ReadbackStagings();
    ReadbackStagings(const ReadbackStagings &) = delete;
    ReadbackStagings &operator=(const ReadbackStagings &) = delete;

    IUnknown *take(const ReadbackShape &shape);
    void      keep(const ReadbackShape &shape, IUnknown *staging);
    void      clear();
    void      charge_to(ByteLedger *ledger);

    uint32_t kept() const;
    uint64_t kept_bytes() const;
    bool     invariants_hold() const;

private:
    void drop_oldest();

    IUnknown     *stagings_[most_kept];
    ReadbackShape shapes_[most_kept];
    uint64_t      kept_at_[most_kept];
    uint32_t      count_;
    uint64_t      bytes_;
    uint64_t      clock_;
    ByteLedger   *ledger_;
};

}

#endif
