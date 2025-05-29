#pragma once
#include "BaseEditor.h"
#include "RangeSlider.h"
#include "Actor.h"

#include <vtkPolyData.h>
#include <vtkPolyDataCollection.h>
#include <vtkActor.h>
#include <vtkActorCollection.h>
#include <vtkInteractorStyleRubberBandPick.h>
#include <vtkAreaPicker.h>
#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkExtractPolyDataGeometry.h>
#include <vtkPlanes.h>
#include <vtkDataSetMapper.h>
#include <vtkIdFilter.h>
#include <vtkIdTypeArray.h>
#include <vtkFillHolesFilter.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkAppendPolyData.h>

//创建切片编辑对话框
class LayerEditor : public QDialog, public BaseEditor
{
	Q_OBJECT

public:
	LayerEditor(QWidget* parent = nullptr);
	~LayerEditor();

	void reject();

public slots:
	//层号更改后重新渲染
	void layerChangedSlot(int value);
	//单层显示
	void singleLayerSlot(int value);
	//删除面片
	void deleteSlot();
	//填孔
	void fillHoleSlot();
	//平滑
	void smoothSlot();
	//移除层片
	void removeSlot();
	//确认修改并将结果存入显示数据缓存中
	void Complete();
	//验证切片问题
	bool Verify();
protected:
	//定义回调函数——区域选择然后高亮
	class vtkHightLightCallback : public vtkCommand
	{
	public:
		static vtkHightLightCallback* New(){return new vtkHightLightCallback;}
		virtual void Execute(vtkObject* caller, unsigned long, void*);
		void SetCurrentLayer(vtkPolyData* l);
		void SetRenderer(vtkRenderer* input);
		vtkIdTypeArray* GetSelectedIds();
	private:
		vtkSmartPointer<vtkPolyData> cur;			//当前层polyData
		vtkRenderer* r;								//渲染器指针
		vtkSmartPointer<vtkDataSetMapper> mapper;	//框选对象mapper
		vtkSmartPointer<vtkActor> actor;			//框选对象actor
		vtkSmartPointer<vtkIdTypeArray> ids;		//框选的cell合集
	};

protected:
	//初始化界面
	void SetupUI();
	//初始化场景
	void SetupScene();	
	

private:
	QLabel* label;									//信息标签
	QVTKOpenGLNativeWidget* vtkwidget;				//vtk窗口
	RangeSlider* rangeSlider;						//双滑块控件
	QLabel* layerLabel;								//层号标签
	QSpinBox* lowwerBox;							//低层层号
	QSpinBox* upperBox;								//顶层层号
	QSpinBox* singleLayerBox;						//单层层号
	QPushButton* deleteButton;						//删除框选面片按钮
	QPushButton* fillHoleButton;					//填孔按钮
	QPushButton* smoothButton;						//平滑按钮
	QPushButton* removeButton;						//移除层片按钮

	vtkPolyDataCollection* layers;					//各层切片PolyData
	vtkActorCollection* actors;						//各层切片Actor
	vtkIdType curId = 0;							//当前编辑层号
	vtkPolyData* curLayer;							//当前编辑层片

	vtkRenderer* renderer;							//渲染器
	vtkGenericOpenGLRenderWindow* renderWindow;		//渲染窗口
	vtkRenderWindowInteractor* iren;				//交互器
	vtkInteractorStyleRubberBandPick* pick;			//交互类型
	vtkAreaPicker* picker;							//区域拾取器
	vtkSmartPointer<vtkHightLightCallback> callback;//回调函数
};