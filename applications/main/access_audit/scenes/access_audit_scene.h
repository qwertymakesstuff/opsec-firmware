#pragma once

#include <gui/scene_manager.h>

// Generate scene id enum
#define ADD_SCENE(prefix, name, id) AccessAuditScene##id,
typedef enum {
#include "access_audit_scene_config.h"
    AccessAuditSceneNum,
} AccessAuditScene;
#undef ADD_SCENE

extern const SceneManagerHandlers access_audit_scene_handlers;

// Generate scene on_enter handlers declaration
#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_enter(void*);
#include "access_audit_scene_config.h"
#undef ADD_SCENE

// Generate scene on_event handlers declaration
#define ADD_SCENE(prefix, name, id) \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event);
#include "access_audit_scene_config.h"
#undef ADD_SCENE

// Generate scene on_exit handlers declaration
#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_exit(void* context);
#include "access_audit_scene_config.h"
#undef ADD_SCENE
