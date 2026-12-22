#pragma once
#include "EditorTypes.h"

namespace editor {
void AddCube(std::vector<Object3D>& objects);
void AddCylinder(std::vector<Object3D>& objects, int slices = 24);
void AddUVSphere(std::vector<Object3D>& objects, int rings = 12, int slices = 24);
void AddGroundPlane(std::vector<Object3D>& objects, float size = 20.0f);
void AddPointLight(EditorState& state);
}
