// Copyright (c) Advanced Micro Devices, Inc.
// SPDX-License-Identifier: MIT

#pragma once

#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

/// Which call-stack sampler a run with sampling enabled uses.
namespace rocprofsys
{
enum class callstack_sampler
{
    standard,
    legacy,
};

/// The settings that can ask for something that only the legacy sampler does.
struct legacy_request_values
{
    bool        realtime = false;
    bool        overflow = false;
    std::string cputime_tids;
    /// The value of ROCPROFSYS_ENABLE_CATEGORIES, not the resulting enabled categories
    std::string enable_categories;
    bool        use_rocpd = false;
};

/**
 * @brief Whether @p categories lets the legacy sampler collect thread metrics: process
 * sampling and at least one of the thread metric categories.
 */
[[nodiscard]] bool
has_thread_metrics(const std::set<std::string>& categories);

/**
 * @brief The names of the settings that only the legacy sampler can serve.
 */
[[nodiscard]] std::vector<std::string>
find_legacy_sampler_requests(const legacy_request_values& values);

/**
 * @brief Chooses the sampler.
 *
 * @param user_legacy ROCPROFSYS_USE_LEGACY_CALLSTACK_SAMPLER if the user set it.
 * @param requests The result of find_legacy_sampler_requests().
 * @throws std::runtime_error if the user turned the legacy sampler off but @p requests
 * is not empty.
 */
[[nodiscard]] callstack_sampler
select_callstack_sampler(std::optional<bool>          user_legacy,
                         std::span<const std::string> requests);
}  // namespace rocprofsys
