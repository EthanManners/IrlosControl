// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// framing.hpp: Length-prefixed message framing for ICP (§3).
//
// Wire format: [4 bytes big-endian length][N bytes UTF-8 JSON payload]
// Payload range: [2, 16384] bytes.

#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>

static constexpr uint32_t ICP_MAX_PAYLOAD = 16384;  // §3: 16 KiB hard cap
static constexpr uint32_t ICP_MIN_PAYLOAD = 2;      // §3: smallest valid JSON object

enum class ReadError {
    ConnectionClosed,   // peer closed cleanly (zero bytes on the length prefix read)
    ProtocolViolation,  // framing or encoding rule broken; connection must be closed
    IOError,            // OS-level error; errno is set; connection must be closed
};

struct ReadResult {
    bool ok;
    nlohmann::json message;  // valid only when ok == true; always a JSON object
    ReadError error;         // valid only when ok == false

    static ReadResult success(nlohmann::json msg) {
        return {true, std::move(msg), {}};
    }
    static ReadResult failure(ReadError e) {
        return {false, {}, e};
    }
};

// Read one framed ICP message from fd.
// Handles partial reads. On success, result.message is a JSON object.
// On failure, the caller MUST close fd — no response is sent here.
ReadResult read_message(int fd);

// Serialize msg to JSON and write it as a framed ICP message to fd.
// Returns false if the write failed or if msg serializes to more than 16 KiB
// (the latter is a caller bug — the message is not sent).
bool write_message(int fd, const nlohmann::json& msg);
