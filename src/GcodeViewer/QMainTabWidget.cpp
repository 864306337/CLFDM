#include "QMainTabWidget.h"
#include "MainWindow.h"
#include "QParamSettingWidget.h"

QMainTabWidget::QMainTabWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QMainTabWidgetClass())
{
	//数据初始化
	ui->setupUi(this);
	setting = Settings::GetInstance();

	//获取mainWindow引用
	mw = qobject_cast<MainWindow*>(window());
	//设置UI界面
	SetupUI();
}

QMainTabWidget::~QMainTabWidget()
{
	delete ui;
}

void QMainTabWidget::SetupUI()
{
	//打印参数功能卡
	auto paramWidget = new QParamSettingWidget();
	AddTabWidget(ui->paramTab, paramWidget);
	//创建曲面切片功能卡
	AddFunctionTab(ui->slicerTab, "SliceFunction");
	//创建路径规划功能卡
	AddFunctionTab(ui->plannerTab, "PathFunction");
	//创建支撑结构功能卡
	AddFunctionTab(ui->supportTab, "SupportFunction");
	//创建生成Gcode功能卡
	AddFunctionTab(ui->gcodeTab, "GcodeFunction");
	
}

void QMainTabWidget::Reset()
{
	for (auto iter = functions.begin(); iter != functions.end(); iter++)
	{
		(*iter)->InitButtonStatus();
	}
}

void QMainTabWidget::enableCurveSlicerSlot()
{
	ui->QFunctionTab->setTabEnabled(SLICER_TAB, true);
}

void QMainTabWidget::enablePlannerSlot()
{
	ui->QFunctionTab->setTabEnabled(PLANNER_TAB, true);
}

void QMainTabWidget::enableSupportSlot()
{
	ui->QFunctionTab->setTabEnabled(SUPPORT_TAB, true);
}

void QMainTabWidget::enableGcodeSlot()
{
	ui->QFunctionTab->setTabEnabled(GCODE_TAB, true);
}

void QMainTabWidget::UpdataTabState()
{
	ui->QFunctionTab->setTabEnabled(SLICER_TAB, setting->GetEnableSlicer());	//曲面切片页面
	ui->QFunctionTab->setTabEnabled(PLANNER_TAB, setting->GetEnablePlanner());	//路径规划页面
	ui->QFunctionTab->setTabEnabled(SUPPORT_TAB, setting->GetEnableSupport());	//支撑结构页面
	ui->QFunctionTab->setTabEnabled(GCODE_TAB, setting->GetEnableGcode());		//生成Gcode页面
}

void QMainTabWidget::paintEvent(QPaintEvent* event)
{
	this->UpdataTabState();
}

void QMainTabWidget::AddFunctionTab(QWidget* tab, string func)
{
	QGridLayout* grid = new QGridLayout();
	QControlFunction* control = new QControlFunction(nullptr, func, mw);
	grid->addWidget(control);
	tab->setLayout(grid);
	functions.push_back(control);			//加入容器
}

void QMainTabWidget::AddTabWidget(QWidget* tab, QWidget* widget)
{
	QGridLayout* grid = new QGridLayout();
	grid->addWidget(widget);
	tab->setLayout(grid);
}
