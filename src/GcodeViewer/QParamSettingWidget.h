#pragma once

#include <QWidget>
#include "ui_QParamSettingWidget.h"

#include "Settings.h"
#include <QDebug>
#include <QPainter>
#include <QFileDialog>
#include <QMessageBox>

QT_BEGIN_NAMESPACE
namespace Ui { class QParamSettingWidgetClass; };
QT_END_NAMESPACE

class QParamSettingWidget : public QWidget
{
	Q_OBJECT

public:
	QParamSettingWidget(QWidget *parent = nullptr);
	~QParamSettingWidget();

	

private slots:
	//曲面层厚改变槽
	void curveThicknessSlot(double thickness);
	//平面层厚改变槽
	void planeThicknessSlot(double thickness);
	//打印速度改变槽
	void printSpeedSlot(double speed);
	//调整因子改变槽
	void alphaSlot(double alpha);
	//支撑垫高改变槽
	void supportStepSlot(double step);
	//喷嘴直径改变槽
	void nozzleDiameterSlot(double diameter);
	//喷嘴温度改变槽
	void nozzleTemperSlot(double temper);
	//风扇转速改变槽
	void nozzleFanSlot(double fan);
	//平台温度改变槽
	void platformTemperSlot(double temper);
	//平台风扇改变槽
	void platformFanSlot(double fan);
	//最大转角改变槽
	void platformAngleSlot(double angle);
	//丝材直径改变槽
	void filamentDiameterSlot(double diameter);
	//回抽长度改变槽
	void retractSlot(double retract);
	//保存打印参数槽
	void saveButtonSlot();
	//读取打印参数槽
	void loadButtonSlot();
	//更新显示参数信息
	void UpdateParameter();
	
private:
	void paintEvent(QPaintEvent* event);

private:
	Ui::QParamSettingWidgetClass *ui;
	Settings* setting;
};
