// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// dispatcher.hpp: Routes parsed ICP requests to registered operation handlers.

#pragma once

#include "operation.hpp"

#include <memory>
#include <string>
#include <unordered_map>

// Routes an incoming request to the correct OperationHandler based on "op".
// Returns an unknown_operation error (connection-preserving per §7) for
// unregistered op names.
class Dispatcher {
public:
    struct Result {
        nlohmann::json response;
        bool close_connection;
    };

    // Register a handler. Takes ownership. op_name() becomes the routing key.
    void register_handler(std::unique_ptr<OperationHandler> handler);

    // Dispatch a parsed request to its handler and return the response.
    // request MUST contain a valid string "op" field (caller's responsibility).
    Result dispatch(const nlohmann::json& request);

private:
    std::unordered_map<std::string, std::unique_ptr<OperationHandler>> handlers_;
};
