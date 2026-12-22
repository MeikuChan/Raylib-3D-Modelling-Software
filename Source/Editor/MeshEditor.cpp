#include "MeshEditor.h"
#include "Lighting.h"
#include "Math3D.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>

namespace editor {

struct RenderAsset {
    Mesh mesh{};
    Material material{};
    struct TriangleInfo { int face=0; int a=0; int b=0; int c=0; };
    std::vector<TriangleInfo> triangles;
    bool uploaded=false;

    ~RenderAsset() {
        if(uploaded || mesh.vertices || mesh.colors || mesh.vboId) UnloadMesh(mesh);
        if(material.maps) UnloadMaterial(material);
    }
};

namespace {
Vector2 GetUV(const Object3D& object,int index) {
    if(index>=0 && index<static_cast<int>(object.uvs.size())) return object.uvs[index];
    const Vector3 v=object.vertices[index];
    return {v.x+0.5f,v.z+0.5f};
}
void AppendVertex(RenderAsset& asset,int index,Vector3 normal,const Object3D& object) {
    const int i=asset.mesh.vertexCount;
    asset.mesh.vertices[i*3+0]=object.vertices[index].x;
    asset.mesh.vertices[i*3+1]=object.vertices[index].y;
    asset.mesh.vertices[i*3+2]=object.vertices[index].z;
    const Vector2 uv=GetUV(object,index);
    asset.mesh.texcoords[i*2+0]=uv.x;
    asset.mesh.texcoords[i*2+1]=uv.y;
    asset.mesh.normals[i*3+0]=normal.x;
    asset.mesh.normals[i*3+1]=normal.y;
    asset.mesh.normals[i*3+2]=normal.z;
    asset.mesh.colors[i*4+0]=255;
    asset.mesh.colors[i*4+1]=255;
    asset.mesh.colors[i*4+2]=255;
    asset.mesh.colors[i*4+3]=255;
    asset.mesh.vertexCount++;
}
std::shared_ptr<RenderAsset> BuildRenderAsset(const Object3D& object) {
    std::size_t triangleCount=0;
    for(const auto& face:object.faces) if(face.indices.size()>=3) triangleCount+=face.indices.size()-2;
    if(triangleCount==0) return {};

    auto asset=std::make_shared<RenderAsset>();
    asset->mesh.vertexCount=0;
    asset->mesh.triangleCount=static_cast<int>(triangleCount);
    const int count=static_cast<int>(triangleCount*3);
    asset->mesh.vertices=static_cast<float*>(MemAlloc(sizeof(float)*count*3));
    asset->mesh.texcoords=static_cast<float*>(MemAlloc(sizeof(float)*count*2));
    asset->mesh.normals=static_cast<float*>(MemAlloc(sizeof(float)*count*3));
    asset->mesh.colors=static_cast<unsigned char*>(MemAlloc(sizeof(unsigned char)*count*4));
    if(!asset->mesh.vertices||!asset->mesh.texcoords||!asset->mesh.normals||!asset->mesh.colors) return {};

    for(std::size_t fi=0;fi<object.faces.size();++fi) {
        const auto& ids=object.faces[fi].indices;
        if(ids.size()<3) continue;
        for(std::size_t k=1;k+1<ids.size();++k) {
            const int a=ids[0],b=ids[k],c=ids[k+1];
            if(a<0||b<0||c<0||a>=static_cast<int>(object.vertices.size())||
               b>=static_cast<int>(object.vertices.size())||c>=static_cast<int>(object.vertices.size())) continue;
            const Vector3 normal=Normalize(Cross(Sub(object.vertices[b],object.vertices[a]),
                                                 Sub(object.vertices[c],object.vertices[a])));
            AppendVertex(*asset,a,normal,object);
            AppendVertex(*asset,b,normal,object);
            AppendVertex(*asset,c,normal,object);
            asset->triangles.push_back({static_cast<int>(fi),a,b,c});
        }
    }
    asset->mesh.triangleCount=asset->mesh.vertexCount/3;
    asset->material=LoadMaterialDefault();
    if(!object.texturePath.empty()) {
        Texture2D texture=LoadTexture(object.texturePath.c_str());
        if(IsTextureValid(texture)) {
            SetMaterialTexture(&asset->material,MATERIAL_MAP_ALBEDO,texture);
        } else {
            TraceLog(LOG_WARNING,"RAYFINS: could not load texture: %s",object.texturePath.c_str());
        }
    }
    UploadMesh(&asset->mesh,true);
    asset->uploaded=true;
    return asset;
}

void DrawWireEdges(const Object3D& object,Color color) {
    const auto world=WorldVertices(object);
    std::set<std::pair<int,int>> edges;
    for(const auto& face:object.faces) {
        for(std::size_t i=0;i<face.indices.size();++i) {
            int a=face.indices[i],b=face.indices[(i+1)%face.indices.size()];
            if(a<0||b<0||a>=static_cast<int>(world.size())||b>=static_cast<int>(world.size())) continue;
            if(a>b) std::swap(a,b);
            edges.insert({a,b});
        }
    }
    for(const auto& edge:edges) DrawLine3D(world[edge.first],world[edge.second],color);
}
}

std::vector<Vector3> WorldVertices(const Object3D& object) {
    std::vector<Vector3> result; result.reserve(object.vertices.size());
    for(Vector3 v:object.vertices) result.push_back(TransformPoint(object,v));
    return result;
}

int PickObject(const std::vector<Object3D>& objects,Ray ray) {
    int picked=-1; float nearest=1.0e30f;
    for(std::size_t oi=0;oi<objects.size();++oi) {
        const auto world=WorldVertices(objects[oi]);
        for(const auto& face:objects[oi].faces) {
            const auto& ids=face.indices;
            if(ids.size()<3) continue;
            for(std::size_t k=1;k+1<ids.size();++k) {
                int a=ids[0],b=ids[k],c=ids[k+1];
                if(a<0||b<0||c<0||a>=static_cast<int>(world.size())||
                   b>=static_cast<int>(world.size())||c>=static_cast<int>(world.size())) continue;
                float t=0.0f;
                if(RayTriangle(ray,world[a],world[b],world[c],&t)&&t<nearest) {
                    nearest=t; picked=static_cast<int>(oi);
                }
            }
        }
    }
    return picked;
}

void InvalidateObjectMesh(Object3D& object) { object.renderAsset.reset(); }

void DrawObject(Object3D& object,bool selected,RenderMode mode,
                const std::vector<Object3D>& scene,const std::vector<Light3D>& lights) {
    if(mode==RenderMode::Wireframe) {
        DrawWireEdges(object,selected?Color{255,205,70,255}:Color{85,95,110,255});
        return;
    }

    if(mode==RenderMode::Solid) {
        const auto world=WorldVertices(object);
        for(const auto& face:object.faces) {
            const auto& ids=face.indices;
            if(ids.size()<3) continue;
            for(std::size_t k=1;k+1<ids.size();++k) {
                if(ids[0]>=static_cast<int>(world.size())||ids[k]>=static_cast<int>(world.size())||
                   ids[k+1]>=static_cast<int>(world.size())) continue;
                DrawTriangle3D(world[ids[0]],world[ids[k]],world[ids[k+1]],Color{178,183,193,255});
            }
        }
    } else {
        if(!object.renderAsset) object.renderAsset=BuildRenderAsset(object);
        if(object.renderAsset) {
            RenderAsset& asset=*object.renderAsset;
            const auto world=WorldVertices(object);
            int out=0;
            for(const auto& tri:asset.triangles) {
                Color color=object.color;
                if(mode==RenderMode::Rendered && tri.face>=0 &&
                   tri.face<static_cast<int>(object.faces.size())) {
                    color=CalculateLitFaceColor(object.color,
                        world[tri.a],world[tri.b],world[tri.c],
                        object,static_cast<std::size_t>(tri.face),scene,lights);
                }
                for(int n=0;n<3;++n) {
                    asset.mesh.colors[out*4+0]=color.r;
                    asset.mesh.colors[out*4+1]=color.g;
                    asset.mesh.colors[out*4+2]=color.b;
                    asset.mesh.colors[out*4+3]=color.a;
                    ++out;
                }
            }
            if(asset.mesh.colors && asset.mesh.vertexCount>0)
                UpdateMeshBuffer(asset.mesh,3,asset.mesh.colors,asset.mesh.vertexCount*4,0);
            DrawMesh(asset.mesh,asset.material,ObjectTransformMatrix(object));
        }
    }

    if(selected) DrawWireEdges(object,Color{32,35,42,235});
}
void ShutdownMeshResources(std::vector<Object3D>& objects) {
    for(auto& object:objects) object.renderAsset.reset();
}

} // namespace editor
