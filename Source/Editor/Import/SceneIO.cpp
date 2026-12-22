#include "SceneIO.h"
#include "Math3D.h"

#include <algorithm>
#include <cstdint>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>

#if defined(RAYFINS_HAS_ASSIMP)
    #include <assimp/Importer.hpp>
    #include <assimp/Exporter.hpp>
    #include <assimp/scene.h>
    #include <assimp/postprocess.h>
    #include <assimp/material.h>
#endif

namespace editor {
namespace {
int ResolveObjIndex(int raw,int count) {
    if(raw>0) return raw-1;
    if(raw<0) return count+raw;
    return -1;
}
bool ParseObjFaceToken(const std::string& token,int posCount,int uvCount,
                       int& posIndex,int& uvIndex) {
    const std::size_t first=token.find('/');
    if(first==std::string::npos) {
        try { posIndex=ResolveObjIndex(std::stoi(token),posCount); }
        catch(...) { return false; }
        uvIndex=-1;
    } else {
        try { posIndex=ResolveObjIndex(std::stoi(token.substr(0,first)),posCount); }
        catch(...) { return false; }
        const std::size_t second=token.find('/',first+1);
        if(second==std::string::npos) {
            const std::string uv=token.substr(first+1);
            try { uvIndex=uv.empty()?-1:ResolveObjIndex(std::stoi(uv),uvCount); }
            catch(...) { uvIndex=-1; }
        } else {
            const std::string uv=token.substr(first+1,second-first-1);
            try { uvIndex=uv.empty()?-1:ResolveObjIndex(std::stoi(uv),uvCount); }
            catch(...) { uvIndex=-1; }
        }
    }
    return posIndex>=0&&posIndex<posCount;
}
std::string LowerExtension(const std::string& path) {
    std::string ext=std::filesystem::path(path).extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return ext;
}
}

bool ImportOBJ(const std::string& path,std::vector<Object3D>& destination,std::string& message) {
    std::ifstream file(path);
    if(!file) { message="OBJ import failed: could not open file."; return false; }

    std::vector<Vector3> sourcePositions;
    std::vector<Vector2> sourceUVs;
    Object3D object;
    object.name=std::filesystem::path(path).stem().string();
    std::unordered_map<std::uint64_t,int> vertexMap;
    std::string line;
    while(std::getline(file,line)) {
        if(line.empty()||line[0]=='#') continue;
        std::istringstream stream(line);
        std::string kind; stream>>kind;
        if(kind=="v") {
            Vector3 v{}; stream>>v.x>>v.y>>v.z;
            sourcePositions.push_back(v);
        } else if(kind=="vt") {
            Vector2 uv{}; stream>>uv.x>>uv.y;
            sourceUVs.push_back({uv.x,1.0f-uv.y});
        } else if(kind=="f") {
            MeshFace face;
            std::string token;
            while(stream>>token) {
                int vi=-1,ti=-1;
                if(!ParseObjFaceToken(token,static_cast<int>(sourcePositions.size()),
                                      static_cast<int>(sourceUVs.size()),vi,ti)) continue;
                const std::uint64_t key=(static_cast<std::uint64_t>(static_cast<unsigned int>(vi))<<32) |
                                        static_cast<unsigned int>(ti+1);
                auto found=vertexMap.find(key);
                int index=-1;
                if(found==vertexMap.end()) {
                    index=static_cast<int>(object.vertices.size());
                    object.vertices.push_back(sourcePositions[vi]);
                    object.uvs.push_back(ti>=0&&ti<static_cast<int>(sourceUVs.size())?sourceUVs[ti]:
                                         Vector2{sourcePositions[vi].x,sourcePositions[vi].z});
                    vertexMap.emplace(key,index);
                } else index=found->second;
                face.indices.push_back(index);
            }
            if(face.indices.size()>=3) object.faces.push_back(std::move(face));
        }
    }
    if(object.vertices.empty()||object.faces.empty()) {
        message="OBJ import failed: no polygon mesh was found.";
        return false;
    }
    object.color={185,190,205,255};
    destination.push_back(std::move(object));
    message="Imported OBJ: "+std::filesystem::path(path).filename().string();
    return true;
}

bool IsAssimpAvailable() {
#if defined(RAYFINS_HAS_ASSIMP)
    return true;
#else
    return false;
#endif
}

bool ImportFBX(const std::string& path,std::vector<Object3D>& destination,std::string& message) {
#if defined(RAYFINS_HAS_ASSIMP)
    Assimp::Importer importer;
    const aiScene* scene=importer.ReadFile(path.c_str(),
        aiProcess_Triangulate|aiProcess_JoinIdenticalVertices|
        aiProcess_GenSmoothNormals|aiProcess_PreTransformVertices|
        aiProcess_ImproveCacheLocality);
    if(!scene||!scene->HasMeshes()) {
        message="FBX import failed: "+std::string(importer.GetErrorString());
        return false;
    }
    std::size_t added=0;
    for(unsigned int mi=0;mi<scene->mNumMeshes;++mi) {
        const aiMesh* mesh=scene->mMeshes[mi];
        if(!mesh||mesh->mNumVertices==0||mesh->mNumFaces==0) continue;
        Object3D object;
        object.name=mesh->mName.length>0?mesh->mName.C_Str():
                    std::filesystem::path(path).stem().string()+"_"+std::to_string(mi+1);
        object.vertices.reserve(mesh->mNumVertices);
        object.uvs.reserve(mesh->mNumVertices);
        for(unsigned int i=0;i<mesh->mNumVertices;++i) {
            const aiVector3D p=mesh->mVertices[i];
            object.vertices.push_back({p.x,p.y,p.z});
            if(mesh->HasTextureCoords(0)) {
                const aiVector3D uv=mesh->mTextureCoords[0][i];
                object.uvs.push_back({uv.x,1.0f-uv.y});
            } else object.uvs.push_back({p.x,p.z});
        }
        for(unsigned int fi=0;fi<mesh->mNumFaces;++fi) {
            const aiFace& af=mesh->mFaces[fi];
            if(af.mNumIndices<3) continue;
            MeshFace face;
            for(unsigned int k=0;k<af.mNumIndices;++k)
                face.indices.push_back(static_cast<int>(af.mIndices[k]));
            object.faces.push_back(std::move(face));
        }
        if(mesh->mMaterialIndex<scene->mNumMaterials) {
            aiColor4D diffuse;
            if(aiGetMaterialColor(scene->mMaterials[mesh->mMaterialIndex],AI_MATKEY_COLOR_DIFFUSE,&diffuse)==AI_SUCCESS)
                object.color={static_cast<unsigned char>(std::max(0.0f,std::min(255.0f,diffuse.r*255.0f))),
                              static_cast<unsigned char>(std::max(0.0f,std::min(255.0f,diffuse.g*255.0f))),
                              static_cast<unsigned char>(std::max(0.0f,std::min(255.0f,diffuse.b*255.0f))),255};
        }
        if(!object.faces.empty()) { destination.push_back(std::move(object)); ++added; }
    }
    if(added==0) { message="FBX import found no polygon meshes."; return false; }
    message="Imported FBX: "+std::to_string(added)+" mesh(es).";
    return true;
#else
    (void)path; (void)destination;
    message="FBX import is optional and needs Assimp. Install it with: vcpkg install assimp:x64-windows";
    return false;
#endif
}

bool ImportSceneAsset(const std::string& path,std::vector<Object3D>& destination,std::string& message) {
    const std::string ext=LowerExtension(path);
    if(ext==".obj") return ImportOBJ(path,destination,message);
    if(ext==".fbx") return ImportFBX(path,destination,message);
    message="Unsupported file type. Choose an OBJ or FBX file.";
    return false;
}

bool ExportSceneFBX(const std::string& path,const std::vector<Object3D>& objects,std::string& message) {
#if defined(RAYFINS_HAS_ASSIMP)
    if(objects.empty()) { message="Nothing to export."; return false; }
    aiScene* scene=new aiScene();
    scene->mRootNode=new aiNode();
    scene->mRootNode->mName=aiString("RayfinsScene");
    std::vector<const Object3D*> exportable;
    for(const auto& object:objects) if(!object.vertices.empty()&&!object.faces.empty()) exportable.push_back(&object);
    if(exportable.empty()) { delete scene; message="No mesh objects to export."; return false; }

    // One FBX material per editor object. The FBX stores geometry, UVs,
    // diffuse colors and external texture paths, never Raylib structures.
    scene->mNumMaterials=static_cast<unsigned int>(exportable.size());
    scene->mMaterials=new aiMaterial*[scene->mNumMaterials]();
    for(unsigned int mi=0;mi<scene->mNumMaterials;++mi) {
        const Object3D& object=*exportable[mi];
        aiMaterial* material=new aiMaterial();
        scene->mMaterials[mi]=material;
        aiColor4D color(object.color.r/255.0f,object.color.g/255.0f,object.color.b/255.0f,1.0f);
        material->AddProperty(&color,1,AI_MATKEY_COLOR_DIFFUSE);
        if(!object.texturePath.empty()) {
            aiString texturePath(object.texturePath);
            material->AddProperty(&texturePath,1,AI_MATKEY_TEXTURE(aiTextureType_DIFFUSE,0));
        }
    }

    scene->mNumMeshes=static_cast<unsigned int>(exportable.size());
    scene->mMeshes=new aiMesh*[scene->mNumMeshes]();
    scene->mRootNode->mNumMeshes=scene->mNumMeshes;
    scene->mRootNode->mMeshes=new unsigned int[scene->mNumMeshes];
    for(unsigned int mi=0;mi<scene->mNumMeshes;++mi) {
        const Object3D& object=*exportable[mi];
        aiMesh* mesh=new aiMesh();
        scene->mMeshes[mi]=mesh;
        scene->mRootNode->mMeshes[mi]=mi;
        mesh->mName=aiString(object.name);
        mesh->mMaterialIndex=mi;
        mesh->mPrimitiveTypes=aiPrimitiveType_POLYGON;
        mesh->mNumVertices=static_cast<unsigned int>(object.vertices.size());
        mesh->mVertices=new aiVector3D[mesh->mNumVertices];
        mesh->mTextureCoords[0]=new aiVector3D[mesh->mNumVertices];
        mesh->mNumUVComponents[0]=2;
        for(unsigned int vi=0;vi<mesh->mNumVertices;++vi) {
            Vector3 w=TransformPoint(object,object.vertices[vi]);
            mesh->mVertices[vi]=aiVector3D(w.x,w.y,w.z);
            Vector2 uv=vi<object.uvs.size()?object.uvs[vi]:Vector2{0,0};
            mesh->mTextureCoords[0][vi]=aiVector3D(uv.x,uv.y,0.0f);
        }
        mesh->mNumFaces=static_cast<unsigned int>(object.faces.size());
        mesh->mFaces=new aiFace[mesh->mNumFaces];
        for(unsigned int fi=0;fi<mesh->mNumFaces;++fi) {
            const auto& ids=object.faces[fi].indices;
            aiFace& face=mesh->mFaces[fi];
            face.mNumIndices=static_cast<unsigned int>(ids.size());
            face.mIndices=new unsigned int[face.mNumIndices];
            for(unsigned int k=0;k<face.mNumIndices;++k) face.mIndices[k]=static_cast<unsigned int>(ids[k]);
        }
        aiColor4D color(object.color.r/255.0f,object.color.g/255.0f,object.color.b/255.0f,1.0f);
        mesh->mColors[0]=new aiColor4D[mesh->mNumVertices];
        for(unsigned int vi=0;vi<mesh->mNumVertices;++vi) mesh->mColors[0][vi]=color;
    }
    Assimp::Exporter exporter;
    const aiReturn result=exporter.Export(scene,"fbx",path.c_str(),aiProcess_Triangulate|aiProcess_GenNormals);
    const std::string error=exporter.GetErrorString();
    delete scene;
    if(result!=AI_SUCCESS) { message="FBX export failed: "+error; return false; }
    message="Exported scene to FBX without any Raylib runtime data.";
    return true;
#else
    (void)path; (void)objects;
    message="FBX export requires Assimp. Install it with: vcpkg install assimp:x64-windows";
    return false;
#endif
}

} // namespace editor
