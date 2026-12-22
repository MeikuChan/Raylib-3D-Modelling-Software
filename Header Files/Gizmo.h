#pragma once
#include "EditorTypes.h"

namespace editor {
float GizmoLength(const Camera3D& camera, Vector3 pivot);
void DrawMoveOrScaleGizmo(const Object3D& object, const Camera3D& camera,
                          Tool tool, int highlightedAxis);
void DrawRotateGizmo(const Object3D& object, const Camera3D& camera, int highlightedAxis);
int HitAxisGizmo(const Object3D& object, const Camera3D& camera,
                 Tool tool, Vector2 mouse);
void BeginAxisDrag(DragState& drag, const Object3D& object,
                   Tool tool, int axis, Camera3D camera);
void UpdateAxisDrag(DragState& drag, Object3D& object, Camera3D camera);
}
