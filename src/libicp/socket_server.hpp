// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// socket_server.hpp: Unix domain socket accept loop for ICP (§2, §5, §6).
//
// Accepts at most one client at a time. Additional connection attempts are
// rejected at the handshake layer per §2/§5. Both the listen socket and the
// active client socket are multiplexed with poll(2) so second-client rejection
// does not block the primary client's session.

#pragma once

#include "dispatcher.hpp"

#include <atomic>
#include <string>

// Manages the Unix domain socket lifecycle and the client accept/serve loop.
// Intended to run on a dedicated background thread via run().
//
// Ownership contract: the Dispatcher& passed at construction must outlive the
// SocketServer.
//
// Lifecycle: construct → start() → run() [blocks] / stop() [any thread]
// RAII: destructor closes and unlinks the socket.
class SocketServer {
public:
    SocketServer(std::string socket_path, Dispatcher& dispatcher,
                 std::string plugin_version, std::string irlosstudio_version);
    ~SocketServer();

    // Unlink any stale socket, bind a new one, and call listen(2).
    // Returns false on failure (error logged to stderr).
    bool start();

    // poll(2)-based accept/serve loop. Blocks until stop() is called.
    // Must be called from the server thread after start() succeeds.
    void run();

    // Signal run() to exit. Thread-safe; safe to call before start().
    void stop();

private:
    std::string socket_path_;
    Dispatcher& dispatcher_;
    std::string plugin_version_;
    std::string irlosstudio_version_;

    int listen_fd_   = -1;
    int client_fd_   = -1;       // active client; -1 if no client connected
    int stop_pipe_[2] = {-1, -1}; // self-pipe for waking poll(2) from stop()

    std::atomic<bool> stop_requested_{false};
};
