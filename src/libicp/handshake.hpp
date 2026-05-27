// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// handshake.hpp: ICP hello handshake (§5).

#pragma once

#include <string_view>

static constexpr int ICP_PROTOCOL_VERSION = 1;

enum class HandshakeOutcome {
    // Handshake succeeded; fd is ready for the request/response phase.
    Success,
    // Handshake failed; an error response was sent and fd should be closed by
    // the caller.
    Failed,
};

// Perform the ICP hello handshake on an accepted client connection.
//
// If already_attached is true, the server already has an active client.
// Per §5, we still owe the second client a structured rejection, so we send
// client_already_attached immediately (without blocking to read its hello)
// and return Failed.
//
// Otherwise, we read the client's hello message, validate the op and
// protocol_version fields, send the appropriate success or failure response,
// and return accordingly.
//
// plugin_version and irlosstudio_version are included in the success response.
HandshakeOutcome perform_handshake(int fd, bool already_attached,
                                   std::string_view plugin_version,
                                   std::string_view irlosstudio_version);
