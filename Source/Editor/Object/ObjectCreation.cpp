#include "CubeFactory.h"
#include <cmath>

namespace editor {
namespace {
void FinalizePrimitive(Object3D& object, const std::vector<Object3D>& objects) {
    object.position={static_cast<float>(objects.size())*1.75f,0.0f,0.0f};
    const unsigned char tint=static_cast<unsigned char>(150+(objects.size()*13)%45);
    object.color={tint,static_cast<unsigned char>(165+(objects.size()*7)%35),195,255};
}
MeshFace Face(std::initializer_list<int> ids) {
    MeshFace face; face.indices.assign(ids.begin(),ids.end()); return face;
}
}

void AddCube(std::vector<Object3D>& objects) {
    Object3D o; o.name="Cube "+std::to_string(objects.size()+1);
    const float h=0.5f;
    o.vertices={{-h,-h,-h},{h,-h,-h},{h,h,-h},{-h,h,-h},
                 {-h,-h,h},{h,-h,h},{h,h,h},{-h,h,h}};
    o.uvs={{0,0},{1,0},{1,1},{0,1},{0,0},{1,0},{1,1},{0,1}};
    // Outward-facing quad winding.
    o.faces={Face({0,3,2,1}),Face({4,5,6,7}),Face({0,4,7,3}),
             Face({1,2,6,5}),Face({0,1,5,4}),Face({3,7,6,2})};
    FinalizePrimitive(o,objects);
    objects.push_back(std::move(o));
}

void AddCylinder(std::vector<Object3D>& objects,int slices) {
    slices=std::max(8,std::min(slices,96));
    Object3D o; o.name="Cylinder "+std::to_string(objects.size()+1);
    constexpr float pi=3.14159265358979323846f;
    for(int ring=0;ring<2;++ring) {
        const float y=ring==0?-0.5f:0.5f;
        for(int i=0;i<slices;++i) {
            const float a=2.0f*pi*static_cast<float>(i)/static_cast<float>(slices);
            o.vertices.push_back({0.5f*std::cos(a),y,0.5f*std::sin(a)});
            o.uvs.push_back({static_cast<float>(i)/slices,static_cast<float>(ring)});
        }
    }
    for(int i=0;i<slices;++i) {
        const int n=(i+1)%slices;
        o.faces.push_back(Face({i,slices+i,slices+n,n}));
    }
    MeshFace bottom,top;
    for(int i=0;i<slices;++i) bottom.indices.push_back(i);
    for(int i=slices-1;i>=0;--i) top.indices.push_back(slices+i);
    o.faces.push_back(std::move(bottom)); o.faces.push_back(std::move(top));
    FinalizePrimitive(o,objects); objects.push_back(std::move(o));
}

void AddUVSphere(std::vector<Object3D>& objects,int rings,int slices) {
    rings=std::max(4,std::min(rings,64)); slices=std::max(8,std::min(slices,128));
    Object3D o; o.name="UV Sphere "+std::to_string(objects.size()+1);
    constexpr float pi=3.14159265358979323846f;
    for(int r=0;r<=rings;++r) {
        const float v=static_cast<float>(r)/rings;
        const float phi=pi*v;
        for(int s=0;s<=slices;++s) {
            const float u=static_cast<float>(s)/slices;
            const float theta=2.0f*pi*u;
            o.vertices.push_back({0.5f*std::sin(phi)*std::cos(theta),
                                  0.5f*std::cos(phi),
                                  0.5f*std::sin(phi)*std::sin(theta)});
            o.uvs.push_back({u,v});
        }
    }
    const int stride=slices+1;
    for(int r=0;r<rings;++r) {
        for(int s=0;s<slices;++s) {
            const int a=r*stride+s,b=a+1,c=a+stride+1,d=a+stride;
            if(r==0) o.faces.push_back(Face({a,c,d}));
            else if(r==rings-1) o.faces.push_back(Face({a,b,c}));
            else o.faces.push_back(Face({a,b,c,d}));
        }
    }
    FinalizePrimitive(o,objects); objects.push_back(std::move(o));
}

void AddGroundPlane(std::vector<Object3D>& objects,float size) {
    Object3D o; o.name="Ground Plane";
    const float h=size*0.5f;
    o.vertices={{-h,0,-h},{-h,0,h},{h,0,h},{h,0,-h}};
    o.uvs={{0,0},{0,size},{size,size},{size,0}};
    o.faces={Face({0,1,2,3})};
    o.color={105,112,125,255};
    o.position={0,-0.02f,0};
    objects.push_back(std::move(o));
}

void AddPointLight(EditorState& state) {
    Light3D light;
    light.name="Point Light "+std::to_string(state.lights.size()+1);
    light.position={state.camera.target.x+1.5f,state.camera.target.y+3.0f,state.camera.target.z+1.5f};
    light.color={255,244,220,255};
    light.intensity=2.2f;
    light.radius=8.0f;
    state.lights.push_back(light);
    state.statusMessage="Added "+light.name;
    state.statusSeconds=3.0f;
}
} // namespace editor
