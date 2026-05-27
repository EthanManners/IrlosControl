// Copyright (C) 2026 Ethan Manners <ethanjmanners@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later
// plugin.cpp: OBS module entry points and ICP server thread management.

#include "obs_handlers.hpp"
#include "libicp/dispatcher.hpp"
#include "libicp/socket_server.hpp"
#include "libicp/switch_scene.hpp"

#include <obs-module.h>
#include <obs.h>

#include <memory>
#include <thread>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("irlos-control", "en-US")

static constexpr const char* SOCKET_PATH   = "/run/irlos/obs-control.sock";
static constexpr const char* PLUGIN_VERSION = "0.1.0";

// Both globals use raw pointers because their destruction order matters:
// server must be destroyed (and the thread joined) before dispatcher.
static Dispatcher*  g_dispatcher = nullptr;
static SocketServer* g_server    = nullptr;
static std::thread   g_server_thread;

bool obs_module_load() {
    blog(LOG_INFO, "[irlos-control] loading v%s", PLUGIN_VERSION);

    const char* obs_version = obs_get_version_string();

    g_dispatcher = new Dispatcher();
    g_dispatcher->register_handler(
        std::make_unique<SwitchSceneHandler>(
            std::make_unique<ObsSwitchSceneBackend>()));

    g_server = new SocketServer(SOCKET_PATH, *g_dispatcher, PLUGIN_VERSION, obs_version);

    if (!g_server->start()) {
        blog(LOG_ERROR, "[irlos-control] failed to start ICP server at %s", SOCKET_PATH);
        delete g_server;    g_server    = nullptr;
        delete g_dispatcher; g_dispatcher = nullptr;
        return false;
    }

    g_server_thread = std::thread([] { g_server->run(); });
    blog(LOG_INFO, "[irlos-control] ICP server started at %s (OBS %s)", SOCKET_PATH, obs_version);
    return true;
}

void obs_module_unload() {
    blog(LOG_INFO, "[irlos-control] unloading");

    if (g_server) {
        g_server->stop();
    }
    if (g_server_thread.joinable()) {
        g_server_thread.join();
    }

    // Destroy in reverse order: server first, then dispatcher.
    delete g_server;    g_server    = nullptr;
    delete g_dispatcher; g_dispatcher = nullptr;

    blog(LOG_INFO, "[irlos-control] unloaded");
}
