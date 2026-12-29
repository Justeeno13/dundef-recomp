#pragma once
// The Guide's log category; Configure adds it to the logger.

#include <rex/logging/log_category.h>

REXLOG_CATEGORY(guide, "Rexglue Guide and RexLiveless")
REXLOG_TABLE(kGuideLog, guide)

#define RG_INFO(...) REXLOG_CAT_INFO(::rex::log::guide, __VA_ARGS__)
#define RG_WARN(...) REXLOG_CAT_WARN(::rex::log::guide, __VA_ARGS__)
#define RG_ERROR(...) REXLOG_CAT_ERROR(::rex::log::guide, __VA_ARGS__)

#include <atomic>
#define RXT(name)                                                        \
  do {                                                                   \
    static std::atomic<int> rxt_count{0};                                \
    if (rxt_count.fetch_add(1) < 300)                                    \
      RG_INFO("TRACE {} {:08X} {:08X} {:08X} {:08X}", name, ctx.r3.u32,  \
              ctx.r4.u32, ctx.r5.u32, ctx.r6.u32);                       \
  } while (0)
