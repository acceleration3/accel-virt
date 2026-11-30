#include "executor/d3d/readback_stagings.hpp"

#include "core/trace/function_scope.hpp"
#include "executor/byte_ledger.hpp"

#include "executor/shim/d3d_headers.hpp"

namespace av {

ReadbackStagings::ReadbackStagings() : stagings_{}, shapes_{}, kept_at_{}, count_(0u), bytes_(0u), clock_(0u), ledger_(nullptr)
{
    AV_SCOPE("ReadbackStagings::ReadbackStagings");
}

ReadbackStagings::~ReadbackStagings()
{
    AV_SCOPE("ReadbackStagings::~ReadbackStagings");
    clear();
}

IUnknown *ReadbackStagings::take(const ReadbackShape &shape)
{
    AV_SCOPE("ReadbackStagings::take");
    for (uint32_t index = 0u; index < count_; index++) {
        if (!shapes_[index].matches(shape)) continue;
        IUnknown *const found = stagings_[index];
        bytes_ -= shapes_[index].bytes();
        if (ledger_ != nullptr) ledger_->give(shapes_[index].bytes());
        count_--;
        stagings_[index] = stagings_[count_];
        shapes_[index] = shapes_[count_];
        kept_at_[index] = kept_at_[count_];
        stagings_[count_] = nullptr;
        return found;
    }
    return nullptr;
}

void ReadbackStagings::keep(const ReadbackShape &shape, IUnknown *staging)
{
    AV_SCOPE("ReadbackStagings::keep");
    if (staging == nullptr) return;
    if (shape.bytes() > most_bytes) {
        staging->Release();
        return;
    }
    while (count_ != 0u && (count_ == most_kept || bytes_ + shape.bytes() > most_bytes)) drop_oldest();
    if (ledger_ != nullptr && !ledger_->take(shape.bytes())) {
        staging->Release();
        return;
    }
    stagings_[count_] = staging;
    shapes_[count_] = shape;
    kept_at_[count_] = ++clock_;
    bytes_ += shape.bytes();
    count_++;
}

void ReadbackStagings::clear()
{
    AV_SCOPE("ReadbackStagings::clear");
    while (count_ != 0u) drop_oldest();
}

void ReadbackStagings::charge_to(ByteLedger *ledger)
{
    AV_SCOPE("ReadbackStagings::charge_to");
    if (ledger == ledger_) return;
    if (ledger_ != nullptr) ledger_->give(bytes_);
    if (ledger != nullptr) ledger->hold(bytes_);
    ledger_ = ledger;
}

void ReadbackStagings::drop_oldest()
{
    AV_SCOPE("ReadbackStagings::drop_oldest");
    uint32_t oldest = 0u;
    for (uint32_t index = 1u; index < count_; index++)
        if (kept_at_[index] < kept_at_[oldest]) oldest = index;
    stagings_[oldest]->Release();
    bytes_ -= shapes_[oldest].bytes();
    if (ledger_ != nullptr) ledger_->give(shapes_[oldest].bytes());
    count_--;
    stagings_[oldest] = stagings_[count_];
    shapes_[oldest] = shapes_[count_];
    kept_at_[oldest] = kept_at_[count_];
    stagings_[count_] = nullptr;
}

uint32_t ReadbackStagings::kept() const
{
    AV_SCOPE("ReadbackStagings::kept");
    return count_;
}

uint64_t ReadbackStagings::kept_bytes() const
{
    AV_SCOPE("ReadbackStagings::kept_bytes");
    return bytes_;
}

bool ReadbackStagings::invariants_hold() const
{
    AV_SCOPE("ReadbackStagings::invariants_hold");
    if (count_ > most_kept || bytes_ > most_bytes) return false;
    uint64_t bytes = 0u;
    for (uint32_t index = 0u; index < most_kept; index++) {
        if ((stagings_[index] != nullptr) != (index < count_)) return false;
        if (index < count_) bytes += shapes_[index].bytes();
    }
    return bytes == bytes_;
}

}
