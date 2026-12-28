// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#include "core/trace_cache/callstack_decoder.hpp"

#include <gtest/gtest.h>

#include <cstdint>

namespace rocprofsys::trace_cache
{
namespace
{
constexpr std::uint64_t k_previous_ns = 10'000;
constexpr std::uint64_t k_cpu_time_ns = 3'000;
constexpr std::uint64_t k_tick_ns     = 1'000;
// The latest sample of a thread that ran all the time.
constexpr std::uint64_t k_latest_ns = k_previous_ns + k_cpu_time_ns + k_tick_ns;
}  // namespace

TEST(slice_start_test, sample_on_time_starts_at_the_previous_one)
{
    EXPECT_EQ(slice_start(k_previous_ns,
                          { .timestamp_ns = k_previous_ns + k_cpu_time_ns,
                            .cpu_time_ns  = k_cpu_time_ns },
                          k_tick_ns),
              k_previous_ns);
}

// The one before it was late, this one is not.
TEST(slice_start_test, sample_after_less_than_its_cpu_time_starts_at_the_previous_one)
{
    EXPECT_EQ(slice_start(k_previous_ns,
                          { .timestamp_ns = k_previous_ns + k_cpu_time_ns - k_tick_ns,
                            .cpu_time_ns  = k_cpu_time_ns },
                          k_tick_ns),
              k_previous_ns);
}

TEST(slice_start_test, sample_that_is_one_tick_late_starts_at_the_previous_one)
{
    EXPECT_EQ(slice_start(k_previous_ns,
                          { .timestamp_ns = k_latest_ns, .cpu_time_ns = k_cpu_time_ns },
                          k_tick_ns),
              k_previous_ns);
}

TEST(slice_start_test, sample_after_a_longer_time_covers_only_its_cpu_time)
{
    EXPECT_EQ(
        slice_start(k_previous_ns,
                    { .timestamp_ns = k_latest_ns + 1, .cpu_time_ns = k_cpu_time_ns },
                    k_tick_ns),
        k_latest_ns + 1 - k_cpu_time_ns);
}
}  // namespace rocprofsys::trace_cache
