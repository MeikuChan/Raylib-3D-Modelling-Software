#pragma once
#include "EditorTypes.h"

namespace editor {
std::vector<Vector3> WorldVertices(const Object3D& object);
int PickObject(const std::vector<Object3D>& objects, Ray ray);
void DrawObject(Object3D& object,
                bool selected,
                RenderMode mode,
                const std::vector<Object3D>& scene,
                const std::vector<Light3D>& lights);
void InvalidateObjectMesh(Object3D& object);
void ShutdownMeshResources(std::vector<Object3D>& objects);
}
