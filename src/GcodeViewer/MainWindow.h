#pragma once
#include <QTimer>
#include <QDialog>
#include <QMdiArea>
#include <QSettings>
#include <QMessageBox>
#include <QFileDialog>
#include <QMainWindow>
#include <QMdiSubWindow>
#include <QSharedPointer>
#include <RenderWindow.h>
#include <QStatusWidget.h>
#include <ToolKitManager.h>
#include <QMainTabWidget.h>
#include <vtkRendererCollection.h>
#include <QVTKOpenGLNativeWidget.h>

#include "QToolKit.h"

namespace Ui {
	class MainWindow;
}

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	MainWindow(QWidget *parent = Q_NULLPTR);
	~MainWindow();

	Ui::MainWindow *ui;			//主界面ui

	/*
	* @brief 定时器对象，可以外部直接控制定时器开关
	*/
	QTimer* oneSecTimer;

	/*
	@brief 信息栏输出
	*/
	/*void LOG(string s);*/

	/*
	* @brief 更新渲染窗口
	* @param tag:控制标记 (0:vtkPolyData 1:vtkPolyDataCollection 2:vector<vtkPolyData>)
	*/
	void Render(int tag = 0);
	//获取进度条数值
	int GetProgress();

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
	//另存为
	void saveAsSlot();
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
	//曲面切片编辑器
	void editLayerSlot();
	//打印路径编辑器
	void editPathSlot();
	//支撑结构编辑器
	void editSupportSlot();
	//打开Gcode文件
	void openGcodeSlot();
	//更新状态栏信息
	void updateLogSlot(QString text);
	//更新进度条信息
	void updateProgressBarSlot(double val);

	void updateUI();
private:
	//连接信号和槽
	void ConnectActionAndSlot();
	//初始化显示窗口
	void InitRenderWindow();
	//重新加载模型
	void ReloadMesh();
	//保存文件
	void SaveFile(QString filename);
	//更新显示控件可用（工具类和选项卡）
	void UpdateWidgetEnable();
	//加载文件
	void loadFile(QString filename);
	//设置当前文件记录
	void setCurrentFile(const QString &filename);
	//更新最近文件操作
	void updateRecentFileActions();
	//绘图事件
	void paintEvent(QPaintEvent* event);

private:
	QVTKOpenGLNativeWidget* qvtkWidget;			//渲染窗口控件
	QTextCodec* coder;

	RenderWindow* renderWindow;					//渲染窗口
	QMainTabWidget* mainTabWidget;				//控制选项卡
	QStatusWidget* statusWidget;				//信息栏
	
	PolyDataStorage* polyDataStorage;			//模型管理器
	Settings* setting;							//参数管理器
	ToolKitManager* toolkitManager;				//工具管理器

	QSettings* qsettings;
	QString curFile;							//当前文件路径
	enum { maxRecentFiles = 5 };				//最大最近文件数量
	QAction* recentFileActions[maxRecentFiles]; //最近文件操作
	QMenu* recentFileMenu;						//最近文件菜单
};
