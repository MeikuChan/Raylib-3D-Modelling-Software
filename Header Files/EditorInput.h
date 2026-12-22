#pragma once
#include "EditorTypes.h"

namespace editor {
void UpdateEditorInput(EditorState& state);
bool IsOverEditorPanels(const EditorState& state, Vector2 mouse);
}
