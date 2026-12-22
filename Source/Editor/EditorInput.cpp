#include "EditorInput.h"
#include "CameraController.h"
#include "CubeFactory.h"
#include "Gizmo.h"
#include "LoopCut.h"
#include "Math3D.h"
#include "MeshEditor.h"
#include "SceneIO.h"
#include "TextFonts.h"
#include "VertexEditor.h"

#include <algorithm>

namespace editor {
namespace {
bool HasSelection(const EditorState& s) {
    return s.selectedObject>=0&&s.selectedObject<static_cast<int>(s.objects.size());
}
void SetActiveSelection(EditorState& s,int index,bool additive) {
    s.selectedObject=index;
    if(index>=0&&index<static_cast<int>(s.objects.size()))
        s.texturePathInput=s.objects[index].texturePath;
    if(!additive) s.selectedObjects.clear();
    if(index>=0&&std::find(s.selectedObjects.begin(),s.selectedObjects.end(),index)==s.selectedObjects.end())
        s.selectedObjects.push_back(index);
    s.selectedVertex=-1;
}
void SetStatus(EditorState& s,const std::string& message) {
    s.statusMessage=message; s.statusSeconds=5.0f;
}
void SelectNewObject(EditorState& s) {
    s.selectedObject=static_cast<int>(s.objects.size())-1;
    s.selectedObjects={s.selectedObject};
    s.selectedVertex=-1;
    s.texturePathInput.clear();
    s.vertexMode=false; s.loopCutMode=false;
}
void JoinSelected(EditorState& s) {
    if(s.selectedObjects.size()<2||!HasSelection(s)) {SetStatus(s,"Join needs at least two selected meshes.");return;}
    Object3D joined; joined.name=s.objects[s.selectedObject].name+"_Joined";
    joined.color=s.objects[s.selectedObject].color;
    std::vector<int> ids=s.selectedObjects;
    std::sort(ids.begin(),ids.end()); ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
    for(int id:ids) {
        if(id<0||id>=static_cast<int>(s.objects.size())) continue;
        const Object3D& src=s.objects[id];
        const int base=static_cast<int>(joined.vertices.size());
        for(Vector3 v:src.vertices) joined.vertices.push_back(TransformPoint(src,v));
        for(std::size_t i=0;i<src.vertices.size();++i)
            joined.uvs.push_back(i<src.uvs.size()?src.uvs[i]:Vector2{0,0});
        for(const MeshFace& f:src.faces) {
            MeshFace copy;
            for(int ix:f.indices) copy.indices.push_back(base+ix);
            joined.faces.push_back(std::move(copy));
        }
    }
    if(joined.faces.empty()) {SetStatus(s,"Join failed: no polygon data.");return;}
    std::vector<Object3D> remaining;
    remaining.reserve(s.objects.size()-ids.size()+1);
    for(std::size_t i=0;i<s.objects.size();++i)
        if(!std::binary_search(ids.begin(),ids.end(),static_cast<int>(i)))
            remaining.push_back(std::move(s.objects[i]));
    remaining.push_back(std::move(joined));
    s.objects=std::move(remaining);
    SelectNewObject(s);
    SetStatus(s,"Joined selected meshes into one object.");
}
void AddShape(EditorState& s,int button) {
    switch(button) {
        case 0:AddCube(s.objects); SelectNewObject(s); break;
        case 1:AddCylinder(s.objects); SelectNewObject(s); break;
        case 2:AddUVSphere(s.objects); SelectNewObject(s); break;
        case 3:AddGroundPlane(s.objects); SelectNewObject(s); break;
        case 4:AddPointLight(s); break;
    }
}
void HandleLeftButton(EditorState& s,int index) {
    switch(index) {
        case 0:case 1:case 2:case 3:case 4:AddShape(s,index); break;
        case 5:s.tool=Tool::Select; s.activeAxis=-1; break;
        case 6:s.tool=Tool::Move; break;
        case 7:s.tool=Tool::Rotate; break;
        case 8:s.tool=Tool::Scale; break;
        case 9:s.vertexMode=!s.vertexMode; s.loopCutMode=false; s.selectedVertex=-1; break;
        case 10:if(s.vertexMode) s.loopCutMode=!s.loopCutMode; break;
        case 11:JoinSelected(s); break;
    }
}
void UpdateFieldInput(EditorState& s) {
    if(s.activeTextField==TextField::None) return;
    std::string* target=nullptr;
    if(s.activeTextField==TextField::ImportPath) target=&s.importPath;
    if(s.activeTextField==TextField::ExportPath) target=&s.exportPath;
    if(s.activeTextField==TextField::TexturePath) target=&s.texturePathInput;
    if(!target) return;
    if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)) {s.activeTextField=TextField::None;return;}
    if(IsKeyPressed(KEY_ESCAPE)) {s.activeTextField=TextField::None;return;}
    if(IsKeyPressed(KEY_BACKSPACE)&&!target->empty()) target->pop_back();
    int code=GetCharPressed();
    while(code>0) {
        if(code>=32&&code<127&&target->size()<240) target->push_back(static_cast<char>(code));
        code=GetCharPressed();
    }
}
void UpdateColorSlider(EditorState& s) {
    if(!HasSelection(s)||!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
    const Vector2 m=GetMousePosition();
    Object3D& o=s.objects[s.selectedObject];
    unsigned char* channels[3]={&o.color.r,&o.color.g,&o.color.b};
    for(int i=0;i<3;++i) {
        const Rectangle r=s.layout.colorSliders[i];
        if(CheckCollisionPointRec(m,r)) {
            const float t=std::max(0.0f,std::min(1.0f,(m.x-r.x)/r.width));
            *channels[i]=static_cast<unsigned char>(t*255.0f);
        }
    }
}
bool HandleRightPanel(EditorState& s,Vector2 mouse) {
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if(CheckCollisionPointRec(mouse,s.layout.texturePathField)) {s.activeTextField=TextField::TexturePath;return true;}
        if(CheckCollisionPointRec(mouse,s.layout.importPathField)) {s.activeTextField=TextField::ImportPath;return true;}
        if(CheckCollisionPointRec(mouse,s.layout.exportPathField)) {s.activeTextField=TextField::ExportPath;return true;}
        if(CheckCollisionPointRec(mouse,s.layout.textureLoadButton)) {
            s.activeTextField=TextField::None;
            if(HasSelection(s)) {
                Object3D& o=s.objects[s.selectedObject];
                if(!s.texturePathInput.empty()&&FileExists(s.texturePathInput.c_str())) {
                    o.texturePath=s.texturePathInput; InvalidateObjectMesh(o);
                    SetStatus(s,"Texture assigned: "+s.texturePathInput);
                } else SetStatus(s,"Texture path not found. Enter a valid image path.");
            }
            return true;
        }
        if(CheckCollisionPointRec(mouse,s.layout.importButton)) {
            s.activeTextField=TextField::None;
            std::string msg;
            const std::size_t before=s.objects.size();
            if(ImportSceneAsset(s.importPath,s.objects,msg)&&s.objects.size()>before) {
                s.selectedObject=static_cast<int>(s.objects.size())-1;
                s.selectedObjects={s.selectedObject}; s.selectedVertex=-1; s.vertexMode=false;
                s.texturePathInput=s.objects[s.selectedObject].texturePath;
            }
            SetStatus(s,msg); return true;
        }
        if(CheckCollisionPointRec(mouse,s.layout.exportButton)) {
            s.activeTextField=TextField::None;
            std::string msg;
            ExportSceneFBX(s.exportPath,s.objects,msg);
            SetStatus(s,msg); return true;
        }
    }
    UpdateColorSlider(s);
    return false;
}
void HandleAxisButtons(EditorState& s,Vector2 mouse) {
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    for(int i=0;i<6;++i) {
        if(CheckCollisionPointRec(mouse,s.layout.axisButtons[i])) {
            SetAxisView(s,i); return;
        }
    }
}
void HandleViewportClick(EditorState& s,Vector2 mouse) {
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    bool started=false;
    const bool shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(HasSelection(s)) {
        Object3D& object=s.objects[s.selectedObject];
        if(s.vertexMode) {
            if(s.loopCutMode) {
                std::string message;
                if(PerformLoopCutAtCursor(object,s.camera,mouse,message)) s.selectedVertex=-1;
                SetStatus(s,message);
                return;
            }
            const int vertex=HitVertex(object,s.camera,mouse);
            if(vertex>=0) {
                s.selectedVertex=vertex;
                started=BeginVertexDrag(s.drag,object,vertex,s.camera);
            }
        } else if(s.tool!=Tool::Select) {
            const int axis=HitAxisGizmo(object,s.camera,s.tool,mouse);
            if(axis>=0) {
                s.activeAxis=axis;
                BeginAxisDrag(s.drag,object,s.tool,axis,s.camera);
                started=s.drag.kind!=DragKind::None;
            } else s.activeAxis=-1;
        }
    }
    if(!started) {
        const int hit=PickObject(s.objects,MouseRay(s.camera));
        if(hit>=0) SetActiveSelection(s,hit,shift);
        else if(!shift) {s.selectedObject=-1;s.selectedObjects.clear();s.selectedVertex=-1;}
    }
}
void UpdateDrag(EditorState& s) {
    if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)||s.drag.kind==DragKind::None||!HasSelection(s)) return;
    Object3D& o=s.objects[s.selectedObject];
    if(s.drag.kind==DragKind::Vertex) UpdateVertexDrag(s.drag,o,s.camera);
    else UpdateAxisDrag(s.drag,o,s.camera);
}
}

