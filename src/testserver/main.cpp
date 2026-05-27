// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// main.cpp: ICP test server with stub operation handlers.
//
// Runs the full ICP protocol stack (framing, handshake, dispatch) without any
// OBS dependency. Useful for exercising the protocol with socat or a custom
// client. Listens at /tmp/irlos-control-test.sock and handles SIGINT/SIGTERM
// for clean shutdown.

#include "libicp/dispatcher.hpp"
#include "libicp/socket_server.hpp"
#include "libicp/switch_scene.hpp"

#include <csignal>
#include <cstdio>
#include <memory>

static SocketServer* g_server = nullptr;

static void on_signal(int) {
    if (g_server) {
        g_server->stop();
    }
}

// Stub backend: always succeeds, reports previous_scene as "Stub".
class StubSwitchSceneBackend : public SwitchSceneBackend {
public:
    OperationResult execute(const SwitchSceneRequest& req) override {
        return {
            nlohmann::json{
                {"ok", true},
                {"result", {
                    {"previous_scene", "Stub"},
                    {"current_scene",  req.scene}
                }}
            },
            false
        };
    }
};

int main() {
    static constexpr const char* SOCKET_PATH = "/tmp/irlos-control-test.sock";

    Dispatcher dispatcher;
    dispatcher.register_handler(
        std::make_unique<SwitchSceneHandler>(
            std::make_unique<StubSwitchSceneBackend>()));

    SocketServer server(SOCKET_PATH, dispatcher, "0.1.0", "N/A");
    g_server = &server;

    std::signal(SIGINT,  on_signal);
    std::signal(SIGTERM, on_signal);

    if (!server.start()) {
        fprintf(stderr, "Failed to start ICP test server at %s\n", SOCKET_PATH);
        return 1;
    }

    server.run();
    return 0;
}
