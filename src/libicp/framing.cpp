// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// framing.cpp: Length-prefixed message framing for ICP (§3).

#include "framing.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <vector>
#include <unistd.h>

// Read exactly n bytes from fd into buf.
// Returns n on success, 0 on clean peer EOF, -1 on I/O error (errno set).
// Retries transparently on EINTR.
static ssize_t read_exact(int fd, void* buf, size_t n) {
    char* ptr = static_cast<char*>(buf);
    size_t total = 0;
    while (total < n) {
        ssize_t r = ::read(fd, ptr + total, n - total);
        if (r == 0) {
            return 0;
        }
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        total += static_cast<size_t>(r);
    }
    return static_cast<ssize_t>(n);
}

// Write exactly n bytes from buf to fd.
// Returns true on success, false on I/O error. Retries on EINTR.
static bool write_exact(int fd, const void* buf, size_t n) {
    const char* ptr = static_cast<const char*>(buf);
    size_t total = 0;
    while (total < n) {
        ssize_t w = ::write(fd, ptr + total, n - total);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        total += static_cast<size_t>(w);
    }
    return true;
}

ReadResult read_message(int fd) {
    uint8_t len_buf[4];
    ssize_t r = read_exact(fd, len_buf, 4);
    if (r == 0) {
        return ReadResult::failure(ReadError::ConnectionClosed);
    }
    if (r < 0) {
        fprintf(stderr, "[libicp] read (length prefix): %s\n", strerror(errno));
        return ReadResult::failure(ReadError::IOError);
    }

    uint32_t payload_len =
        (static_cast<uint32_t>(len_buf[0]) << 24) |
        (static_cast<uint32_t>(len_buf[1]) << 16) |
        (static_cast<uint32_t>(len_buf[2]) << 8)  |
        static_cast<uint32_t>(len_buf[3]);

    if (payload_len > ICP_MAX_PAYLOAD || payload_len < ICP_MIN_PAYLOAD) {
        fprintf(stderr, "[libicp] framing violation: payload length %u out of [%u, %u]\n",
                payload_len, ICP_MIN_PAYLOAD, ICP_MAX_PAYLOAD);
        return ReadResult::failure(ReadError::ProtocolViolation);
    }

    std::vector<uint8_t> payload(payload_len);
    r = read_exact(fd, payload.data(), payload_len);
    if (r == 0) {
        return ReadResult::failure(ReadError::ConnectionClosed);
    }
    if (r < 0) {
        fprintf(stderr, "[libicp] read (payload): %s\n", strerror(errno));
        return ReadResult::failure(ReadError::IOError);
    }

    // nlohmann::json::parse validates UTF-8 and JSON syntax in strict mode by default.
    try {
        nlohmann::json msg = nlohmann::json::parse(payload.begin(), payload.end());
        if (!msg.is_object()) {
            fprintf(stderr, "[libicp] framing violation: payload is not a JSON object\n");
            return ReadResult::failure(ReadError::ProtocolViolation);
        }
        return ReadResult::success(std::move(msg));
    } catch (const nlohmann::json::exception& ex) {
        fprintf(stderr, "[libicp] framing violation: JSON parse failed: %s\n", ex.what());
        return ReadResult::failure(ReadError::ProtocolViolation);
    }
}

bool write_message(int fd, const nlohmann::json& msg) {
    std::string payload = msg.dump();
    if (payload.size() > ICP_MAX_PAYLOAD) {
        // Caller bug: response exceeds the protocol limit. Do not send.
        fprintf(stderr, "[libicp] write_message: payload %zu bytes exceeds %u byte cap — not sent\n",
                payload.size(), ICP_MAX_PAYLOAD);
        return false;
    }

    uint32_t len = static_cast<uint32_t>(payload.size());
    std::vector<uint8_t> frame(4 + payload.size());
    frame[0] = static_cast<uint8_t>((len >> 24) & 0xFF);
    frame[1] = static_cast<uint8_t>((len >> 16) & 0xFF);
    frame[2] = static_cast<uint8_t>((len >> 8)  & 0xFF);
    frame[3] = static_cast<uint8_t>( len         & 0xFF);
    std::memcpy(frame.data() + 4, payload.data(), payload.size());

    if (!write_exact(fd, frame.data(), frame.size())) {
        fprintf(stderr, "[libicp] write_message: %s\n", strerror(errno));
        return false;
    }
    return true;
}
