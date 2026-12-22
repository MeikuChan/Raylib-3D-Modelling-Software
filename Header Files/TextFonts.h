#pragma once
#include "EditorTypes.h"

namespace editor {
extern Font arialfont;

void InitializeTextFonts();
void ShutdownTextFonts();
void DrawEditorText(const char* text, float x, float y, float size, Color color);
int MeasureEditorText(const char* text, float size);
void BuildEditorUILayout(EditorState& state);
void DrawEditorUI(EditorState& state);
}
