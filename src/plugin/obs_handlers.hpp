// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// obs_handlers.hpp: OBS-backed ICP operation backends.

#pragma once

#include "libicp/switch_scene.hpp"

// Real OBS implementation of the switch_scene backend.
// Enumerates scenes via obs_frontend_get_scenes() and switches via
// obs_frontend_set_current_scene().
class ObsSwitchSceneBackend : public SwitchSceneBackend {
public:
    OperationResult execute(const SwitchSceneRequest& req) override;
};
