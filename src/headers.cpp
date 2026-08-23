#include "headers.h"

#include <charconv>
#include <ranges>
#include <string>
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

        std::string_view name_view = header_view.substr(0, colon_position);
        std::string_view value = header_view.substr(colon_position + 1);

        while (!name_view.empty() && (name_view.front() == ' ' || name_view.front() == '\t'))
            name_view.remove_prefix(1);

        while (!name_view.empty() && (name_view.back() == ' ' || name_view.back() == '\t'))
            name_view.remove_suffix(1);

        std::string name(name_view);

        for (char& character : name)
        {
            if (character >= 'A' && character <= 'Z')
                character += 'a' - 'A';
        }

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
        if (name != "host")
            return;

        const size_t colon_position = value.find(':');

        if (colon_position == std::string_view::npos)
        {
            host_port.first = value;
            host_port.second = "80";
            return;
        }

        const std::string_view host = value.substr(0, colon_position);
        const std::string_view port = value.substr(colon_position + 1);

        uint16_t port_number = 0;
        const auto [end, error] = std::from_chars(port.begin(), port.end(), port_number);

        if (error != std::errc{} || end != port.end() || port_number == 0)
            return;

        host_port.first = host;
        host_port.second = port;
    });

    return host_port;
}

std::optional<size_t> findContentLength(std::string_view rsp)
{
    std::optional<size_t> content_length;

    iterHeaders(rsp, [&content_length](const std::string_view name, const std::string_view value)
    {
        if (name != "content-length")
            return;

        try
        {
            const auto parsed_content_length = std::stoull(std::string(value));

            if (parsed_content_length > max_content_length)
            {
                content_length = std::nullopt;
                return;
            }

            content_length = parsed_content_length;
        }
        catch (const std::exception&)
        {
            content_length = std::nullopt;
        }
    });

    return content_length;
}