bool IsOverEditorPanels(const EditorState& s,Vector2 mouse) {
    return CheckCollisionPointRec(mouse,s.layout.topBar)||
           CheckCollisionPointRec(mouse,s.layout.leftPanel)||
           CheckCollisionPointRec(mouse,s.layout.rightPanel)||
           CheckCollisionPointRec(mouse,s.layout.bottomBar);
}

void UpdateEditorInput(EditorState& s) {
    BuildEditorUILayout(s);
    const Vector2 mouse=GetMousePosition();
    UpdateFieldInput(s);
    UpdateColorSlider(s);

    bool panelHandled=false;
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for(int i=0;i<12;++i) {
            Rectangle r=s.layout.leftButtons[i];
            if(r.width>0&&CheckCollisionPointRec(mouse,r)) {s.activeTextField=TextField::None;HandleLeftButton(s,i);panelHandled=true;break;}
        }
        if(!panelHandled&&CheckCollisionPointRec(mouse,s.layout.rightPanel))
            panelHandled=HandleRightPanel(s,mouse);
        if(!panelHandled) {
            for(int i=0;i<6;++i) if(CheckCollisionPointRec(mouse,s.layout.axisButtons[i])) {
                SetAxisView(s,i); panelHandled=true; break;
            }
        }
        if(panelHandled) s.activeTextField=(s.activeTextField==TextField::None?s.activeTextField:s.activeTextField);
    }
    if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(mouse,s.layout.rightPanel))
        panelHandled=true;

    if(!panelHandled&&!IsOverEditorPanels(s,mouse)) HandleViewportClick(s,mouse);
    UpdateDrag(s);
    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) s.drag={};

    s.hoveredAxis=-1;
    if(!IsOverEditorPanels(s,mouse)&&HasSelection(s)&&!s.vertexMode&&s.tool!=Tool::Select)
        s.hoveredAxis=HitAxisGizmo(s.objects[s.selectedObject],s.camera,s.tool,mouse);

    const bool cameraAllowed=!IsOverEditorPanels(s,mouse)&&s.drag.kind==DragKind::None&&
                             !IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    UpdateCamera(s.camera,s.yaw,s.pitch,s.cameraDistance,s.previousMouse,cameraAllowed);
    if(!cameraAllowed) s.previousMouse=mouse;
}

} // namespace editor
