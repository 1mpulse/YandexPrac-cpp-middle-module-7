#include "headers.h"

#include <ranges>
#include <string_view>

using namespace std::string_view_literals;

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback&& callback)
{
    bool request_line = true;

    for (auto header : req | std::views::split("\r\n"sv))
    {
        if (request_line)
        {
            request_line = false;
            continue;
        }

        if (header.empty())
            break;

        std::string_view header_view(header.begin(), header.end());
        const size_t colon_position = header_view.find(':');

        if (colon_position == std::string_view::npos)
            continue;

        const std::string_view name = header_view.substr(0, colon_position);
        std::string_view value = header_view.substr(colon_position + 1);

        while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
            value.remove_prefix(1);

        while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
            value.remove_suffix(1);

        callback(name, value);
    }
}

std::pair<std::string, std::string> findHostPort(std::string_view req)
{
    std::pair<std::string, std::string> host_port;

    iterHeaders(req, [&host_port](const std::string_view name, std::string_view value)
    {
        if (name != "Host")
            return;

        const size_t colon_position = value.find(':');

        if (colon_position == std::string_view::npos)
        {
            host_port.first = value;
            host_port.second = "80";
            return;
        }

        host_port.first = value.substr(0, colon_position);
        host_port.second = value.substr(colon_position + 1);
    });

    return host_port;
}

std::optional<size_t> findContentLength(std::string_view rsp)
{
    std::optional<size_t> content_length;

    iterHeaders(rsp, [&content_length](const std::string_view name, const std::string_view value)
    {
        if (name != "Content-Length")
            return;

        try
        {
            content_length = std::stoull(std::string(value));
        }
        catch (const std::exception&)
        {
            content_length = std::nullopt;
        }
    });

    return content_length;
}
