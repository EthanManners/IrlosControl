// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// operation.hpp: Base interface for ICP operation handlers.

#pragma once

#include <nlohmann/json.hpp>
#include <string_view>

// Result returned by an OperationHandler::handle() call.
// The response field contains the complete ICP response envelope,
// i.e. {"ok": true/false, "result"/"error": {...}}.
struct OperationResult {
    nlohmann::json response;
    // true for connection-closing errors (malformed_request, not_handshaked — §7)
    bool close_connection = false;
};

// Pure interface for ICP operation handlers.
// libicp handles framing and dispatch; subclasses implement the operation logic.
class OperationHandler {
public:
    virtual ~OperationHandler() = default;

    // Process a validated request and return the response envelope.
    // request is a parsed JSON object guaranteed to contain a string "op" field.
    virtual OperationResult handle(const nlohmann::json& request) = 0;

    // The op name string this handler services (e.g. "switch_scene").
    virtual std::string_view op_name() const = 0;
};
