#pragma once

#include <QWidget>
#include "ui_QControlFunction.h"

#include <FunctionManager.h>
#include <PolyDataStorage.h>
#include <QTextCodec>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QCheckBox>
#include <QDoubleValidator>
#include <QStackedWidget>
#include <QScrollArea>

QT_BEGIN_NAMESPACE
namespace Ui { class QControlFunctionClass; };
QT_END_NAMESPACE

class MainWindow;

class QControlFunction : public QWidget
{
	Q_OBJECT

public:
	QControlFunction(QWidget *parent = nullptr);
	QControlFunction(QWidget* parent, string funcName, MainWindow* winRef);
	~QControlFunction();

	//修改还原按键可用状态
	void SetRecoverButtonEnable(bool flag);
	void SetExecuteButtonEnable(bool flag);
	void InitButtonStatus();
public slots:
	//更新功能卡参数表
	void updataTypeSlot(int index);
	//更新单个参数到功能器中
	void updataLineEditSlot(const QString& text);
	void updataSpinBoxSlot(double value);
	void updataCheckBoxSlot(int state);
	void updataComboBoxSlot(int index);
	//执行按钮
	void executeSlot();
	//还原按钮
	void recoverSlot();

private:
	//根据调用的功能初始化ui
	void SetupUI();
	//设置类型
	void SetupTypeWidget();
	//设置参数窗口
	void SetupParamWidgets();
	//设置按键
	void SetupButtonWidget();
	//同步参数数据
	void SyncParameter();


private:
	//重写绘图事件
	void paintEvent(QPaintEvent* event);

private:
	Ui::QControlFunctionClass *ui;

	QTextCodec* coder;							//编码器
	QStackedWidget* paramWidgets;				//参数窗口
	PolyDataStorage* polyDataStorage;			//数据管理器
	FunctionManager* functionManager;			//功能卡管理器
	Settings* setting;

	string functionName;						//功能卡名字
	BaseFunction* func;							
	MainWindow* mw;
};
