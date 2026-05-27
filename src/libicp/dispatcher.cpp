// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// dispatcher.cpp: Routes parsed ICP requests to registered operation handlers.

#include "dispatcher.hpp"
#include "error_codes.hpp"

void Dispatcher::register_handler(std::unique_ptr<OperationHandler> handler) {
    std::string name{handler->op_name()};
    handlers_.emplace(std::move(name), std::move(handler));
}

Dispatcher::Result Dispatcher::dispatch(const nlohmann::json& request) {
    std::string op = request["op"].get<std::string>();

    auto it = handlers_.find(op);
    if (it == handlers_.end()) {
        // §7: unknown_operation is connection-preserving.
        return {error_codes::unknown_operation(op), false};
    }

    OperationResult result = it->second->handle(request);
    return {std::move(result.response), result.close_connection};
}
