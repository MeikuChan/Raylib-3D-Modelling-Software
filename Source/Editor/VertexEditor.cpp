#include "VertexEditor.h"
#include "Math3D.h"
#include "MeshEditor.h"

#include <algorithm>
#include <cmath>

namespace editor {
namespace {
bool RaySphereHit(Ray ray,Vector3 center,float radius,float& tOut) {
    const Vector3 oc=Sub(ray.position,center);
    const float a=Dot(ray.direction,ray.direction);
    const float b=2.0f*Dot(oc,ray.direction);
    const float c=Dot(oc,oc)-radius*radius;
    const float disc=b*b-4.0f*a*c;
    if(disc<0.0f||a<1.0e-8f) return false;
    const float root=std::sqrt(disc);
    float t=(-b-root)/(2.0f*a);
    if(t<0.0f) t=(-b+root)/(2.0f*a);
    if(t<0.0f) return false;
    tOut=t; return true;
}
}
void DrawVertexHandles(const Object3D& object,int selectedVertex) {
    const auto world=WorldVertices(object);
    for(std::size_t i=0;i<world.size();++i) {
        const bool active=static_cast<int>(i)==selectedVertex;
        constexpr float radius=0.072f; // Picking uses this same world-space sphere radius.
        DrawSphere(world[i],radius,active?YELLOW:Color{235,242,255,255});
        DrawSphereWires(world[i],active?0.092f:0.081f,8,8,active?ORANGE:Color{55,65,78,255});
    }
}
int HitVertex(const Object3D& object,Camera3D camera,Vector2 mouse) {
    const auto world=WorldVertices(object);
    const Ray ray=GetScreenToWorldRay(mouse,camera);
    float nearest=1.0e30f; int hit=-1;
    for(std::size_t i=0;i<world.size();++i) {
        float t=0.0f;
        constexpr float radius=0.072f;
        if(RaySphereHit(ray,world[i],radius,t)&&t<nearest) {
            nearest=t; hit=static_cast<int>(i);
        }
    }
    return hit;
}
bool BeginVertexDrag(DragState& drag,const Object3D& object,int vertex,Camera3D camera) {
    if(vertex<0||vertex>=static_cast<int>(object.vertices.size())) return false;
    const auto world=WorldVertices(object);
    drag={}; drag.kind=DragKind::Vertex; drag.vertex=vertex;
    drag.vertexStartWorld=world[vertex];
    drag.vertexStartLocal=object.vertices[vertex];
    drag.planeNormal=Normalize(Sub(camera.target,camera.position));
    return true;
}
void UpdateVertexDrag(DragState& drag,Object3D& object,Camera3D camera) {
    if(drag.kind!=DragKind::Vertex||drag.vertex<0||
       drag.vertex>=static_cast<int>(object.vertices.size())) return;
    Vector3 hit{};
    if(RayPlane(MouseRay(camera),drag.vertexStartWorld,drag.planeNormal,&hit)) {
        object.vertices[drag.vertex]=Add(drag.vertexStartLocal,
            WorldDeltaToLocal(object,Sub(hit,drag.vertexStartWorld)));
        InvalidateObjectMesh(object);
    }
}
} // namespace editor
