#pragma once
#include "BaseEditor.h"
#include "RangeSlider.h"
#include "Actor.h"

#include <vtkPolyData.h>
#include <vtkPolyDataCollection.h>
#include <vtkActor.h>
#include <vtkActorCollection.h>

//创建切片编辑对话框
class LayerEditor : public QDialog, public BaseEditor
{
	Q_OBJECT

public:
	LayerEditor(QWidget* parent = nullptr);
	~LayerEditor();

public slots:
	//层号更改后重新渲染
	void layerChangedSlot(int value);
	//单层显示
	void singleLayerSlot(int value);

protected:
	void SetupUI();
	void SetupScene();

private:
	QLabel* label;
	QVTKOpenGLNativeWidget* vtkwidget;
	RangeSlider* rangeSlider;
	QLabel* layerLabel;
	QSpinBox* lowwerBox;
	QSpinBox* upperBox;
	QSpinBox* singleLayerBox;

	vtkPolyDataCollection* layers;
	vtkActorCollection* actors;

	vtkRenderer* renderer;
	vtkGenericOpenGLRenderWindow* renderWindow;
	vtkRenderWindowInteractor* iren;
	vtkInteractorStyleTrackball* ball;
};