#include "access_audit_scene.h"

// Generate scene on_enter handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const access_audit_scene_on_enter_handlers[])(void*) = {
#include "access_audit_scene_config.h"
};
#undef ADD_SCENE

// Generate scene on_event handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const access_audit_scene_on_event_handlers[])(void* context, SceneManagerEvent event) = {
#include "access_audit_scene_config.h"
};
#undef ADD_SCENE

// Generate scene on_exit handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const access_audit_scene_on_exit_handlers[])(void* context) = {
#include "access_audit_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers access_audit_scene_handlers = {
    .on_enter_handlers = access_audit_scene_on_enter_handlers,
    .on_event_handlers = access_audit_scene_on_event_handlers,
    .on_exit_handlers = access_audit_scene_on_exit_handlers,
    .scene_num = AccessAuditSceneNum,
};
