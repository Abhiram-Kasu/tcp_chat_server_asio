//
// echo_server.cpp
// ~~~~~~~~~~~~~~~
//
// Copyright (c) 2003-2022 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <__ostream/print.h>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/write.hpp>
#include <iostream>
#include <print>
#include <ranges>
#include <string_view>

using boost::asio::awaitable;
using boost::asio::co_spawn;
using boost::asio::detached;
using boost::asio::use_awaitable;
using boost::asio::ip::tcp;

#if defined(ASIO_ENABLE_HANDLER_TRACKING)
#define use_awaitable                                                          \
  asio::use_awaitable_t(__FILE__, __LINE__, __PRETTY_FUNCTION__)
#endif

awaitable<void> echo(tcp::socket socket) {
  try {
    std::println("Echo handler started for client");
    std::vector<char> buffer(64);
    std::vector<char> totalBuffer{};

    for (;;) {
      auto n = co_await socket.async_read_some(boost::asio::buffer(buffer),
                                               use_awaitable);

      std::println("Read {} bytes from client", n);

      totalBuffer.append_range(buffer | std::ranges::views::take(n));

      std::println("Full output: {}", std::string_view(totalBuffer));

      if (n == 0) {
        std::println("Client sent 0 bytes, disconnecting");
        break;
      }

      co_await async_write(socket, boost::asio::buffer(buffer, n),
                           use_awaitable);
      std::println("Echoed {} bytes back to client", n);

      // If we read close to the full buffer size, grow it
      if (n >= buffer.size() * 0.95) {
        const auto oldSize = buffer.size();
        buffer.resize(oldSize * 2);
        std::println("Buffer almost full, growing from {} to {} bytes", oldSize,
                     buffer.size());
      }
    }
  } catch (const boost::system::system_error &e) {
    // Only log if it's not a normal disconnect
    if (e.code() != boost::asio::error::eof &&
        e.code() != boost::asio::error::operation_aborted) {
      std::println("echo Exception: {}", e.what());
    } else {
      std::println("Client disconnected gracefully");
    }
  } catch (const std::exception &e) {
    std::println("echo Exception: {}", e.what());
  }
  std::println("Echo handler finished");
}

awaitable<void> listener(boost::asio::ip::tcp protocol = tcp::v4(),
                         boost::asio::ip::port_type port_num = 55555) {
  auto executor = co_await boost::asio::this_coro::executor;
  auto acceptor = tcp::acceptor(executor, {protocol, port_num});
  std::println("waiting for connections...");
  for (;;) {
    auto socket = co_await acceptor.async_accept(use_awaitable);
    std::println("Accepted connection at: ",
                 socket.local_endpoint().address().to_string());
    co_spawn(executor, echo(std::move(socket)), detached);
  }
}

int main() {
  try {
    std::println("Starting server...");
    auto io_context = boost::asio::io_context{1};

    boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
    signals.async_wait([&](boost::system::error_code code, auto) {
      std::println("Stopping server with code: {}", code.what());
      io_context.stop();
    });

    std::println("Spawning listener coroutine...");
    co_spawn(io_context, listener(tcp::v4(), 4040), [](std::exception_ptr e) {
      if (e) {
        try {
          std::rethrow_exception(e);
        } catch (const std::exception &ex) {
          std::println("Listener exception: {}", ex.what());
        }
      }
    });

    std::println("Running io_context...");
    io_context.run();
    std::println("io_context finished");
  } catch (std::exception &e) {
    std::println("Exception: {}", e.what());
  }
}
