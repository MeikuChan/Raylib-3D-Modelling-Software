#include "CameraController.h"
#include "Math3D.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace editor {
void UpdateCamera(Camera3D& camera,float& yaw,float& pitch,float& distance,
                  Vector2& previousMouse,bool allowInput) {
    if(!allowInput) return;
    const Vector2 mouse=GetMousePosition();
    const Vector2 delta={mouse.x-previousMouse.x,mouse.y-previousMouse.y};
    if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        yaw-=delta.x*0.006f;
        pitch=ClampFloat(pitch+delta.y*0.006f,-1.52f,1.52f);
    }
    if(IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        const Vector3 forward=Normalize(Sub(camera.target,camera.position));
        const Vector3 right=Normalize(Cross(forward,camera.up));
        const Vector3 up=Normalize(Cross(right,forward));
        const float scale=distance*0.0025f;
        camera.target=Add(camera.target,Add(Mul(right,-delta.x*scale),Mul(up,delta.y*scale)));
    }
    const float wheel=GetMouseWheelMove();
    if(wheel!=0.0f) distance=ClampFloat(distance*std::pow(0.86f,wheel),0.4f,300.0f);
    const float horizontal=std::cos(pitch)*distance;
    camera.position=Add(camera.target,{std::sin(yaw)*horizontal,
                                       std::sin(pitch)*distance,
                                       std::cos(yaw)*horizontal});
    previousMouse=mouse;
}
void FocusSelection(Camera3D& camera,float& distance,const std::vector<Object3D>& objects,int selected) {
    if(selected>=0&&selected<static_cast<int>(objects.size())) {
        camera.target=objects[selected].position;
        distance=std::max(3.0f,Vector3Distance(camera.position,camera.target));
    } else { camera.target={0,0,0}; distance=10.0f; }
    Vector3 dir=Normalize(Sub(camera.position,camera.target));
    camera.position=Add(camera.target,Mul(dir,distance));
}
void SetAxisView(EditorState& state,int axisIndex) {
    // +X,-X,+Y,-Y,+Z,-Z. Keep the camera target and snap its orbit.
    const float halfPi=1.57079632679f, pi=3.14159265359f;
    switch(axisIndex) {
        case 0: state.yaw=halfPi; state.pitch=0.0f; break;
        case 1: state.yaw=-halfPi; state.pitch=0.0f; break;
        case 2: state.yaw=0.0f; state.pitch=1.50f; break;
        case 3: state.yaw=0.0f; state.pitch=-1.50f; break;
        case 4: state.yaw=0.0f; state.pitch=0.0f; break;
        case 5: state.yaw=pi; state.pitch=0.0f; break;
        default: return;
    }
    const float horizontal=std::cos(state.pitch)*state.cameraDistance;
    state.camera.position=Add(state.camera.target,{std::sin(state.yaw)*horizontal,
                                                    std::sin(state.pitch)*state.cameraDistance,
                                                    std::cos(state.yaw)*horizontal});
    state.statusMessage="Axis view changed";
    state.statusSeconds=1.5f;
}
} // namespace editor
