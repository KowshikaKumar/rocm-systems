// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#pragma once

#include <chrono>
#include <cstdint>
#include <ctime>
#include <time.h>

namespace rocprofsys::inline common::clocks::detail
{
/// Reads a POSIX clock; zero if the clock fails. Async-signal-safe
[[nodiscard]] inline std::chrono::nanoseconds
read(clockid_t clock_id) noexcept
{
    timespec specs = {};
    if(clock_gettime(clock_id, &specs) != 0)
    {
        return std::chrono::nanoseconds::zero();
    }
    return std::chrono::seconds{ specs.tv_sec } +
           std::chrono::nanoseconds{ specs.tv_nsec };
}
}  // namespace rocprofsys::inline common::clocks::detail

namespace rocprofsys::inline common::clocks::timeline
{
/// Must match the rocprofiler-sdk host clock so that CPU and SDK events line up in the
/// trace; the SDK backend tests static_assert this.
inline constexpr clockid_t k_timeline_clock_id = CLOCK_BOOTTIME;

/// Absolute timeline clock for CPU and call-stack event stamps.
[[nodiscard]] inline std::chrono::nanoseconds
now() noexcept
{
    return detail::read(k_timeline_clock_id);
}

[[nodiscard]] inline std::uint64_t
now_ns() noexcept
{
    return static_cast<std::uint64_t>(now().count());
}
}  // namespace rocprofsys::inline common::clocks::timeline

namespace rocprofsys::inline common::clocks::thread_cpu
{
/// CPU time used so far by the calling thread (`CLOCK_THREAD_CPUTIME_ID`); zero if
/// the clock fails. Only the difference between two reads on one thread is meaningful.
[[nodiscard]] inline std::chrono::nanoseconds
now() noexcept
{
    return detail::read(CLOCK_THREAD_CPUTIME_ID);
}
}  // namespace rocprofsys::inline common::clocks::thread_cpu

namespace rocprofsys::inline common::clocks::scheduler_tick
{
/// Time between two ticks of the kernel's scheduler (1 / CONFIG_HZ): a timer that
/// measures CPU time is late by up to this time. Zero if the kernel does not tell.
[[nodiscard]] inline std::chrono::nanoseconds
period() noexcept
{
    timespec specs = {};
    // The coarse clock advances once per tick.
    if(clock_getres(CLOCK_MONOTONIC_COARSE, &specs) != 0)
    {
        return std::chrono::nanoseconds::zero();
    }
    return std::chrono::seconds{ specs.tv_sec } +
           std::chrono::nanoseconds{ specs.tv_nsec };
}
}  // namespace rocprofsys::inline common::clocks::scheduler_tick
