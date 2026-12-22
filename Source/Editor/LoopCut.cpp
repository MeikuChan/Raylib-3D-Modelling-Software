#include "LoopCut.h"
#include "Math3D.h"
#include "MeshEditor.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <queue>
#include <set>

namespace editor {
namespace {
using EdgeKey=std::pair<int,int>;
EdgeKey MakeKey(int a,int b) { return a<b?EdgeKey{a,b}:EdgeKey{b,a}; }
float ToCanonicalT(int a,int b,float t) { return a<b?t:1.0f-t; }
float FromCanonicalT(int a,int b,float t) { return a<b?t:1.0f-t; }

struct EdgeHit { int a=-1; int b=-1; float t=0.5f; float distance=1.0e9f; };
EdgeHit FindEdgeHit(const Object3D& object,Camera3D camera,Vector2 mouse) {
    const auto world=WorldVertices(object);
    EdgeHit best;
    for(const auto& face:object.faces) {
        for(std::size_t i=0;i<face.indices.size();++i) {
            int a=face.indices[i],b=face.indices[(i+1)%face.indices.size()];
            if(a<0||b<0||a>=static_cast<int>(world.size())||b>=static_cast<int>(world.size())) continue;
            Vector2 pa=GetWorldToScreen(world[a],camera),pb=GetWorldToScreen(world[b],camera);
            const float dx=pb.x-pa.x,dy=pb.y-pa.y;
            const float len2=dx*dx+dy*dy;
            const float t=len2>0.0001f?std::max(0.0f,std::min(1.0f,((mouse.x-pa.x)*dx+(mouse.y-pa.y)*dy)/len2)):0.5f;
            const Vector2 q={pa.x+dx*t,pa.y+dy*t};
            const float d=std::sqrt((mouse.x-q.x)*(mouse.x-q.x)+(mouse.y-q.y)*(mouse.y-q.y));
            if(d<best.distance) best={a,b,t,d};
        }
    }
    return best;
}
}

bool PerformLoopCutAtCursor(Object3D& object,Camera3D camera,Vector2 mouse,std::string& message) {
    if(object.faces.empty()) { message="Loop Cut: selected mesh has no faces."; return false; }
    const EdgeHit hit=FindEdgeHit(object,camera,mouse);
    if(hit.a<0||hit.distance>13.0f) { message="Loop Cut: click close to a quad edge."; return false; }

    std::map<EdgeKey,std::vector<std::size_t>> adjacency;
    for(std::size_t fi=0;fi<object.faces.size();++fi) {
        const auto& ids=object.faces[fi].indices;
        for(std::size_t i=0;i<ids.size();++i)
            adjacency[MakeKey(ids[i],ids[(i+1)%ids.size()])].push_back(fi);
    }

    const EdgeKey start=MakeKey(hit.a,hit.b);
    const float startT=ToCanonicalT(hit.a,hit.b,hit.t);
    std::map<EdgeKey,float> cutParameters;
    std::queue<std::pair<EdgeKey,float>> pending;
    pending.push({start,startT});

    while(!pending.empty()) {
        const auto item=pending.front(); pending.pop();
        const EdgeKey edge=item.first;
        const float canonicalT=item.second;
        if(cutParameters.find(edge)!=cutParameters.end()) continue;
        cutParameters[edge]=canonicalT;

        const auto adj=adjacency.find(edge);
        if(adj==adjacency.end()) continue;
        for(std::size_t fi:adj->second) {
            const auto& ids=object.faces[fi].indices;
            if(ids.size()!=4) continue; // Blender-style loop flow follows quads.
            for(int i=0;i<4;++i) {
                const int a=ids[i],b=ids[(i+1)%4];
                if(MakeKey(a,b)!=edge) continue;
                const float localT=FromCanonicalT(a,b,canonicalT);
                const int c=ids[(i+2)%4],d=ids[(i+3)%4];
                const float oppositeLocalT=1.0f-localT;
                const float oppositeCanonicalT=ToCanonicalT(c,d,oppositeLocalT);
                const EdgeKey opposite=MakeKey(c,d);
                if(cutParameters.find(opposite)==cutParameters.end())
                    pending.push({opposite,oppositeCanonicalT});
                break;
            }
        }
    }

    if(cutParameters.size()<2) {
        message="Loop Cut: this edge does not belong to a continuous quad loop.";
        return false;
    }

    std::map<EdgeKey,int> inserted;
    for(const auto& entry:cutParameters) {
        const int a=entry.first.first,b=entry.first.second;
        if(a<0||b<0||a>=static_cast<int>(object.vertices.size())||
           b>=static_cast<int>(object.vertices.size())) continue;
        const float t=entry.second;
        const Vector3 va=object.vertices[a],vb=object.vertices[b];
        const Vector3 v={va.x+(vb.x-va.x)*t,va.y+(vb.y-va.y)*t,va.z+(vb.z-va.z)*t};
        const int newIndex=static_cast<int>(object.vertices.size());
        object.vertices.push_back(v);
        Vector2 uvA=(a<static_cast<int>(object.uvs.size()))?object.uvs[a]:Vector2{0,0};
        Vector2 uvB=(b<static_cast<int>(object.uvs.size()))?object.uvs[b]:Vector2{1,1};
        object.uvs.push_back({uvA.x+(uvB.x-uvA.x)*t,uvA.y+(uvB.y-uvA.y)*t});
        inserted[entry.first]=newIndex;
    }

    std::vector<MeshFace> newFaces;
    newFaces.reserve(object.faces.size()+inserted.size());
    int splitCount=0;
    for(const MeshFace& face:object.faces) {
        const auto& ids=face.indices;
        if(ids.size()!=4) { newFaces.push_back(face); continue; }
        bool split=false;
        for(int i=0;i<4;++i) {
            const int a=ids[i],b=ids[(i+1)%4],c=ids[(i+2)%4],d=ids[(i+3)%4];
            auto first=inserted.find(MakeKey(a,b));
            auto opposite=inserted.find(MakeKey(c,d));
            if(first==inserted.end()||opposite==inserted.end()) continue;
            const int cutAB=first->second,cutCD=opposite->second;
            MeshFace left,right;
            left.indices={a,cutAB,cutCD,d};
            right.indices={cutAB,b,c,cutCD};
            newFaces.push_back(std::move(left));
            newFaces.push_back(std::move(right));
            split=true; ++splitCount; break;
        }
        if(!split) newFaces.push_back(face);
    }

    if(splitCount==0) {
        message="Loop Cut: no continuous quad faces could be split.";
        return false;
    }

    object.faces=std::move(newFaces);
    InvalidateObjectMesh(object);
    message="Loop Cut inserted across "+std::to_string(splitCount)+" quad faces.";
    return true;
}
} // namespace editor
