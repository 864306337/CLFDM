#pragma once

#include <QWidget>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QTextCodec>
#include <QString>
#include <QFormLayout>
#include <QComboBox>

#include "PolyDataStorage.h"
#include "SupportStructurePlane.h"
#include "Settings.h"
#include "PlaneSlicer.h"


/*
* @brief 墙壁支撑结构的参数设置窗口类
*/
class QSupportStructurePlaneWidget  : public QWidget
{
	Q_OBJECT

public:
	QSupportStructurePlaneWidget(QWidget *parent);
	~QSupportStructurePlaneWidget();

signals:
	void sendPolyData(vtkPolyData* poly);

private slots:
	void planeIntervalSlot(double value);
	void curveThicknessSlot(double value);
	void planeThicknessSlot(double value);
	void wallWidthSlot(double value);
	void generateBoundarySlot(int state);
	void supportOrientedSlot(int index);
	void supportStepSlot(double value);

	//生成支撑结构槽，与根窗口的执行按钮连接
	void generateSupportSlot();

	void UpdataParameter();

private:
	void paintEvent(QPaintEvent* event);

private:
	PolyDataStorage* polyDataStorage;
	Settings* setting;
	SupportStructurePlane* support;
	PlaneSlicer* slicer;
	//-----控件成员------
	QLabel* interval;							//墙壁间隔标签
	QDoubleSpinBox* intervalSpinBox;			//墙壁间隔输入
	QLabel* curveThickness;						//曲面层厚标签
	QDoubleSpinBox* curveThicknessSpinBox;		//曲面层厚输入
	QLabel* planeThickness;						//平面层厚标签
	QDoubleSpinBox* planeThicknessSpinBox;		//平面层厚输入
	QLabel* wallWidth;							//墙壁厚度标签
	QDoubleSpinBox* wallWidthSpinBox;			//墙壁厚度输入
	QCheckBox* boundaryCheck;					//生成边缘检查
	QComboBox* orientedBox;						//墙壁朝向选择
	QLabel* supportStep;						//支撑垫高标签
	QDoubleSpinBox* supportStepSpinBox;			//支持垫高输入
};
