#pragma once
#include "BaseEditor.h"
#include "RangeSlider.h"
#include "Actor.h"

#include <vtkInteractorStyleRubberBandPick.h>
#include <vtkCallbackCommand.h>
#include <vtkDataSetMapper.h>
#include <vtkSphereSource.h>
#include <vtkPointPicker.h>
#include <vtkCommand.h>
#include <set>

class PathEditor : public QDialog, public BaseEditor
{
	Q_OBJECT

public:
	PathEditor(QWidget* parent = nullptr);
	~PathEditor();
	void reject();

public slots:
	//层号更改后重新渲染
	void layerChangedSlot(int value);
	//单层显示
	void singleLayerSlot(int value);
	//确认修改并将结果存入显示数据缓存中
	void Complete();
	//删除顶点(删除后连接相邻顶点)
	void deleteSlot();
	//仅删除顶点
	void deleteOnlySlot();
	//加入路径点
	void insertSlot();

protected:
	//定义回调函数——选中顶点，然后高亮
	class vtkHightLightCallback : public vtkCommand
	{
	public:
		static vtkHightLightCallback* New() { return new vtkHightLightCallback; }
		virtual void Execute(vtkObject* caller, unsigned long, void*);
		void SetCurrentPath(vtkPolyData *p);
		void SetRenderer(vtkRenderer* input);
		vtkIdType GetSelectedPointId();
	private:
		vtkSmartPointer<vtkPolyData> cur;				//当前路径
		vtkRenderer* r;									//渲染器指针
		vtkSmartPointer<vtkDataSetMapper> mapper;		//框选对象mapper
		vtkSmartPointer<vtkActor> actor;				//框选对象actor
		vtkIdType pointId = -1;							//框选的顶点ID
	};

private:
	//初始化界面
	void SetupUI();
	//初始化场景
	void SetupScene();
	//刷新打印路径点信息数据
	void ReflashPrintPaths(vtkIdType pid);

private:
	QLabel* label;									//信息标签
	QVTKOpenGLNativeWidget* vtkwidget;				//显示窗口
	RangeSlider* rangeSlider;						//层号双滑块
	QLabel* layerLabel;								//层号标签
	QSpinBox* lowwerBox;							//低层层号
	QSpinBox* upperBox;								//高层层号
	QSpinBox* singleLayerBox;						//指定层层号
	QPushButton* deleteButton;						//删除指定的顶点
	QPushButton* deleteOnlyButton;					//仅删除顶点
	QPushButton* insertButton;						//增加顶点路径

	vector<vtkPolyData*> paths;						//路径集合
	vtkActorCollection* actors;						//各层路径Actor
	vtkIdType curId = 0;							//当前层号
	vtkPolyData* curPath;							//当前路径

	vtkRenderer* renderer;							//渲染器
	vtkGenericOpenGLRenderWindow* renderWindow;		//渲染窗口
	vtkRenderWindowInteractor* iren;				//交互器
	vtkInteractorStyleRubberBandPick* pick;			//交互类型
	vtkPointPicker* picker;							//区域拾取器
	vtkSmartPointer<vtkHightLightCallback> callback;//回调函数

	set<vtkIdType> deletedPointIds;					//已删除的顶点id集合

};