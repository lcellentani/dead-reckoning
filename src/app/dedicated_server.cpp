// The server as its own program, for playing over a network. It has no window, and runs on Windows and on Linux.
//
//   dead_reckoning_server                 wait for players on the default port
//   dead_reckoning_server --port 5000     on another port
//   dead_reckoning_server --local         only for players on this computer

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <optional>
#include <string_view>
#include <thread>

#include "net/udp_link.h"
#include "server/server.h"
#include "sim/tick.h"
#include "world/test_level.h"

namespace {

using namespace dr;

struct Arguments {
    std::uint16_t port = net::kDefaultPort;
    net::UdpServer::Reach reach = net::UdpServer::Reach::Network;
};

std::optional<Arguments> read_arguments(int argc, char** argv) {
    Arguments arguments;
    for (int i = 1; i < argc; ++i) {
        const std::string_view name = argv[i];
        if (name == "--local") {
            arguments.reach = net::UdpServer::Reach::ThisComputer;
        } else if (name == "--port" && i + 1 < argc) {
            const std::string_view value = argv[++i];
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), arguments.port);
            if (error != std::errc{} || end != value.data() + value.size()) {
                return std::nullopt;
            }
        } else {
            return std::nullopt;
        }
    }
    return arguments;
}

void print_who_came_and_went(const sim::GameState& before, const server::Server& server) {
    for (std::size_t ship = 0; ship < before.ships.size(); ++ship) {
        const bool now_active = server.state.ships[ship].active;
        if (before.ships[ship].active == now_active) {
            continue;
        }
        const char* const what = now_active                                        ? "joined"
                                 : server.departures[ship] == net::Departure::Left ? "left"
                                                                                   : "lost connection";
        std::printf("Player %zu %s\n", ship + 1, what);
        std::fflush(stdout);
    }
}

[[noreturn]] void run(server::Server& server) {
    using Clock = std::chrono::steady_clock;
    constexpr auto kTick =
        std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(sim::kTickSeconds));
    // After a longer pause than this, such as a computer that slept, the game goes on from where it was. Catching up
    // would make it race.
    constexpr auto kLongestCatchUp = std::chrono::milliseconds(250);

    Clock::time_point next_tick = Clock::now();
    while (true) {
        const sim::GameState before = server.state;
        server::tick(server);
        print_who_came_and_went(before, server);

        next_tick += kTick;
        if (Clock::now() > next_tick + kLongestCatchUp) {
            next_tick = Clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::optional<Arguments> arguments = read_arguments(argc, argv);
    if (!arguments) {
        std::fputs("usage: dead_reckoning_server [--port <number>] [--local]\n", stderr);
        return 2;
    }
    try {
        net::UdpServer udp(arguments->port, arguments->reach);
        server::Server server;
        server.level = world::make_test_level();
        for (net::Link* const link : udp.links()) {
            server::add_link(server, *link);
        }
        std::printf("Dead Reckoning server, version %08x, on UDP port %d. Ctrl+C stops it.\n", net::game_version(),
                    udp.port());
        std::fflush(stdout);
        run(server);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "dead_reckoning_server: %s\n", error.what());
        return 1;
    }
}
