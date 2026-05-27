// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// error_codes.cpp: Standard ICP error response builders.

#include "error_codes.hpp"

#include <format>
#include <string>

namespace error_codes {

static nlohmann::json make_error(std::string_view code, std::string_view message) {
    return nlohmann::json{
        {"ok", false},
        {"error", {
            {"code",    std::string(code)},
            {"message", std::string(message)}
        }}
    };
}

static nlohmann::json make_error_with_details(std::string_view code,
                                               std::string_view message,
                                               const nlohmann::json& details) {
    return nlohmann::json{
        {"ok", false},
        {"error", {
            {"code",    std::string(code)},
            {"message", std::string(message)},
            {"details", details}
        }}
    };
}

nlohmann::json malformed_request(std::string_view message) {
    return make_error("malformed_request", message);
}

nlohmann::json unknown_operation(std::string_view op) {
    return make_error("unknown_operation",
        std::format("Unknown operation: '{}'", op));
}

nlohmann::json not_handshaked() {
    return make_error("not_handshaked",
        "A non-hello request was received before the handshake completed.");
}

nlohmann::json internal_error(std::string_view message) {
    return make_error("internal_error", message);
}

nlohmann::json obs_unavailable() {
    return make_error("obs_unavailable",
        "OBS is unavailable (loading, shutting down, or switching scene collections).");
}

nlohmann::json scene_not_found(std::string_view requested,
                                const std::vector<std::string>& available) {
    return make_error_with_details(
        "scene_not_found",
        std::format("No scene named '{}' exists.", requested),
        nlohmann::json{
            {"requested", std::string(requested)},
            {"available", available}
        }
    );
}

nlohmann::json scene_name_too_long() {
    return make_error("scene_name_too_long",
        "The requested scene name exceeds 256 bytes (UTF-8).");
}

nlohmann::json version_mismatch(int client_version, int supported_version) {
    return make_error("version_mismatch",
        std::format("Client protocol version {} not supported; this plugin implements version {}.",
            client_version, supported_version));
}

nlohmann::json client_already_attached() {
    return make_error("client_already_attached",
        "Another client is currently connected.");
}

nlohmann::json malformed_hello(std::string_view message) {
    return make_error("malformed_hello", message);
}

} // namespace error_codes
