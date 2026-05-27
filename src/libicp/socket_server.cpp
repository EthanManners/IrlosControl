// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// socket_server.cpp: Unix domain socket accept loop for ICP.

#include "socket_server.hpp"
#include "error_codes.hpp"
#include "framing.hpp"
#include "handshake.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>

SocketServer::SocketServer(std::string socket_path, Dispatcher& dispatcher,
                            std::string plugin_version, std::string irlosstudio_version)
    : socket_path_(std::move(socket_path))
    , dispatcher_(dispatcher)
    , plugin_version_(std::move(plugin_version))
    , irlosstudio_version_(std::move(irlosstudio_version)) {}

SocketServer::~SocketServer() {
    if (client_fd_ >= 0) {
        close(client_fd_);
    }
    if (listen_fd_ >= 0) {
        close(listen_fd_);
        // Best-effort: if unlink fails (e.g. permissions changed) we log and move on.
        if (unlink(socket_path_.c_str()) < 0) {
            fprintf(stderr, "[libicp] unlink %s: %s\n", socket_path_.c_str(), strerror(errno));
        }
    }
    if (stop_pipe_[0] >= 0) { close(stop_pipe_[0]); }
    if (stop_pipe_[1] >= 0) { close(stop_pipe_[1]); }
}

bool SocketServer::start() {
    if (pipe(stop_pipe_) < 0) {
        fprintf(stderr, "[libicp] pipe: %s\n", strerror(errno));
        return false;
    }

    // §2: Unlink any stale socket from a previous run before binding.
    unlink(socket_path_.c_str());  // ignore error — file may not exist

    listen_fd_ = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        fprintf(stderr, "[libicp] socket: %s\n", strerror(errno));
        return false;
    }

    struct sockaddr_un addr = {};
    addr.sun_family = AF_UNIX;
    if (socket_path_.size() >= sizeof(addr.sun_path)) {
        fprintf(stderr, "[libicp] socket path too long (max %zu): %s\n",
                sizeof(addr.sun_path) - 1, socket_path_.c_str());
        return false;
    }
    std::strncpy(addr.sun_path, socket_path_.c_str(), sizeof(addr.sun_path) - 1);

    if (bind(listen_fd_, reinterpret_cast<const struct sockaddr*>(&addr),
             sizeof(addr)) < 0) {
        fprintf(stderr, "[libicp] bind %s: %s\n", socket_path_.c_str(), strerror(errno));
        return false;
    }

    if (listen(listen_fd_, 4) < 0) {
        fprintf(stderr, "[libicp] listen: %s\n", strerror(errno));
        return false;
    }

    fprintf(stderr, "[libicp] listening at %s\n", socket_path_.c_str());
    return true;
}

void SocketServer::run() {
    while (!stop_requested_) {
        struct pollfd fds[3];
        int nfds = 2;

        fds[0] = {stop_pipe_[0], POLLIN, 0};
        fds[1] = {listen_fd_,    POLLIN, 0};
        if (client_fd_ >= 0) {
            fds[2] = {client_fd_, POLLIN | POLLHUP, 0};
            nfds = 3;
        }

        int ret = poll(fds, nfds, -1);
        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            fprintf(stderr, "[libicp] poll: %s\n", strerror(errno));
            break;
        }

        // Woken by stop().
        if (fds[0].revents & POLLIN) {
            break;
        }

        // New incoming connection.
        if (fds[1].revents & POLLIN) {
            int new_fd = accept(listen_fd_, nullptr, nullptr);
            if (new_fd < 0) {
                if (errno != EINTR) {
                    fprintf(stderr, "[libicp] accept: %s\n", strerror(errno));
                }
            } else {
                bool already_attached = (client_fd_ >= 0);
                HandshakeOutcome outcome = perform_handshake(
                    new_fd, already_attached, plugin_version_, irlosstudio_version_);
                if (outcome == HandshakeOutcome::Success) {
                    client_fd_ = new_fd;
                    fprintf(stderr, "[libicp] client connected\n");
                } else {
                    close(new_fd);
                    if (already_attached) {
                        fprintf(stderr, "[libicp] second client rejected (already attached)\n");
                    }
                }
            }
        }

        // Readable data (or hangup) on the active client socket.
        if (nfds == 3 && (fds[2].revents & (POLLIN | POLLHUP | POLLERR))) {
            ReadResult r = read_message(client_fd_);
            if (!r.ok) {
                if (r.error == ReadError::ConnectionClosed) {
                    fprintf(stderr, "[libicp] client disconnected\n");
                } else {
                    fprintf(stderr, "[libicp] client read error — closing connection\n");
                }
                close(client_fd_);
                client_fd_ = -1;
                continue;
            }

            // §7: "op" must be present and a string; any violation closes the connection.
            if (!r.message.contains("op") || !r.message["op"].is_string()) {
                write_message(client_fd_, error_codes::malformed_request(
                    "Request must contain a string 'op' field."));
                close(client_fd_);
                client_fd_ = -1;
                continue;
            }

            Dispatcher::Result result = dispatcher_.dispatch(r.message);
            if (!write_message(client_fd_, result.response)) {
                fprintf(stderr, "[libicp] write failed — closing connection\n");
                close(client_fd_);
                client_fd_ = -1;
                continue;
            }
            if (result.close_connection) {
                close(client_fd_);
                client_fd_ = -1;
            }
        }
    }

    // Clean up the active client on shutdown.
    if (client_fd_ >= 0) {
        close(client_fd_);
        client_fd_ = -1;
    }
    fprintf(stderr, "[libicp] server stopped\n");
}

void SocketServer::stop() {
    stop_requested_ = true;
    // Wake poll(2) by writing a byte to the write end of the pipe.
    if (stop_pipe_[1] >= 0) {
        char byte = 0;
        (void)write(stop_pipe_[1], &byte, 1);
    }
}
