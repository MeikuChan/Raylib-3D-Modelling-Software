#include "Math3D.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace editor {
namespace {
constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD_F = PI_F / 180.0f;
}

float ClampFloat(float value, float minimum, float maximum) {
    return std::max(minimum, std::min(value, maximum));
}
Vector3 Add(Vector3 a, Vector3 b) { return { a.x+b.x, a.y+b.y, a.z+b.z }; }
Vector3 Sub(Vector3 a, Vector3 b) { return { a.x-b.x, a.y-b.y, a.z-b.z }; }
Vector3 Mul(Vector3 a, float s) { return { a.x*s, a.y*s, a.z*s }; }
Vector3 Div(Vector3 a, float s) { return { a.x/s, a.y/s, a.z/s }; }
float Dot(Vector3 a, Vector3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vector3 Cross(Vector3 a, Vector3 b) {
    return { a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x };
}
float Length(Vector3 v) { return std::sqrt(Dot(v,v)); }
Vector3 Normalize(Vector3 v) {
    const float len = Length(v);
    return len > 1.0e-6f ? Div(v,len) : Vector3{0,0,0};
}

Vector3 RotateEuler(Vector3 v, Vector3 degrees) {
    const float x = degrees.x*DEG_TO_RAD_F;
    const float y = degrees.y*DEG_TO_RAD_F;
    const float z = degrees.z*DEG_TO_RAD_F;
    Vector3 rx = { v.x, v.y*std::cos(x)-v.z*std::sin(x), v.y*std::sin(x)+v.z*std::cos(x) };
    Vector3 ry = { rx.x*std::cos(y)+rx.z*std::sin(y), rx.y, -rx.x*std::sin(y)+rx.z*std::cos(y) };
    return { ry.x*std::cos(z)-ry.y*std::sin(z), ry.x*std::sin(z)+ry.y*std::cos(z), ry.z };
}
Vector3 InverseRotateEuler(Vector3 v, Vector3 degrees) {
    const float x=-degrees.x*DEG_TO_RAD_F, y=-degrees.y*DEG_TO_RAD_F, z=-degrees.z*DEG_TO_RAD_F;
    Vector3 rz={v.x*std::cos(z)-v.y*std::sin(z),v.x*std::sin(z)+v.y*std::cos(z),v.z};
    Vector3 ry={rz.x*std::cos(y)+rz.z*std::sin(y),rz.y,-rz.x*std::sin(y)+rz.z*std::cos(y)};
    return {ry.x,ry.y*std::cos(x)-ry.z*std::sin(x),ry.y*std::sin(x)+ry.z*std::cos(x)};
}
Vector3 TransformPoint(const Object3D& object, Vector3 local) {
    Vector3 scaled={local.x*object.scale.x,local.y*object.scale.y,local.z*object.scale.z};
    return Add(object.position,RotateEuler(scaled,object.rotation));
}
Vector3 WorldDeltaToLocal(const Object3D& object, Vector3 delta) {
    Vector3 r=InverseRotateEuler(delta,object.rotation);
    return {r.x/std::max(0.0001f,object.scale.x),
            r.y/std::max(0.0001f,object.scale.y),
            r.z/std::max(0.0001f,object.scale.z)};
}
Vector3 ObjectAxis(const Object3D& object, int axis) {
    Vector3 basis=axis==0?Vector3{1,0,0}:(axis==1?Vector3{0,1,0}:Vector3{0,0,1});
    return Normalize(RotateEuler(basis,object.rotation));
}
Matrix ObjectTransformMatrix(const Object3D& object) {
    const Vector3 radians={object.rotation.x*DEG_TO_RAD_F,
                           object.rotation.y*DEG_TO_RAD_F,
                           object.rotation.z*DEG_TO_RAD_F};
    const Matrix scale=MatrixScale(object.scale.x,object.scale.y,object.scale.z);
    const Matrix rotation=MatrixRotateXYZ(radians);
    const Matrix translation=MatrixTranslate(object.position.x,object.position.y,object.position.z);
    return MatrixMultiply(translation,MatrixMultiply(rotation,scale));
}
Ray MouseRay(Camera3D camera) { return GetScreenToWorldRay(GetMousePosition(),camera); }
bool RayPlane(Ray ray, Vector3 point, Vector3 normal, Vector3* hit) {
    const float denom=Dot(ray.direction,normal);
    if(std::fabs(denom)<1.0e-6f) return false;
    const float t=Dot(Sub(point,ray.position),normal)/denom;
    if(t<0.0f) return false;
    *hit=Add(ray.position,Mul(ray.direction,t));
    return true;
}
bool RayAxisParameter(Ray ray, Vector3 linePoint, Vector3 axis, float* parameter) {
    const Vector3 w=Sub(ray.position,linePoint);
    const float a=Dot(ray.direction,ray.direction), b=Dot(ray.direction,axis);
    const float c=Dot(axis,axis), d=Dot(ray.direction,w), e=Dot(axis,w);
    const float denominator=a*c-b*b;
    if(std::fabs(denominator)<1.0e-5f) return false;
    *parameter=(a*e-b*d)/denominator;
    return true;
}
bool RayTriangle(Ray ray, Vector3 v0, Vector3 v1, Vector3 v2, float* distance) {
    const Vector3 e1=Sub(v1,v0), e2=Sub(v2,v0);
    const Vector3 p=Cross(ray.direction,e2);
    const float det=Dot(e1,p);
    if(std::fabs(det)<1.0e-7f) return false;
    const float inv=1.0f/det;
    const Vector3 tvec=Sub(ray.position,v0);
    const float u=Dot(tvec,p)*inv;
    if(u<0.0f||u>1.0f) return false;
    const Vector3 q=Cross(tvec,e1);
    const float v=Dot(ray.direction,q)*inv;
    if(v<0.0f||u+v>1.0f) return false;
    const float t=Dot(e2,q)*inv;
    if(t<=0.0f) return false;
    *distance=t;
    return true;
}
float PointSegmentDistance(Vector2 p, Vector2 a, Vector2 b) {
    const Vector2 ab={b.x-a.x,b.y-a.y}, ap={p.x-a.x,p.y-a.y};
    const float len2=ab.x*ab.x+ab.y*ab.y;
    const float t=len2>0.0001f?ClampFloat((ap.x*ab.x+ap.y*ab.y)/len2,0.0f,1.0f):0.0f;
    const Vector2 q={a.x+ab.x*t,a.y+ab.y*t};
    return std::sqrt((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y));
}
Vector3 AxisPlaneU(const Object3D& object,int axis) { return ObjectAxis(object,axis==0?1:0); }
Vector3 AxisPlaneV(const Object3D& object,int axis) { return ObjectAxis(object,axis==2?1:2); }
float WrapAngle(float a) {
    while(a>PI_F) a-=2.0f*PI_F;
    while(a<-PI_F) a+=2.0f*PI_F;
    return a;
}
} // namespace editor
