#pragma once
#include "EditorTypes.h"

namespace editor {
bool ImportOBJ(const std::string& path, std::vector<Object3D>& destination,
               std::string& message);
bool ImportFBX(const std::string& path, std::vector<Object3D>& destination,
               std::string& message);
bool ImportSceneAsset(const std::string& path, std::vector<Object3D>& destination,
                      std::string& message);
bool ExportSceneFBX(const std::string& path, const std::vector<Object3D>& objects,
                    std::string& message);
bool IsAssimpAvailable();
}
