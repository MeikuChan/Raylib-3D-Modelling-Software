#include "Keybinds.h"
#include "CameraController.h"
#include "MeshEditor.h"

#include <algorithm>

namespace editor {
namespace {
bool HasSelection(const EditorState& s) {
    return s.selectedObject>=0&&s.selectedObject<static_cast<int>(s.objects.size());
}
void SetStatus(EditorState& s,const char* text) {s.statusMessage=text;s.statusSeconds=3.0f;}
}
void HandleKeybinds(EditorState& s) {
    if(s.activeTextField!=TextField::None) return;
    if(IsKeyPressed(KEY_G)) s.tool=Tool::Move;
    if(IsKeyPressed(KEY_R)) s.tool=Tool::Rotate;
    if(IsKeyPressed(KEY_S)) s.tool=Tool::Scale;
    if(IsKeyPressed(KEY_Q)) s.tool=Tool::Select;
    if(IsKeyPressed(KEY_TAB)) {s.vertexMode=!s.vertexMode;s.loopCutMode=false;s.selectedVertex=-1;}
    if(IsKeyPressed(KEY_K)&&s.vertexMode) {s.loopCutMode=!s.loopCutMode;SetStatus(s,s.loopCutMode?"Loop Cut enabled: click a quad edge.":"Loop Cut disabled.");}
    if(IsKeyPressed(KEY_Z)) {
        s.renderMode=static_cast<RenderMode>((static_cast<int>(s.renderMode)+1)%4);
        const char* names[]={"Wireframe","Solid","Color","Rendered"};
        s.statusMessage=std::string("Viewport mode: ")+names[static_cast<int>(s.renderMode)];
        s.statusSeconds=2.0f;
    }
    if(IsKeyPressed(KEY_F11)) {
        ToggleFullscreen();
        s.fullscreen=IsWindowFullscreen();
    }
    if(IsKeyPressed(KEY_F)) FocusSelection(s.camera,s.cameraDistance,s.objects,s.selectedObject);

    const bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    if(ctrl&&IsKeyPressed(KEY_D)&&HasSelection(s)) {
        Object3D copy=s.objects[s.selectedObject];
        copy.name+=" Copy"; copy.position.x+=1.0f;
        // Share GPU mesh safely until one copy is edited or retextured.
        s.objects.push_back(std::move(copy));
        s.selectedObject=static_cast<int>(s.objects.size())-1;
        s.selectedObjects={s.selectedObject};
        SetStatus(s,"Duplicated object.");
    }
    if(ctrl&&IsKeyPressed(KEY_J)&&s.selectedObjects.size()>1) {
        // Join is also available in the left shelf.
        SetStatus(s,"Use Join Selected on the left shelf.");
    }
    if(IsKeyPressed(KEY_DELETE)||IsKeyPressed(KEY_BACKSPACE)) {
        if(!s.selectedObjects.empty()) {
            std::sort(s.selectedObjects.begin(),s.selectedObjects.end());
            s.selectedObjects.erase(std::unique(s.selectedObjects.begin(),s.selectedObjects.end()),s.selectedObjects.end());
            for(auto it=s.selectedObjects.rbegin();it!=s.selectedObjects.rend();++it)
                if(*it>=0&&*it<static_cast<int>(s.objects.size())) s.objects.erase(s.objects.begin()+*it);
            s.selectedObject=s.objects.empty()?-1:std::min(s.selectedObject,static_cast<int>(s.objects.size())-1);
            s.selectedObjects.clear();
            if(s.selectedObject>=0) s.selectedObjects.push_back(s.selectedObject);
            s.selectedVertex=-1;
            SetStatus(s,"Deleted selected object(s).");
        }
    }
    if(s.statusSeconds>0) s.statusSeconds-=GetFrameTime();
}
const char* GetEditorHelpText() {
    return "LMB select/drag | RMB orbit | MMB pan | Wheel zoom | G/R/S tools | TAB vertex | K loop cut | Z viewport | F focus | F11 fullscreen | Ctrl+D duplicate";
}
} // namespace editor
