// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// switch_scene.cpp: switch_scene operation handler (§8.1).

#include "switch_scene.hpp"
#include "error_codes.hpp"

SwitchSceneHandler::SwitchSceneHandler(std::unique_ptr<SwitchSceneBackend> backend)
    : backend_(std::move(backend)) {}

OperationResult SwitchSceneHandler::handle(const nlohmann::json& request) {
    // §8.1: "scene" field is required and must be a string.
    if (!request.contains("scene") || !request["scene"].is_string()) {
        return {error_codes::malformed_request(
            "switch_scene requires a 'scene' field of type string."), true};
    }

    std::string scene_name = request["scene"].get<std::string>();

    // §8.1: scene name must not be empty (constraint on the string value).
    if (scene_name.empty()) {
        return {error_codes::malformed_request(
            "'scene' field must not be empty."), true};
    }

    // §8.1: maximum 256 bytes (UTF-8); connection-preserving error.
    if (scene_name.size() > 256) {
        return {error_codes::scene_name_too_long(), false};
    }

    return backend_->execute(SwitchSceneRequest{std::move(scene_name)});
}
