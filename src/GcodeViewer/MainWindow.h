#pragma once
#include <QMainWindow>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkRendererCollection.h>
#include "ui_MainWindow.h"
#include <QFileDialog>
#include <QDialog>
#include <QMessageBox>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QVTKOpenGLNativeWidget.h>
#include <RenderWindow.h>

#include "QToolKit.h"
#include <ToolKitManager.h>

#include "Actor.h"
#include "FileReader.h"
#include "Window.h"
#include "Animation.h"
#include "SliceFilter.h"
#include "PathPlanningFilter.h"
#include "SupportStructurePlane.h"
#include "PlaneSlicer.h"
#include "GcodeWriter.h"
#include "PolyDataStorage.h"
#include "Settings.h"
#include <QMainTabWidget.h>
#include <QStatusWidget.h>
#include "LayerEditor.h"

namespace Ui {
	class MainWindow;
}

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	MainWindow(QWidget *parent = Q_NULLPTR);
	~MainWindow();

	/*
	* @brief 更新渲染窗口
	* @param tag:控制标记 (0:vtkPolyData 1:vtkPolyDataCollection 2:vector<vtkPolyData>)
	*/
	void Render(int tag = 0);

signals:
	void sendPolyData(vtkPolyData* polyData);
	void enableSlicer();

public slots:
	//新建项目
	void newProjectSlot();
	//打开文件
	void openFileSlot();
	//打开最近文件
	void currentFileSlot();
	//保存项目
	void saveProjectSlot();
	//撤销
	void undoSlot();
	//重做
	void redoSlot();
	//重新加载模型
	void reloadSlot();
	//旋转模型
	void rotateSlot();
	//平移模型
	void translateSlot();
	//缩放模型
	void scaleSlot();
	//清空平台
	void clearPlatformSlot();
	//正视图
	void frontViewSlot();
	//左视图
	void leftViewSlot();
	//上视图
	void topViewSlot();
	//还原视角
	void resetViewSlot();
	//显示表面
	void displaySurfaceSlot();
	//显示线框
	void displayWireframeSlot();
	//切片功能窗口
	void controlFunctionSlot();
	//运行信息窗口
	void processStateSlot();
	//打印参数设置
	void setParameterSlot();
	//保存打印参数
	void saveParameterSlot();
	//读取打印参数
	void loadParameterSlot();
	//关于五轴打印软件
	void aboutSlot();
	//修改曲面切片
	void editLayerSlot();

private:
	//连接信号和槽
	void ConnectActionAndSlot();
	//初始化显示窗口
	void InitRenderWindow();
	//重新加载模型
	void ReloadMesh();
	//更新显示控件可用（工具类和选项卡）
	void UpdateWidgetEnable();

	void paintEvent(QPaintEvent* event);

private:
	Ui::MainWindow *ui;							//主界面ui
	QVTKOpenGLNativeWidget* qvtkWidget;			//渲染窗口控件
	QTextCodec* coder;

	RenderWindow* renderWindow;					//渲染窗口
	QMainTabWidget* mainTabWidget;				//控制选项卡
	QStatusWidget* statusWidget;				//信息栏
	
	PolyDataStorage* polyDataStorage;			//模型管理器
	Settings* setting;							//参数管理器
	ToolKitManager* toolkitManager;				//工具管理器
};
