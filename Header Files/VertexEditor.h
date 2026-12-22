#pragma once
#include "EditorTypes.h"

namespace editor {
void DrawVertexHandles(const Object3D& object, int selectedVertex);
int HitVertex(const Object3D& object, Camera3D camera, Vector2 mouse);
bool BeginVertexDrag(DragState& drag, const Object3D& object, int vertex, Camera3D camera);
void UpdateVertexDrag(DragState& drag, Object3D& object, Camera3D camera);
}
