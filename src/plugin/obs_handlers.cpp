// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// obs_handlers.cpp: OBS-backed ICP operation backends.

#include "obs_handlers.hpp"
#include "libicp/error_codes.hpp"

#include <nlohmann/json.hpp>
#include <obs-frontend-api.h>
#include <obs.h>

#include <string>
#include <vector>

OperationResult ObsSwitchSceneBackend::execute(const SwitchSceneRequest& req) {
    // Capture the current scene name before we switch, for the response.
    std::string previous_scene;
    obs_source_t* current_src = obs_frontend_get_current_scene();
    if (current_src) {
        const char* name = obs_source_get_name(current_src);
        if (name) {
            previous_scene = name;
        }
        obs_source_release(current_src);
    }

    // Enumerate all scenes: find the target and build the candidate list for
    // scene_not_found.details.available if needed.
    struct obs_frontend_source_list scene_list = {};
    obs_frontend_get_scenes(&scene_list);

    obs_source_t* target_src = nullptr;
    std::vector<std::string> available;

    for (size_t i = 0; i < scene_list.sources.num; i++) {
        obs_source_t* src = scene_list.sources.array[i];
        const char* name = obs_source_get_name(src);
        if (!name) {
            continue;
        }
        available.push_back(name);
        if (req.scene == name) {
            target_src = src;
        }
    }

    if (!target_src) {
        obs_frontend_source_list_free(&scene_list);
        return {error_codes::scene_not_found(req.scene, available), false};
    }

    // Switch happens before free: target_src is a pointer into scene_list.sources.
    obs_frontend_set_current_scene(target_src);
    obs_frontend_source_list_free(&scene_list);

    return {
        nlohmann::json{
            {"ok", true},
            {"result", {
                {"previous_scene", previous_scene},
                {"current_scene",  req.scene}
            }}
        },
        false
    };
}
