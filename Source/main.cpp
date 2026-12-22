#include "RuntimeCore.h"

using namespace editor;

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1440, 900, "Rayfins Studio - OpenGL / Maps / Lighting / Creation");
    SetTargetFPS(9000);
    SetExitKey(KEY_NULL);
    ToggleFullscreen();

    InitializeTextFonts();

    EditorState state{};
    state.camera.position = { 7.0f, 6.0f, 7.0f };
    state.camera.target = { 0.0f, 0.0f, 0.0f };
    state.camera.up = { 0.0f, 1.0f, 0.0f };
    state.camera.fovy = 45.0f;
    state.camera.projection = CAMERA_PERSPECTIVE;

    state.yaw = std::atan2(state.camera.position.x, state.camera.position.z);
    state.pitch = std::asin(
        (state.camera.position.y - state.camera.target.y) /
        Vector3Distance(state.camera.position, state.camera.target)
    );
    state.cameraDistance = Vector3Distance(state.camera.position, state.camera.target);
    state.previousMouse = GetMousePosition();
    state.fullscreen = IsWindowFullscreen();
    AddGroundPlane(state.objects, 24.0f);
    AddCube(state.objects);
    state.selectedObject = 1;
    state.selectedObjects = { 1 };
    state.tool = Tool::Move;
    AddPointLight(state);

    while (!WindowShouldClose()) {
        BuildEditorUILayout(state);
        HandleKeybinds(state);
        UpdateEditorInput(state);

        BeginDrawing();
        ClearBackground(Color{ 23, 27, 35, 255 });

        BeginMode3D(state.camera);
        DrawGrid(48, 1.0f);
        DrawLine3D({ -100, 0, 0 }, { 100, 0, 0 }, Color{ 190, 72, 72, 255 });
        DrawLine3D({ 0, -100, 0 }, { 0, 100, 0 }, Color{ 75, 175, 100, 255 });
        DrawLine3D({ 0, 0, -100 }, { 0, 0, 100 }, Color{ 80, 125, 220, 255 });

        for (int i = 0; i < static_cast<int>(state.objects.size()); ++i) {
            DrawObject(state.objects[i], i == state.selectedObject,
                       state.renderMode, state.objects, state.lights);
        }
        if (state.renderMode == RenderMode::Rendered) DrawLightMarkers(state.lights);

        if (state.selectedObject >= 0 &&
            state.selectedObject < static_cast<int>(state.objects.size())) {
            Object3D& selected = state.objects[state.selectedObject];
            if (state.vertexMode) {
                DrawVertexHandles(selected, state.selectedVertex);
            } else if (state.tool != Tool::Select) {
                const int highlight = state.activeAxis >= 0 ? state.activeAxis : state.hoveredAxis;
                if (state.tool == Tool::Rotate)
                    DrawRotateGizmo(selected, state.camera, highlight);
                else
                    DrawMoveOrScaleGizmo(selected, state.camera, state.tool, highlight);
            }
        }

        EndMode3D();
        DrawEditorUI(state);
        EndDrawing();
    }

    ShutdownMeshResources(state.objects);
    ShutdownTextFonts();
    CloseWindow();
    return 0;
}
