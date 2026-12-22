#pragma once
#include "EditorTypes.h"

namespace editor {
void UpdateCamera(Camera3D& camera, float& yaw, float& pitch,
                  float& distance, Vector2& previousMouse, bool allowInput);
void FocusSelection(Camera3D& camera, float& distance,
                    const std::vector<Object3D>& objects, int selectedObject);
void SetAxisView(EditorState& state, int axisIndex);
}
