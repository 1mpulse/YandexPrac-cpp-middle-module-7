#pragma once

#include <cstddef>
#include <string>
#include <functional>
#include <optional>

inline constexpr std::size_t max_content_length = 10 * 1024 * 1024;

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback&& callback);

std::pair<std::string, std::string> findHostPort(std::string_view req);

std::optional<size_t> findContentLength(std::string_view rsp);
