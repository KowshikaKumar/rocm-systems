// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#include "core/callstack_sampler_selection.hpp"

#include "common/delimit.hpp"
#include "common/env_vars.hpp"

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <algorithm>
#include <array>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace rocprofsys
{
namespace
{
constexpr auto k_thread_metric_categories =
    std::to_array<std::string_view>({ "thread_cpu_time", "thread_peak_memory",
                                      "thread_context_switch", "thread_page_fault" });
}  // namespace

bool
has_thread_metrics(const std::set<std::string>& categories)
{
    return categories.contains("process_sampling") &&
           std::ranges::any_of(k_thread_metric_categories, [&](std::string_view name) {
               return categories.contains(std::string{ name });
           });
}

std::vector<std::string>
find_legacy_sampler_requests(const legacy_request_values& values)
{
    auto requests = std::vector<std::string>{};
    if(values.realtime)
    {
        requests.emplace_back(env_vars::SAMPLING_REALTIME);
    }
    if(values.overflow)
    {
        requests.emplace_back(env_vars::SAMPLING_OVERFLOW);
    }
    if(!values.cputime_tids.empty())
    {
        requests.emplace_back(env_vars::SAMPLING_CPUTIME_TIDS);
    }
    // The legacy sampler writes its thread metrics to rocpd only
    if(values.use_rocpd && has_thread_metrics(delimit<std::set<std::string>>(
                               values.enable_categories, " ,;:\n\t")))
    {
        requests.emplace_back(env_vars::ENABLE_CATEGORIES);
    }
    return requests;
}

callstack_sampler
select_callstack_sampler(std::optional<bool>          user_legacy,
                         std::span<const std::string> requests)
{
    if(user_legacy.value_or(false))
    {
        return callstack_sampler::legacy;
    }
    if(requests.empty())
    {
        return callstack_sampler::standard;
    }
    if(user_legacy.has_value())
    {
        auto const names = fmt::format("{}", fmt::join(requests, ", "));
        throw std::runtime_error(fmt::format(
            "{0} needs the legacy call-stack sampler, but {1}=OFF is set in the "
            "environment or in the configuration file. Set it to ON or delete it, or "
            "remove {0}",
            names, env_vars::USE_LEGACY_CALLSTACK_SAMPLER));
    }
    return callstack_sampler::legacy;
}
}  // namespace rocprofsys
