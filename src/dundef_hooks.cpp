// dundef - ReXGlue Recompiled Project
//
// Fixes a crash on map changes, mostly seen when an online game returns to the
// tavern.

#include <array>
#include <atomic>
#include <bit>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/stack.h>

#include "generated/default/dundef_funcs.h"

// Reallocates the data of a TArray to `max` elements with the game's allocator.
REX_IMPORT(sub_82202B70, ArrayRealloc, void(u32, u32, u32));

namespace dundef {
namespace {

// FRawDistributionLookupTable, the values an effect looks up.
constexpr u32 kTableData = 0x04;
constexpr u32 kTableNum = 0x08;

// More than the largest element, which is two vectors.
constexpr u32 kZeroCount = 16;

std::atomic<bool> g_started{false};
std::atomic<bool> g_logged{false};
std::atomic<u32> g_zeros{0};

// Allocates a few zeros in guest memory. They stay for the whole run.
void AllocateZeros(PPCContext& ctx, u8* base) {
  rex::ppc::StackFrame frame(ctx, base);
  const u32 array = frame.Push<std::array<u32, 4>>().GetGuestAddress();
  std::memset(base + array, 0, sizeof(std::array<u32, 4>));
  ArrayRealloc(ctx, base, array, kZeroCount, sizeof(f32));
  u32 data;
  std::memcpy(&data, base + array, sizeof(data));
  data = std::byteswap(data);
  if (!data) return;
  std::memset(base + data, 0, kZeroCount * sizeof(f32));
  g_zeros = data;
}

// While a map unloads, the render thread can still draw an effect whose lookup table is already
// emptied. The game then reads the element before the start of nothing, at 0xFFFFFFFC. Gives such
// a table zeros instead. Returns false for a normal table.
bool EmptyTableEntry(PPCContext& ctx, u8* base) {
  const u32 table = ctx.r3.u32;
  u32 data;
  u32 count;
  std::memcpy(&data, base + table + kTableData, sizeof(data));
  std::memcpy(&count, base + table + kTableNum, sizeof(count));
  if (data != 0 && static_cast<i32>(std::byteswap(count)) > 0) return false;

  const u32 zeros = g_zeros;
  if (!zeros) return false;
  const u32 entry = std::byteswap(zeros);
  std::memcpy(base + ctx.r5.u32, &entry, sizeof(entry));
  std::memcpy(base + ctx.r6.u32, &entry, sizeof(entry));
  std::memset(base + ctx.r7.u32, 0, sizeof(f32));
  if (!g_logged.exchange(true)) {
    REXLOG_INFO("crash fix: skipped an effect that was already unloaded");
  }
  return true;
}

}  // namespace
}  // namespace dundef

// FRawDistributionLookupTable::GetEntry(time, out entry1, out entry2, out alpha)
REX_HOOK_RAW(sub_82201460) {
  if (!dundef::g_started.exchange(true)) {
    dundef::AllocateZeros(ctx, base);
    REXLOG_INFO("crash fix: ready");
  }
  if (dundef::EmptyTableEntry(ctx, base)) return;
  __imp__sub_82201460(ctx, base);
}
