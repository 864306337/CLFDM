#pragma once
#include <QWidget>
#include "LayerEditor.h"
#include "PathEditor.h"
#include "SupportEditor.h"
#include "GcodeEditor.h"

enum EditorType {layer_editor, path_editor, support_editor, gcode_editor};

class EditorManager
{
public:
	static EditorManager* Getinstance()
	{
		static EditorManager instance;
		return &instance;
	}

private:
	EditorManager() {};
	~EditorManager() {};

public:
	BaseEditor* createEditor(QWidget* parent, EditorType type);
};