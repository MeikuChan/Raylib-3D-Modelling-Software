#include "Lighting.h"
#include "Math3D.h"
#include "MeshEditor.h"

#include <algorithm>
#include <cmath>

namespace editor {
namespace {
bool IsShadowed(Vector3 origin, Vector3 direction, float maxDistance,
                const Object3D& owner, std::size_t ownerFace,
                const std::vector<Object3D>& scene) {
    const Ray ray{origin,direction};
    for (const Object3D& object : scene) {
        const auto world=WorldVertices(object);
        for (std::size_t fi=0; fi<object.faces.size(); ++fi) {
            if (&object==&owner && fi==ownerFace) continue;
            const auto& face=object.faces[fi].indices;
            if(face.size()<3) continue;
            for(std::size_t k=1;k+1<face.size();++k) {
                const int ia=face[0], ib=face[k], ic=face[k+1];
                if(ia<0||ib<0||ic<0||ia>=static_cast<int>(world.size())||
                   ib>=static_cast<int>(world.size())||ic>=static_cast<int>(world.size())) continue;
                float t=0.0f;
                if(RayTriangle(ray,world[ia],world[ib],world[ic],&t) && t>0.005f && t<maxDistance-0.01f)
                    return true;
            }
        }
    }
    return false;
}
unsigned char ToByte(float v) {
    return static_cast<unsigned char>(std::max(0.0f,std::min(255.0f,v)));
}
}

Color CalculateLitFaceColor(Color base,Vector3 a,Vector3 b,Vector3 c,
                            const Object3D& owner,std::size_t ownerFace,
                            const std::vector<Object3D>& scene,
                            const std::vector<Light3D>& lights) {
    Vector3 normal=Normalize(Cross(Sub(b,a),Sub(c,a)));
    if(Length(normal)<0.0001f) return base;
    const Vector3 center=Mul(Add(Add(a,b),c),1.0f/3.0f);
    float red=0.17f,green=0.17f,blue=0.17f;

    for(const Light3D& light:lights) {
        if(!light.enabled) continue;
        const Vector3 delta=Sub(light.position,center);
        const float distance=Length(delta);
        if(distance<0.0001f || distance>light.radius) continue;
        const Vector3 direction=Div(delta,distance);
        const float diffuse=std::max(0.0f,Dot(normal,direction));
        if(diffuse<=0.0f) continue;

        const Vector3 origin=Add(center,Mul(normal,0.003f));
        const bool shadow=IsShadowed(origin,direction,distance,owner,ownerFace,scene);
        const float attenuation=light.intensity/(1.0f+distance*distance*0.035f);
        const float visibility=shadow?0.10f:1.0f;
        const float amount=diffuse*attenuation*visibility;
        red+=amount*(light.color.r/255.0f);
        green+=amount*(light.color.g/255.0f);
        blue+=amount*(light.color.b/255.0f);
    }

    return {ToByte(base.r*red),ToByte(base.g*green),ToByte(base.b*blue),base.a};
}

void DrawLightMarkers(const std::vector<Light3D>& lights) {
    for(const Light3D& light:lights) {
        if(!light.enabled) continue;
        DrawSphere(light.position,0.14f,light.color);
        DrawSphereWires(light.position,0.19f,8,8,Color{255,235,145,220});
        DrawSphereWires(light.position,std::max(0.25f,light.radius),12,12,Color{255,225,140,65});
    }
}
} // namespace editor
