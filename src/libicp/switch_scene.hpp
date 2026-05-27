// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// switch_scene.hpp: switch_scene operation types and handler (§8.1).

#pragma once

#include "operation.hpp"

#include <memory>
#include <string>

// Validated fields extracted from a switch_scene request.
struct SwitchSceneRequest {
    std::string scene;
};

// Interface for the platform-specific part of switch_scene.
// The testserver registers a stub; the OBS plugin registers the real implementation.
class SwitchSceneBackend {
public:
    virtual ~SwitchSceneBackend() = default;
    virtual OperationResult execute(const SwitchSceneRequest& req) = 0;
};

// ICP operation handler for switch_scene.
// Validates request fields and delegates to the injected backend.
class SwitchSceneHandler : public OperationHandler {
public:
    explicit SwitchSceneHandler(std::unique_ptr<SwitchSceneBackend> backend);

    OperationResult handle(const nlohmann::json& request) override;
    std::string_view op_name() const override { return "switch_scene"; }

private:
    std::unique_ptr<SwitchSceneBackend> backend_;
};
