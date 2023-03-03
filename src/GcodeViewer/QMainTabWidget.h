#pragma once
#include <QWidget>
#include "ui_QMainTabWidget.h"
#include <FunctionManager.h>

#include <QFrame>
#include <QControlFunction.h>
#include "Settings.h"



class MainWindow;

constexpr int SLICER_TAB = 1;
constexpr int PLANNER_TAB = 2;
constexpr int SUPPORT_TAB = 3;
constexpr int GCODE_TAB = 4;

QT_BEGIN_NAMESPACE
namespace Ui { class QMainTabWidgetClass; };
QT_END_NAMESPACE

class QMainTabWidget : public QWidget
{
	Q_OBJECT

public:
	QMainTabWidget(QWidget *parent = nullptr);
	~QMainTabWidget();
	//初始化选项卡UI
	void SetupUI();
	//调用各功能页中的初始化函数
	void Reset();
signals:


public slots:
	//使得曲面切片页面可用
	void enableCurveSlicerSlot();
	//使得路径规划页面可用
	void enablePlannerSlot();
	//使得支持结构页面可用
	void enableSupportSlot();
	//使得生成Gcode页面可用
	void enableGcodeSlot();
	//接受通知更新参数

private:
	//更新功能卡状态
	void UpdataTabState();
	//重写绘图事件
	void paintEvent(QPaintEvent* event);
	//增加功能卡(一个选项卡只能增加一次)
	void AddFunctionTab(QWidget* tab, string func);
	//增加整个控件(一个选项卡只能增加一次)
	void AddTabWidget(QWidget* tab, QWidget* widget);


public:
	Ui::QMainTabWidgetClass *ui;

	Settings* setting;					//设置管理器
	MainWindow* mw;						//主窗口引用

	vector<QControlFunction*> functions;//功能窗口容器
	
};
