#pragma once

#include <QWidget>
#include <QLabel>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QTextCodec>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "Settings.h"
#include "PolyDataStorage.h"
#include "PlaneSlicer.h"
#include "SupportStructureGrid.h"

class QSupportStructureGridWidget  : public QWidget
{
	Q_OBJECT

public:
	QSupportStructureGridWidget(QWidget *parent);
	~QSupportStructureGridWidget();

signals:
	void sendPolyData(vtkPolyData* poly);

private slots:
	//生成支撑结构槽，与根窗口的执行按钮连接
	void generateSupportSlot();
	void UpdataParameter();
	void gridIntervalSlot(double value);
	void gridCurveThicknessSlot(double value);
	void gridPlaneThicknessSlot(double value);
	void gridBoundaryCheckSlot(int state);
	void gridSupportStepSlot(double value);

private:
	void paintEvent(QPaintEvent* event);

private:
	Settings* setting;
	PolyDataStorage* polyDataStorage;
	SupportStructureGrid* support;
	PlaneSlicer* slicer;

	//-----控件成员-----
	QLabel* interval;							//支撑间隔标签
	QDoubleSpinBox* intervalSpinBox;			//支撑间隔输入
	QLabel* curveThickness;						//曲面层厚标签
	QDoubleSpinBox* curveThicknessSpinBox;		//曲面层厚输入
	QLabel* planeThickness;						//平面层厚标签
	QDoubleSpinBox* planeThicknessSpinBox;		//平面层厚输入
	QCheckBox* boundaryCheck;					//生成边界检查
	QLabel* supportStep;						//支撑垫高标签
	QDoubleSpinBox* supportStepSpinBox;			//支撑垫高输入
};
