#include "Gizmo.h"
#include "Math3D.h"
#include "raymath.h"
#include <cmath>

namespace editor {
namespace {
constexpr float PI_F=3.14159265358979323846f;
const Color AXIS_COLORS[3]={{235,75,75,255},{90,205,115,255},{85,145,245,255}};
Color Highlight(Color c) { return {static_cast<unsigned char>(std::min(255,c.r+35)),
                                   static_cast<unsigned char>(std::min(255,c.g+35)),
                                   static_cast<unsigned char>(std::min(255,c.b+35)),255}; }
}
float GizmoLength(const Camera3D& camera,Vector3 pivot) {
    return ClampFloat(Vector3Distance(camera.position,pivot)*0.20f,0.9f,2.5f);
}
void DrawMoveOrScaleGizmo(const Object3D& object,const Camera3D& camera,Tool tool,int highlightedAxis) {
    const float len=GizmoLength(camera,object.position);
    for(int axis=0;axis<3;++axis) {
        const Color color=(axis==highlightedAxis)?Highlight(AXIS_COLORS[axis]):AXIS_COLORS[axis];
        const Vector3 dir=ObjectAxis(object,axis), end=Add(object.position,Mul(dir,len));
        if(axis==highlightedAxis) DrawSphere(end,0.15f,color);
        DrawCylinderEx(object.position,end,axis==highlightedAxis?0.045f:0.025f,0.0f,10,color);
        if(tool==Tool::Move) DrawSphere(end,axis==highlightedAxis?0.105f:0.075f,color);
        else DrawCubeV(end,axis==highlightedAxis?Vector3{0.20f,0.20f,0.20f}:Vector3{0.14f,0.14f,0.14f},color);
    }
}
void DrawRotateGizmo(const Object3D& object,const Camera3D& camera,int highlightedAxis) {
    const float radius=GizmoLength(camera,object.position)*0.82f;
    constexpr int segments=96;
    for(int axis=0;axis<3;++axis) {
        const Vector3 u=AxisPlaneU(object,axis),v=AxisPlaneV(object,axis);
        const Color color=(axis==highlightedAxis)?Highlight(AXIS_COLORS[axis]):AXIS_COLORS[axis];
        Vector3 prev=Add(object.position,Mul(u,radius));
        for(int i=1;i<=segments;++i) {
            const float a=(static_cast<float>(i)/segments)*2.0f*PI_F;
            Vector3 p=Add(object.position,Add(Mul(u,std::cos(a)*radius),Mul(v,std::sin(a)*radius)));
            DrawLine3D(prev,p,color); prev=p;
        }
        if(axis==highlightedAxis) {
            DrawSphere(Add(object.position,Mul(u,radius)),0.08f,color);
        }
    }
}
int HitAxisGizmo(const Object3D& object,const Camera3D& camera,Tool tool,Vector2 mouse) {
    const float len=GizmoLength(camera,object.position);
    int best=-1; float bestD=18.0f;
    if(tool==Tool::Move||tool==Tool::Scale) {
        for(int a=0;a<3;++a) {
            Vector2 p0=GetWorldToScreen(object.position,camera);
            Vector2 p1=GetWorldToScreen(Add(object.position,Mul(ObjectAxis(object,a),len)),camera);
            const float d=PointSegmentDistance(mouse,p0,p1);
            if(d<bestD) {bestD=d;best=a;}
        }
    } else if(tool==Tool::Rotate) {
        constexpr int segments=96; const float radius=len*0.82f;
        for(int a=0;a<3;++a) {
            Vector3 u=AxisPlaneU(object,a),v=AxisPlaneV(object,a);
            Vector2 prev=GetWorldToScreen(Add(object.position,Mul(u,radius)),camera);
            for(int i=1;i<=segments;++i) {
                const float t=2.0f*PI_F*static_cast<float>(i)/segments;
                Vector3 w=Add(object.position,Add(Mul(u,std::cos(t)*radius),Mul(v,std::sin(t)*radius)));
                Vector2 cur=GetWorldToScreen(w,camera);
                const float d=PointSegmentDistance(mouse,prev,cur);
                if(d<bestD) {bestD=d;best=a;} prev=cur;
            }
        }
    }
    return best;
}
void BeginAxisDrag(DragState& drag,const Object3D& object,Tool tool,int axis,Camera3D camera) {
    drag={}; drag.axis=axis; drag.startPosition=object.position;
    drag.startRotation=object.rotation; drag.startScale=object.scale;
    drag.axisDirection=ObjectAxis(object,axis);
    Ray ray=MouseRay(camera);
    if(tool==Tool::Move) {
        if(RayAxisParameter(ray,drag.startPosition,drag.axisDirection,&drag.startAxisParameter)) drag.kind=DragKind::MoveAxis;
    } else if(tool==Tool::Scale) {
        if(RayAxisParameter(ray,drag.startPosition,drag.axisDirection,&drag.startAxisParameter)) drag.kind=DragKind::ScaleAxis;
    } else if(tool==Tool::Rotate) {
        drag.planeNormal=drag.axisDirection; drag.planeU=AxisPlaneU(object,axis); drag.planeV=AxisPlaneV(object,axis);
        Vector3 hit{};
        if(RayPlane(ray,drag.startPosition,drag.planeNormal,&hit)) {
            Vector3 off=Sub(hit,drag.startPosition);
            drag.startAngle=std::atan2(Dot(off,drag.planeV),Dot(off,drag.planeU));
            drag.kind=DragKind::RotateAxis;
        }
    }
}
void UpdateAxisDrag(DragState& drag,Object3D& object,Camera3D camera) {
    if(drag.kind==DragKind::None||drag.kind==DragKind::Vertex) return;
    Ray ray=MouseRay(camera);
    if(drag.kind==DragKind::MoveAxis) {
        float p=drag.startAxisParameter;
        if(RayAxisParameter(ray,drag.startPosition,drag.axisDirection,&p))
            object.position=Add(drag.startPosition,Mul(drag.axisDirection,p-drag.startAxisParameter));
    } else if(drag.kind==DragKind::ScaleAxis) {
        float p=drag.startAxisParameter;
        if(RayAxisParameter(ray,drag.startPosition,drag.axisDirection,&p)) {
            float d=p-drag.startAxisParameter;
            if(drag.axis==0) object.scale.x=std::max(0.02f,drag.startScale.x+d);
            if(drag.axis==1) object.scale.y=std::max(0.02f,drag.startScale.y+d);
            if(drag.axis==2) object.scale.z=std::max(0.02f,drag.startScale.z+d);
        }
    } else if(drag.kind==DragKind::RotateAxis) {
        Vector3 hit{};
        if(RayPlane(ray,drag.startPosition,drag.planeNormal,&hit)) {
            Vector3 off=Sub(hit,drag.startPosition);
            float angle=std::atan2(Dot(off,drag.planeV),Dot(off,drag.planeU));
            float delta=WrapAngle(angle-drag.startAngle)*(180.0f/PI_F);
            object.rotation=drag.startRotation;
            if(drag.axis==0) object.rotation.x+=delta;
            if(drag.axis==1) object.rotation.y+=delta;
            if(drag.axis==2) object.rotation.z+=delta;
        }
    }
}
} // namespace editor
