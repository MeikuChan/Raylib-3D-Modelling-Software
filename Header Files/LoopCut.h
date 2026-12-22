#pragma once
#include "EditorTypes.h"

namespace editor {
// Blender-like quad edge loop subdivision. Only invoked while Vertex Mode is active.
bool PerformLoopCutAtCursor(Object3D& object, Camera3D camera, Vector2 mouse,
                            std::string& message);
}
