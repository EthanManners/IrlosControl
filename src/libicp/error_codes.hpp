// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// error_codes.hpp: Standard ICP error response builders (§7 and per-operation codes).
//
// Each function returns a complete ICP error envelope:
//   {"ok": false, "error": {"code": "...", "message": "..."[, "details": {...}]}}

#pragma once

#include <nlohmann/json.hpp>
#include <string_view>
#include <vector>

namespace error_codes {

// §7 standard codes — apply across all operations

nlohmann::json malformed_request(std::string_view message);
nlohmann::json unknown_operation(std::string_view op);
nlohmann::json not_handshaked();
nlohmann::json internal_error(std::string_view message);
nlohmann::json obs_unavailable();

// §8.1 switch_scene per-operation codes

nlohmann::json scene_not_found(std::string_view requested,
                                const std::vector<std::string>& available);
nlohmann::json scene_name_too_long();

// §5 handshake codes

nlohmann::json version_mismatch(int client_version, int supported_version);
nlohmann::json client_already_attached();
nlohmann::json malformed_hello(std::string_view message);

} // namespace error_codes
