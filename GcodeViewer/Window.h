#pragma once
#include "Utility.h"
#include "Actor.h"
#include "PrintPlatform.h"
#include <vtkCamera.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkAutoInit.h>
#include <vtkActorCollection.h>
#include <vtkActor2D.h>
#include <vtkAxesActor.h>
#include <vtkCubeAxesActor.h>
#include <vtkPolyDataCollection.h>
#include <vtkSphereSource.h>
VTK_MODULE_INIT(vtkRenderingOpenGL2)
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingFreeType);

class Window
{
public:
	Window();
	~Window();
	//添加渲染Actor
	void AddActor(vtkActor* actor);
	void AddActor(vtkActor2D* actor);
	void AddActor(vtkActorCollection* collection);
	void AddActor(vtkAxesActor* axes);
	void AddActor(vtkCubeAxesActor* axes);
	//输入单层路径集，显示路径
	void AddPathsDisplay(vtkPolyDataCollection* paths);
	//为窗口增加一个渲染器
	void AddRenderer(vtkActor* actor);
	//渲染窗口设置就绪(用于QT中)
	void Ready();
	//开始渲染(必须执行)
	void Start();

	//设置背景颜色，参数取值区间[0,1]
	void SetBackgroundColor(double x, double y, double z);
	void SetBackgroundColor(double c[3]);

	//获取渲染器对象
	vtkRenderer* GetRenderer();
	//获取渲染窗口对象
	vtkRenderWindow* GetRenderWindow();
	//为窗口添加坐标系(默认关闭)
	void DisplayCoordinateSystem(bool flag);
	//为窗口添加坐标原点球体标记(默认关闭)
	void DisplayCoordinateOrigin(bool flag);
	//为窗口添加打印平台(默认开启)
	void DisplayPrintPlatform(bool flag = true, int w = 150, int h = 150);

protected:
	//为窗口添加坐标系(默认关闭)
	void AddCoordinateSystem();
	//为窗口添加坐标原点球体标记(默认关闭)
	void AddCoordinateOrigin();
	//为窗口添加打印平台(默认开启)
	void AddPrintPlatform(int w = 150, int h = 150);

private:
	vtkCamera* camera;
	vtkRenderer* renderer;
	vtkRenderWindow* window;
	vtkRenderWindowInteractor* rwi;
	vtkInteractorStyleTrackballCamera* ball;


	int width;
	int height;

};

