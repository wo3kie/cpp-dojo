/*
 * Website:
 *      https://github.com/wo3kie/cpp-dojo
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

/*
 * A simple UDP server built on boost::asio coroutines.
 *
 * This is an educational version: the server handles exactly ONE datagram
 * (receive -> process -> send) and then exits. This is intentional. A real
 * server would wrap the three steps in a loop, but a single pass makes the
 * control flow finite and lets STEPS below verify every transition.
 *
 * "process" converts the message to upper case, so a client sees "HELLO"
 * in reply to "hello".
 *
 * main
 *  ├─ main/step                                     -> 1
 *  ├─ co_spawn(serve)
 *  │   └─ schedules serve(), does NOT run it
 *  ├─ main/step                                     -> 2
 *  ├─ post(handler)
 *  │
 *  ├─ io.run()
 *  │   ├─ serve()                                   -> 3
 *  │   │   └─ receive()                             -> 4
 *  │   │       └─ co_await async_receive_from
 *  │   │           └─ suspend, return to io.run()
 *  │   │
 *  │   ├─ posted handler                            -> 5
 *  │   │   (io.run() has control, the coroutine is parked, waiting for a datagram)
 *  │   │
 *  │   │   ... datagram arrives, epoll wakes io.run() ...
 *  │   │
 *  │   ├─ asio resumes receive() via its coroutine handle
 *  │   │   └─ receive() continues                   -> 6
 *  │   │       └─ co_return, back to serve()
 *  │   │
 *  │   ├─ serve()                                   -> 7
 *  │   ├─ process()                                 -> 8
 *  │   ├─ serve()                                   -> 9
 *  │   │
 *  │   ├─ send()                                    -> 10
 *  │   │   └─ co_await async_send_to
 *  │   │       └─ suspend, return to io.run()
 *  │   │
 *  │   ├─ asio resumes send() via its coroutine handle
 *  │   │   └─ send() continues                      -> 11
 *  │   │       └─ co_return, back to serve()
 *  │   │
 *  │   ├─ serve()                                   -> 12
 *  │   └─ co_spawn completion handler               -> 13
 *  │
 *  └─ main/step                                     -> 14
 *
 * Try it:
 *      ./co_asio [port]
 *      echo "hello" | nc -u -q1 127.0.0.1 9000
 */

#ifdef NDEBUG
#error "co_asio relies on assert() side effects - build without NDEBUG"
#endif

#include <boost/asio.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <string>

namespace asio = boost::asio;
using udp = asio::ip::udp;

/*
 * STEPS makes the execution order visible and verifiable. Each assertion
 * marks a specific point in the control flow, including every hop between
 * main, io.run() and the coroutines. Everything runs on a single thread, so
 * the order is deterministic.
 */

int STEPS = 0;

constexpr std::uint16_t DEFAULT_PORT = 9000;
constexpr std::size_t MAX_UDP_PAYLOAD_SIZE = 65507;

struct Datagram {
  std::string _data;
  udp::endpoint _sender;
};

/*
 * receive(): wait for a single datagram.
 *
 * Errors are not handled here. With plain use_awaitable a failed operation
 * makes co_await throw std::system_error, which travels up through serve()
 * to the co_spawn completion handler.
 */

asio::awaitable<Datagram> receive(udp::socket& socket) {
  assert(++STEPS == 4);

  std::array<char, MAX_UDP_PAYLOAD_SIZE> buffer;
  Datagram request;

  auto awaitable = socket.async_receive_from(asio::buffer(buffer), request._sender, asio::use_awaitable);

  /*
   * There may be no data on the network yet. In that case the coroutine is
   * suspended here and control goes back to whoever resumed it last, which is
   * io.run(). Asio keeps the coroutine handle in the completion handler of the
   * pending operation and calls resume() on it once the datagram has arrived.
   */

  const std::size_t size = co_await std::move(awaitable);

  assert(++STEPS == 6);

  request._data.assign(buffer.data(), size);

  co_return request;
}

/*
 * process(): turn a request into a response. This is the place for any real
 * logic, here it is just upper-casing.
 */

std::string process(std::string request) {
  assert(++STEPS == 8);

  std::transform(request.begin(), request.end(), request.begin(), [](unsigned char c) { //
    return std::toupper(c);
  });

  return request;
}

/*
 * send(): send the response back to whoever sent the request.
 */

asio::awaitable<void> send(udp::socket& socket, const std::string& response, const udp::endpoint& receiver) {
  assert(++STEPS == 10);

  auto awaitable = socket.async_send_to(asio::buffer(response), receiver, asio::use_awaitable);

  /*
   * Same story as in receive(): the coroutine is suspended, control returns
   * to io.run() and asio resumes the coroutine when the send has completed.
   */

  co_await std::move(awaitable);

  assert(++STEPS == 11);
}

asio::awaitable<void> serve(udp::socket socket) {
  assert(++STEPS == 3);
  const Datagram request = co_await receive(socket);
  assert(++STEPS == 7);
  const std::string response = process(request._data);
  assert(++STEPS == 9);
  co_await send(socket, response, request._sender);
  assert(++STEPS == 12);
}

int main(int argc, char* argv[]) {
  const std::uint16_t port = argc > 1 //
                                 ? static_cast<std::uint16_t>(std::stoi(argv[1]))
                                 : DEFAULT_PORT;

  try {
    asio::io_context io;

    udp::socket socket{io, udp::endpoint{udp::v4(), port}};
    std::cout << "UDP server listening on port " << port << '\n';

    assert(++STEPS == 1);

    /*
     * `co_spawn` is the entry point into the coroutine world. It takes ownership
     * of the `serve()` coroutine and schedules its start on the `io_context`. Nothing
     * runs until `io.run()` is called, which is what the assertions 1 and 2 prove.
     * When the coroutine finishes, the completion handler receives a non-null
     * exception_ptr if it ended with an exception, which is rethrown here so that
     * `io.run()` fails and `main()` can report it.
     */

    auto coroutine = serve(std::move(socket));

    asio::co_spawn(io, std::move(coroutine), [](std::exception_ptr error) {
      assert(++STEPS == 13);

      if(error) {
        std::rethrow_exception(error);
      }
    });

    assert(++STEPS == 2);

    /*
     * Handlers run in FIFO order. This one is queued right after the start of
     * serve(), so it can only run once serve() has been suspended in
     * receive() and io.run() has regained control. It marks that moment.
     */

    asio::post(io, [] {
      assert(++STEPS == 5);
    });

    io.run();

    assert(++STEPS == 14);
  } catch(const std::exception& error) {
    std::cerr << "UDP server failed: " << error.what() << '\n';
    return 1;
  }
}
