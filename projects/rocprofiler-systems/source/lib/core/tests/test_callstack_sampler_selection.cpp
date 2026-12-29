// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#include "core/callstack_sampler_selection.hpp"

#include "common/env_vars.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using rocprofsys::callstack_sampler;
using rocprofsys::find_legacy_sampler_requests;
using rocprofsys::has_thread_metrics;
using rocprofsys::legacy_request_values;
using rocprofsys::select_callstack_sampler;

namespace env_vars = rocprofsys::env_vars;

using names_t = std::vector<std::string>;

const names_t k_one_request = { env_vars::SAMPLING_REALTIME };

TEST(callstack_sampler_selection, nothing_set_selects_the_standard_sampler)
{
    EXPECT_EQ(select_callstack_sampler(std::nullopt, {}), callstack_sampler::standard);
}

TEST(callstack_sampler_selection, off_without_a_request_selects_the_standard_sampler)
{
    EXPECT_EQ(select_callstack_sampler(false, {}), callstack_sampler::standard);
}

TEST(callstack_sampler_selection, on_selects_the_legacy_sampler)
{
    EXPECT_EQ(select_callstack_sampler(true, {}), callstack_sampler::legacy);
    EXPECT_EQ(select_callstack_sampler(true, k_one_request), callstack_sampler::legacy);
}

TEST(callstack_sampler_selection, request_selects_the_legacy_sampler_if_not_set)
{
    EXPECT_EQ(select_callstack_sampler(std::nullopt, k_one_request),
              callstack_sampler::legacy);
}

TEST(callstack_sampler_selection, request_with_off_set_by_the_user_is_an_error)
{
    EXPECT_THROW((void) select_callstack_sampler(false, k_one_request),
                 std::runtime_error);
}

TEST(callstack_sampler_selection, error_names_every_request)
{
    const names_t requests = { env_vars::SAMPLING_REALTIME, env_vars::SAMPLING_OVERFLOW };
    const auto    names =
        std::string{ env_vars::SAMPLING_REALTIME } + ", " + env_vars::SAMPLING_OVERFLOW;
    const auto expected =
        names +
        " needs the legacy call-stack sampler, but "
        "ROCPROFSYS_USE_LEGACY_CALLSTACK_SAMPLER=OFF is set in the environment or in "
        "the configuration file. Set it to ON or delete it, or remove " +
        names;

    try
    {
        (void) select_callstack_sampler(false, requests);
        FAIL() << "No exception";
    } catch(const std::runtime_error& error)
    {
        EXPECT_EQ(error.what(), expected);
    }
}

TEST(callstack_sampler_selection, default_values_are_no_request)
{
    EXPECT_EQ(find_legacy_sampler_requests({ .use_rocpd = true }), names_t{});
}

TEST(callstack_sampler_selection, realtime_is_a_request)
{
    EXPECT_EQ(find_legacy_sampler_requests({ .realtime = true }),
              names_t{ env_vars::SAMPLING_REALTIME });
}

TEST(callstack_sampler_selection, overflow_is_a_request)
{
    EXPECT_EQ(find_legacy_sampler_requests({ .overflow = true }),
              names_t{ env_vars::SAMPLING_OVERFLOW });
}

TEST(callstack_sampler_selection, cputime_thread_ids_are_a_request)
{
    EXPECT_EQ(find_legacy_sampler_requests({ .cputime_tids = "0" }),
              names_t{ env_vars::SAMPLING_CPUTIME_TIDS });
}

TEST(callstack_sampler_selection, each_thread_metric_category_is_a_request)
{
    for(const auto* category : { "thread_cpu_time", "thread_peak_memory",
                                 "thread_context_switch", "thread_page_fault" })
    {
        const auto requests = find_legacy_sampler_requests(
            { .enable_categories = std::string{ "process_sampling, " } + category,
              .use_rocpd         = true });
        EXPECT_EQ(requests, names_t{ env_vars::ENABLE_CATEGORIES }) << category;
    }
}

TEST(callstack_sampler_selection, metric_category_without_process_sampling_is_no_request)
{
    EXPECT_EQ(find_legacy_sampler_requests(
                  { .enable_categories = "thread_cpu_time", .use_rocpd = true }),
              names_t{});
}

TEST(callstack_sampler_selection, metric_category_without_rocpd_is_no_request)
{
    EXPECT_EQ(find_legacy_sampler_requests(
                  { .enable_categories = "process_sampling;thread_cpu_time",
                    .use_rocpd         = false }),
              names_t{});
}

TEST(callstack_sampler_selection, thread_metrics_need_a_metric_category)
{
    EXPECT_FALSE(has_thread_metrics({ "process_sampling", "host" }));
    EXPECT_TRUE(has_thread_metrics({ "process_sampling", "thread_page_fault" }));
}
}  // namespace
