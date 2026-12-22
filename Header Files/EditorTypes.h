#pragma once

#include "raylib.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace editor {

struct RenderAsset;

struct MeshFace {
    std::vector<int> indices;
};

enum class Tool {
    Select,
    Move,
    Rotate,
    Scale
};

enum class RenderMode {
    Wireframe = 0,
    Solid = 1,
    Color = 2,
    Rendered = 3
};

enum class TextField {
    None,
    ImportPath,
    ExportPath,
    TexturePath
};

struct Object3D {
    std::string name;
    Vector3 position{ 0.0f, 0.0f, 0.0f };
    Vector3 rotation{ 0.0f, 0.0f, 0.0f }; // Euler degrees, X then Y then Z
    Vector3 scale{ 1.0f, 1.0f, 1.0f };

    // Editable polygon mesh. Faces may be triangles or quads; OBJ n-gons are preserved.
    std::vector<Vector3> vertices;
    std::vector<Vector2> uvs;
    std::vector<MeshFace> faces;

    Color color{ 155, 165, 185, 255 };
    std::string texturePath;
    std::shared_ptr<RenderAsset> renderAsset;
};

struct Light3D {
    std::string name;
    Vector3 position{ 2.0f, 4.0f, 2.0f };
    Color color{ 255, 244, 220, 255 };
    float intensity = 1.25f;
    float radius = 6.0f;
    bool enabled = true;
};

enum class DragKind {
    None,
    MoveAxis,
    RotateAxis,
    ScaleAxis,
    Vertex
};

struct DragState {
    DragKind kind = DragKind::None;
    int axis = -1;
    int vertex = -1;

    Vector3 startPosition{};
    Vector3 startRotation{};
    Vector3 startScale{};

    Vector3 axisDirection{};
    Vector3 planeNormal{};
    Vector3 planeU{};
    Vector3 planeV{};

    Vector3 vertexStartWorld{};
    Vector3 vertexStartLocal{};

    float startAxisParameter = 0.0f;
    float startAngle = 0.0f;
};

struct EditorLayout {
    Rectangle topBar{};
    Rectangle leftPanel{};
    Rectangle rightPanel{};
    Rectangle bottomBar{};

    std::array<Rectangle, 13> leftButtons{};
    std::array<Rectangle, 6> axisButtons{};

    Rectangle texturePathField{};
    Rectangle textureLoadButton{};
    Rectangle importPathField{};
    Rectangle importButton{};
    Rectangle exportPathField{};
    Rectangle exportButton{};
    std::array<Rectangle, 3> colorSliders{};
};

struct EditorState {
    Camera3D camera{};
    float yaw = 0.0f;
    float pitch = 0.0f;
    float cameraDistance = 10.0f;
    Vector2 previousMouse{};

    std::vector<Object3D> objects;
    std::vector<int> selectedObjects;
    int selectedObject = -1;
    int selectedVertex = -1;

    std::vector<Light3D> lights;

    Tool tool = Tool::Move;
    RenderMode renderMode = RenderMode::Rendered;
    bool vertexMode = false;
    bool loopCutMode = false;
    bool fullscreen = true;

    int activeAxis = -1;
    int hoveredAxis = -1;
    DragState drag{};

    std::string importPath;
    std::string exportPath = "RayfinsMap.fbx";
    std::string texturePathInput;
    TextField activeTextField = TextField::None;

    std::string statusMessage = "Ready";
    float statusSeconds = 4.0f;

    EditorLayout layout{};
};

} // namespace editor
