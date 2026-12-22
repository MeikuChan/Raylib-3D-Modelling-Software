#pragma once
#include "EditorTypes.h"

namespace editor {
Color CalculateLitFaceColor(Color baseColor,
                            Vector3 a, Vector3 b, Vector3 c,
                            const Object3D& owner, std::size_t ownerFace,
                            const std::vector<Object3D>& scene,
                            const std::vector<Light3D>& lights);
void DrawLightMarkers(const std::vector<Light3D>& lights);
}
