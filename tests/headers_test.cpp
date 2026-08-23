#include <gtest/gtest.h>
#include "headers.h"

#include <string>
#include <utility>
#include <vector>

TEST(iterHeaders, Empty)
{
    size_t headers_count = 0;

    iterHeaders("", [&headers_count](std::string_view, std::string_view)
    {
        ++headers_count;
    });

    EXPECT_EQ(headers_count, 0);
}

TEST(iterHeaders, SkipRequestLine)
{
    size_t headers_count = 0;

    iterHeaders("GET / HTTP/1.1\r\n\r\n", [&headers_count](std::string_view, std::string_view)
    {
        ++headers_count;
    });

    EXPECT_EQ(headers_count, 0);
}

TEST(iterHeaders, SingleHeader)
{
    std::vector<std::pair<std::string, std::string>> headers;

    iterHeaders("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n", [&headers](std::string_view name, std::string_view value)
    {
        headers.emplace_back(name, value);
    });

    ASSERT_EQ(headers.size(), 1);
    EXPECT_EQ(headers[0].first, "Host");
    EXPECT_EQ(headers[0].second, "example.com");
}

TEST(iterHeaders, MultipleHeaders)
{
    std::vector<std::pair<std::string, std::string>> headers;

    iterHeaders("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 16\r\n\r\nHelloYandexPracc", [&headers](std::string_view name, std::string_view value)
    {
        headers.emplace_back(name, value);
    });

    ASSERT_EQ(headers.size(), 2);
    EXPECT_EQ(headers[0].first, "Content-Type");
    EXPECT_EQ(headers[0].second, "text/plain");
    EXPECT_EQ(headers[1].first, "Content-Length");
    EXPECT_EQ(headers[1].second, "16");
}

TEST(iterHeaders, MultipleSameHeaders)
{
    std::vector<std::pair<std::string, std::string>> headers;

    iterHeaders("GET / HTTP/1.1\r\nX-Test: first\r\nX-Test: second\r\n\r\n", [&headers](std::string_view name, std::string_view value)
    {
        headers.emplace_back(name, value);
    });

    ASSERT_EQ(headers.size(), 2);
    EXPECT_EQ(headers[0].first, "X-Test");
    EXPECT_EQ(headers[0].second, "first");
    EXPECT_EQ(headers[1].first, "X-Test");
    EXPECT_EQ(headers[1].second, "second");
}

TEST(findHostPort, Simple)
{
    const auto host_port = findHostPort("GET / HTTP/1.1\r\nHost: example.com:8080\r\n\r\n");

    EXPECT_EQ(host_port.first, "example.com");
    EXPECT_EQ(host_port.second, "8080");
}

TEST(findHostPort, NoHost)
{
    const auto host_port = findHostPort("GET / HTTP/1.1\r\nAccept: text/plain\r\n\r\n");

    EXPECT_TRUE(host_port.first.empty());
    EXPECT_TRUE(host_port.second.empty());
}

TEST(findHostPort, DefaultPort)
{
    const auto host_port = findHostPort("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");

    EXPECT_EQ(host_port.first, "example.com");
    EXPECT_EQ(host_port.second, "80");
}

TEST(findContentLength, Simple)
{
    const auto content_length = findContentLength("HTTP/1.1 200 OK\r\nContent-Length: 4096\r\n\r\n");

    ASSERT_TRUE(content_length.has_value());
    EXPECT_EQ(content_length.value(), 4096);
}

TEST(findContentLength, NoContentLength)
{
    const auto content_length = findContentLength("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n");

    EXPECT_FALSE(content_length.has_value());
}

TEST(findContentLength, EmptyBody)
{
    const auto content_length = findContentLength("HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n");

    ASSERT_TRUE(content_length.has_value());
    EXPECT_EQ(content_length.value(), 0);
}

TEST(findContentLength, InvalidValue)
{
    const auto content_length = findContentLength("HTTP/1.1 200 OK\r\nContent-Length: invalid\r\n\r\n");

    EXPECT_FALSE(content_length.has_value());
}
