#include "TextFonts.h"
#include "SceneIO.h"
#include "Keybinds.h"
#include <algorithm>
#include <cmath>

namespace editor {
Font arialfont{};
namespace {
bool gFontOwned=false;
constexpr float LEFT_WIDTH=158.0f;
constexpr float RIGHT_WIDTH=304.0f;
constexpr float TOP_HEIGHT=54.0f;
constexpr float BOTTOM_HEIGHT=28.0f;

const char* LEFT_LABELS[12]={
    "Add Cube","Add Cylinder","Add UV Sphere","Add Plane","Add Point Light",
    "Select","Move","Rotate","Scale","Vertex Editor","Loop Cut","Join Selected"
};
Color ButtonFill(bool active) { return active?Color{54,91,138,255}:Color{39,46,58,245}; }
void Button(Rectangle r,const char* label,bool active,bool disabled=false) {
    Color fill=disabled?Color{29,33,41,220}:ButtonFill(active);
    Color edge=active?Color{96,160,235,255}:Color{76,87,105,255};
    DrawRectangleRec(r,fill);
    DrawRectangleLinesEx(r,1.0f,edge);
    const float fs=15.0f;
    const Vector2 text=MeasureTextEx(arialfont,label,fs,1.0f);
    DrawTextEx(arialfont,label,{r.x+(r.width-text.x)*0.5f,r.y+(r.height-text.y)*0.5f},
               fs,1.0f,disabled?Color{110,118,130,255}:RAYWHITE);
}
void Label(const char* text,float x,float y,float size=13.0f,Color c=Color{183,193,207,255}) {
    DrawTextEx(arialfont,text,{x,y},size,1.0f,c);
}
void Field(Rectangle r,const std::string& text,bool active) {
    DrawRectangleRec(r,active?Color{31,43,58,255}:Color{25,30,39,255});
    DrawRectangleLinesEx(r,1.0f,active?SKYBLUE:Color{77,88,105,255});
    std::string shown=text;
    if(shown.size()>34) shown="..."+shown.substr(shown.size()-31);
    DrawTextEx(arialfont,shown.c_str(),{r.x+7,r.y+7},13.0f,1.0f,RAYWHITE);
    if(active&&static_cast<int>(GetTime()*2.0)%2==0) {
        const Vector2 t=MeasureTextEx(arialfont,shown.c_str(),13.0f,1.0f);
        DrawLine(static_cast<int>(r.x+10+t.x),static_cast<int>(r.y+5),
                 static_cast<int>(r.x+10+t.x),static_cast<int>(r.y+r.height-5),SKYBLUE);
    }
}
void Slider(Rectangle r,const char* label,float value,Color accent) {
    Label(label,r.x,r.y-17,12.0f);
    DrawRectangleRec(r,Color{30,35,44,255});
    Rectangle fill=r; fill.width*=std::max(0.0f,std::min(1.0f,value/255.0f));
    DrawRectangleRec(fill,accent);
    DrawRectangleLinesEx(r,1.0f,Color{80,91,108,255});
    char number[16]; std::snprintf(number,sizeof(number),"%d",static_cast<int>(value));
    Label(number,r.x+r.width-30,r.y-17,12.0f,RAYWHITE);
}
}

void InitializeTextFonts() {
    if(IsFontValid(arialfont)) return;
    const char* candidates[]={"C:/Windows/Fonts/arial.ttf","C:/WINNT/Fonts/arial.ttf"};
    for(const char* path:candidates) {
        if(FileExists(path)) {
            Font loaded=LoadFontEx(path,20,nullptr,0);
            if(IsFontValid(loaded)) { arialfont=loaded; gFontOwned=true; return; }
        }
    }
    arialfont=GetFontDefault();
    gFontOwned=false;
}
void ShutdownTextFonts() {
    if(gFontOwned&&IsFontValid(arialfont)) UnloadFont(arialfont);
    arialfont={}; gFontOwned=false;
}
void DrawEditorText(const char* text,float x,float y,float size,Color color) {
    if(!text) return;
    if(!IsFontValid(arialfont)) InitializeTextFonts();
    DrawTextEx(arialfont,text,{x,y},size,1.0f,color);
}
int MeasureEditorText(const char* text,float size) {
    if(!text) return 0;
    if(!IsFontValid(arialfont)) InitializeTextFonts();
    return static_cast<int>(std::ceil(MeasureTextEx(arialfont,text,size,1.0f).x));
}

void BuildEditorUILayout(EditorState& state) {
    const float w=static_cast<float>(GetScreenWidth()),h=static_cast<float>(GetScreenHeight());
    state.layout.topBar={0,0,w,TOP_HEIGHT};
    state.layout.leftPanel={0,TOP_HEIGHT,LEFT_WIDTH,h-TOP_HEIGHT-BOTTOM_HEIGHT};
    state.layout.rightPanel={w-RIGHT_WIDTH,TOP_HEIGHT,RIGHT_WIDTH,h-TOP_HEIGHT-BOTTOM_HEIGHT};
    state.layout.bottomBar={0,h-BOTTOM_HEIGHT,w,BOTTOM_HEIGHT};

    for(std::size_t i=0;i<state.layout.leftButtons.size();++i) state.layout.leftButtons[i]={};
    float y=TOP_HEIGHT+14.0f;
    for(int i=0;i<12;++i) {
        if(i==10&&!state.vertexMode) continue; // Loop Cut is only present in Vertex Editor.
        state.layout.leftButtons[i]={10.0f,y,LEFT_WIDTH-20.0f,30.0f};
        y+=36.0f;
    }

    const float axisW=36.0f,axisGap=4.0f;
    const float axisStart=w-RIGHT_WIDTH-6.0f*(axisW+axisGap)-12.0f;
    for(int i=0;i<6;++i)
        state.layout.axisButtons[i]={axisStart+i*(axisW+axisGap),10.0f,axisW,32.0f};

    const float px=w-RIGHT_WIDTH+14.0f,pw=RIGHT_WIDTH-28.0f;
    state.layout.colorSliders[0]={px,TOP_HEIGHT+114.0f,pw,12.0f};
    state.layout.colorSliders[1]={px,TOP_HEIGHT+151.0f,pw,12.0f};
    state.layout.colorSliders[2]={px,TOP_HEIGHT+188.0f,pw,12.0f};
    state.layout.texturePathField={px,TOP_HEIGHT+238.0f,pw,30.0f};
    state.layout.textureLoadButton={px,TOP_HEIGHT+274.0f,pw,29.0f};
    state.layout.importPathField={px,TOP_HEIGHT+341.0f,pw,30.0f};
    state.layout.importButton={px,TOP_HEIGHT+377.0f,pw,29.0f};
    state.layout.exportPathField={px,TOP_HEIGHT+444.0f,pw,30.0f};
    state.layout.exportButton={px,TOP_HEIGHT+480.0f,pw,29.0f};
}

void DrawEditorUI(EditorState& state) {
    BuildEditorUILayout(state);
    const float w=static_cast<float>(GetScreenWidth()),h=static_cast<float>(GetScreenHeight());
    DrawRectangleRec(state.layout.topBar,Color{19,23,31,248});
    Label("RAYFINS  /  STUDIO",14,17,17,RAYWHITE);
    Label("OpenGL  |  Maps  |  Lighting  |  Creation",205,19,13,Color{139,154,174,255});

    const char* modes[]={"WIREFRAME","SOLID","COLOR","RENDERED"};
    const int mode=static_cast<int>(state.renderMode);
    const std::string modeText=std::string("Z  VIEW: ")+modes[std::max(0,std::min(3,mode))];
    Label(modeText.c_str(),w-RIGHT_WIDTH-440,21,13,Color{130,195,255,255});
    const char* axes[]={"+X","-X","+Y","-Y","+Z","-Z"};
    for(int i=0;i<6;++i) Button(state.layout.axisButtons[i],axes[i],false);

    DrawRectangleRec(state.layout.leftPanel,Color{27,32,42,248});
    Label("CREATE",12,TOP_HEIGHT+2,11,Color{117,145,177,255});
    for(int i=0;i<12;++i) {
        Rectangle r=state.layout.leftButtons[i];
        if(r.width<=0) continue;
        bool active=(i==5&&state.tool==Tool::Select)||(i==6&&state.tool==Tool::Move)||
                    (i==7&&state.tool==Tool::Rotate)||(i==8&&state.tool==Tool::Scale)||
                    (i==9&&state.vertexMode)||(i==10&&state.loopCutMode);
        bool disabled=(i==10&&!state.vertexMode)||(i==11&&state.selectedObjects.size()<2);
        Button(r,LEFT_LABELS[i],active,disabled);
    }
    Label(state.vertexMode?"VERTEX EDITOR":"OBJECT MODE",12,h-BOTTOM_HEIGHT-39,11,SKYBLUE);

    DrawRectangleRec(state.layout.rightPanel,Color{27,32,42,250});
    const float rx=state.layout.rightPanel.x+14.0f;
    Label("PROPERTIES",rx,TOP_HEIGHT+13,15,RAYWHITE);
    Label("ACTIVE OBJECT",rx,TOP_HEIGHT+44,10,Color{119,145,177,255});
    const bool valid=state.selectedObject>=0&&state.selectedObject<static_cast<int>(state.objects.size());
    if(valid) {
        const Object3D& obj=state.objects[state.selectedObject];
        Label(obj.name.c_str(),rx,TOP_HEIGHT+61,15,RAYWHITE);
        Label("BASE COLOR  (RGB)",rx,TOP_HEIGHT+91,10,Color{119,145,177,255});
        Slider(state.layout.colorSliders[0],"R",obj.color.r,Color{195,78,78,255});
        Slider(state.layout.colorSliders[1],"G",obj.color.g,Color{78,170,105,255});
        Slider(state.layout.colorSliders[2],"B",obj.color.b,Color{75,120,210,255});
    } else {
        Label("No mesh selected",rx,TOP_HEIGHT+62,13,Color{155,164,178,255});
        Label("Select an object to edit its material.",rx,TOP_HEIGHT+94,11,Color{125,136,153,255});
    }

    Label("TEXTURE IMAGE PATH",rx,TOP_HEIGHT+219,10,Color{119,145,177,255});
    Field(state.layout.texturePathField,state.texturePathInput,
          state.activeTextField==TextField::TexturePath);
    Button(state.layout.textureLoadButton,"Load / Apply Texture",false,!valid);

    Label("IMPORT ASSET  (OBJ / FBX)",rx,TOP_HEIGHT+321,10,Color{119,145,177,255});
    Field(state.layout.importPathField,state.importPath,
          state.activeTextField==TextField::ImportPath);
    Button(state.layout.importButton,IsAssimpAvailable()?"Import OBJ / FBX":"Import OBJ  (FBX: Assimp)",
           false,false);

    Label("EXPORT MAP  (FBX)",rx,TOP_HEIGHT+424,10,Color{119,145,177,255});
    Field(state.layout.exportPathField,state.exportPath,
          state.activeTextField==TextField::ExportPath);
    Button(state.layout.exportButton,"Export Scene to FBX",false,false);

    if(!state.lights.empty()) {
        char lights[64]; std::snprintf(lights,sizeof(lights),"POINT LIGHTS: %zu",state.lights.size());
        Label(lights,rx,TOP_HEIGHT+524,11,Color{255,220,145,255});
    }
    Label("FBX files contain mesh/material data only.",rx,TOP_HEIGHT+550,10,Color{125,136,153,255});
    Label("Raylib is never embedded in the export.",rx,TOP_HEIGHT+565,10,Color{125,136,153,255});

    DrawRectangleRec(state.layout.bottomBar,Color{18,22,29,245});
    DrawEditorText(GetEditorHelpText(),10.0f,h-BOTTOM_HEIGHT+7.0f,11.0f,Color{177,188,204,255});
    if(state.statusSeconds>0.0f)
        DrawEditorText(state.statusMessage.c_str(),w-RIGHT_WIDTH-310,h-BOTTOM_HEIGHT+6,12,Color{145,205,255,255});
    if(valid) {
        const Object3D& o=state.objects[state.selectedObject];
        char info[240];
        std::snprintf(info,sizeof(info),"Objects: %zu | Selected: %s | Verts: %zu | Faces: %zu",
                      state.objects.size(),o.name.c_str(),o.vertices.size(),o.faces.size());
        Label(info,LEFT_WIDTH+12,h-BOTTOM_HEIGHT-18,11,Color{145,158,178,255});

        char fpsLabel[24];
        std::snprintf(fpsLabel, sizeof(fpsLabel), "FPS: %d", GetFPS());

        Label(fpsLabel, state.layout.rightPanel.x + 210.0f,
            TOP_HEIGHT + 16.0f, 11.0f,
            Color{ 135, 205, 155, 255 });
    }
}
} // namespace editor
