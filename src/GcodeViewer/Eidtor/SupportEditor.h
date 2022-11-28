#pragma once
#include "BaseEditor.h"
#include "RangeSlider.h"
#include "Actor.h"

#include <vtkInteractorStyleRubberBandPick.h>
#include <vtkCallbackCommand.h>
#include <vtkDataSetMapper.h>
#include <vtkCommand.h>

//支撑结构编辑器
class SupportEditor : public QDialog, public BaseEditor
{
	Q_OBJECT

public:
	SupportEditor(QWidget* parent = nullptr);
	~SupportEditor();
	void reject();

public slots:
	//显示支撑结构
	void viewSupportSlot();
	//显示平面切片
	void viewSliceSlot();
	//删除选中的支撑结构
	void deleteSlot();
	//支撑结构重新切片
	void resliceSlot();

private:
	//初始化界面
	void SetupUI();
	//初始化场景
	void SetupScene();

private:
	QLabel* label;										//标签文本
	QVTKOpenGLNativeWidget* vtkwidget;					//显示窗口
	QPushButton* viewSupportButton;						//显示支撑结构按钮
	QPushButton* viewSliceButton;						//显示切片按钮
	QPushButton* deleteButton;							//删除支撑按钮
	QPushButton* resliceButton;							//重新切片按钮

	vtkPolyData* support;								//当前支撑结构
	vtkPolyData* slice;									//当前支撑结构平面切片	
	vtkPolyDataMapper* mapper;							//支撑结构mapper
	vtkActor* actorSupport;								//支撑结构Actor

	vtkRenderer* renderer;								//渲染器
	vtkGenericOpenGLRenderWindow* renderWindow;			//渲染窗口
	vtkRenderWindowInteractor* iren;					//交互器
	vtkInteractorStyleRubberBandPick* pick;				//交互类型
};
