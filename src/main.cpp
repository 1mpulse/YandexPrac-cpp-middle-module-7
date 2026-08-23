#include "headers.h"

#include <boost/asio.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <string_view>
#include <iostream>
#include <algorithm>
#include <array>
#include <format>
#include <print>
#include <stdexcept>

using boost::asio::io_service;
using boost::asio::co_spawn;
using boost::asio::async_read_until;
using boost::asio::awaitable;
using boost::asio::use_awaitable;
using boost::system::error_code;
using boost::asio::buffer;
using boost::asio::dynamic_buffer;
using boost::asio::transfer_at_least;
using boost::asio::ip::tcp;


constexpr std::string_view delimiter = "\r\n\r\n";


awaitable<void> session(tcp::socket client_socket, io_service& io_service)
{
    tcp::socket site_socket(io_service);

    try
    {
        std::string client_headers;

        co_await async_read_until(client_socket, dynamic_buffer(client_headers), delimiter, use_awaitable);

        auto [host, port] = findHostPort(client_headers);

        if (host.empty())
        {
            throw std::runtime_error("Host header invalid");
        }

        tcp::resolver resolver(io_service);

        auto endpoints = co_await resolver.async_resolve(host, port, use_awaitable);

        co_await boost::asio::async_connect(site_socket, endpoints, use_awaitable);

        co_await boost::asio::async_write(site_socket, buffer(client_headers), use_awaitable);

        std::string site_response;

        co_await async_read_until(site_socket, dynamic_buffer(site_response), delimiter, use_awaitable);

        std::optional<size_t> content_length = findContentLength(site_response);
        size_t body_size = content_length.value_or(0);

        size_t headers_end = site_response.find(delimiter) + delimiter.size();
        size_t received_body_size = site_response.size() - headers_end;

        co_await boost::asio::async_write(client_socket, buffer(site_response), use_awaitable);

        size_t remaining_body_size = 0;

        if (body_size > received_body_size)
        {
            remaining_body_size = body_size - received_body_size;
        }

        std::array<char, 8192> body_buffer{};

        while (remaining_body_size > 0)
        {
            size_t part_size = std::min(remaining_body_size, body_buffer.size());

            // size_t read_size = co_await boost::asio::async_read(site_socket, buffer(body_buffer.data(), part_size), use_awaitable);
            size_t read_size = co_await boost::asio::async_read(
                site_socket, buffer(body_buffer.data(), part_size),
                transfer_at_least(1), use_awaitable);

            co_await boost::asio::async_write(client_socket, buffer(body_buffer.data(), read_size), use_awaitable);

            remaining_body_size -= read_size;
        }
    }
    catch (const std::exception& e)
    {
        // std::cerr << "Session exception: " << e.what() << std::endl;
        std::string message = std::format("Session exception: {}", e.what());
        std::println(stderr, "{}", message);
    }

    error_code ec;

    if (error_code site_close_error = site_socket.close(ec))
    {
        // std::cerr << "Site error: " << site_close_error.message() << std::endl;
        std::println(stderr, "Site error: {}", site_close_error.message());
    }

    if (error_code client_close_error = client_socket.close(ec))
    {
        // std::cerr << "Client error: " << client_close_error.message() << std::endl;
        std::println(stderr, "Client error: {}", client_close_error.message());
    }

    co_return;
}

class Server
{
public:
  Server(io_service& io_service, short port)
    : io_service_(io_service)
    , acceptor_(io_service, tcp::endpoint(tcp::v4(), port))
    , socket_(io_service)
  {
    do_accept();
  }

private:
  void do_accept()
  {
    acceptor_.async_accept(socket_,
      [this](error_code ec)
      {
          if (!ec)
          {
            co_spawn(io_service_, session(std::move(socket_), io_service_), boost::asio::detached);
          }

          do_accept();
      }
    );
  }

  io_service& io_service_;
  tcp::acceptor acceptor_;
  tcp::socket socket_;
};

int main(int argc, char* argv[]) {
  try {
    if (argc != 2) {
      std::cerr << "Usage: proxy_server";
      std::cerr << " <listen_port>\n";
      return 1;
    }
    io_service io_service(1);
    Server server(io_service, std::atoi(argv[1]));
    io_service.run();

  } catch (const std::exception& e) {
    std::cerr << "Exception: " << e.what() << std::endl;
  }
}
