#include "EditorManager.h"


BaseEditor* EditorManager::createEditor(QWidget* parent, EditorType type)
{
	switch (type)
	{
	case layer_editor:
		return new LayerEditor(parent);
		break;
	case path_editor:
		return new PathEditor(parent);
		break;
	case support_editor:
		return new SupportEditor(parent);
		break;
	case gcode_editor:
		return new GcodeEditor(parent);
		break;
	default:break;
	}
}
