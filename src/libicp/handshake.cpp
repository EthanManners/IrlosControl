// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// handshake.cpp: ICP hello handshake (§5).

#include "handshake.hpp"
#include "error_codes.hpp"
#include "framing.hpp"

HandshakeOutcome perform_handshake(int fd, bool already_attached,
                                   std::string_view plugin_version,
                                   std::string_view irlosstudio_version) {
    // §5: If a second client connects while an active session exists, we send
    // client_already_attached and close. We skip reading its hello to avoid
    // blocking the server's poll loop — the rejection does not depend on the
    // hello's contents.
    if (already_attached) {
        write_message(fd, error_codes::client_already_attached());
        return HandshakeOutcome::Failed;
    }

    ReadResult r = read_message(fd);
    if (!r.ok) {
        // Can't send a response if the connection died before we could read.
        return HandshakeOutcome::Failed;
    }

    const nlohmann::json& msg = r.message;

    // §5: First message MUST be a hello op.
    if (!msg.contains("op") || !msg["op"].is_string() ||
            msg["op"].get<std::string>() != "hello") {
        write_message(fd, error_codes::malformed_hello(
            "Expected 'hello' as the first message; got a different or missing op."));
        return HandshakeOutcome::Failed;
    }

    // §5: protocol_version must be an integer.
    if (!msg.contains("protocol_version") || !msg["protocol_version"].is_number_integer()) {
        write_message(fd, error_codes::malformed_hello(
            "'protocol_version' field is missing or not an integer."));
        return HandshakeOutcome::Failed;
    }

    int client_version = msg["protocol_version"].get<int>();
    if (client_version != ICP_PROTOCOL_VERSION) {
        write_message(fd, error_codes::version_mismatch(client_version, ICP_PROTOCOL_VERSION));
        return HandshakeOutcome::Failed;
    }

    nlohmann::json response = {
        {"ok", true},
        {"result", {
            {"protocol_version",   ICP_PROTOCOL_VERSION},
            {"plugin_version",     std::string(plugin_version)},
            {"irlosstudio_version", std::string(irlosstudio_version)}
        }}
    };
    if (!write_message(fd, response)) {
        return HandshakeOutcome::Failed;
    }
    return HandshakeOutcome::Success;
}
