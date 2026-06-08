#pragma once
#include <QWidget>
#include "ui_QCurveSlicerWidget.h"

#include "Settings.h"
#include "SliceFilter.h"
#include "PolyDataStorage.h"

#include <QDebug>


QT_BEGIN_NAMESPACE
namespace Ui { class QCurveSlicerWidgetClass; };
QT_END_NAMESPACE

//等厚薄壳切片功能窗口
class QCurveSlicerWidget : public QWidget
{
	Q_OBJECT
	
public:
	QCurveSlicerWidget(QWidget *parent = nullptr);
	~QCurveSlicerWidget();

signals:
	void sendPolyData(vtkPolyDataCollection* layers);
	void sendPolyData(vtkPolyData* poly);

private slots:
	void curveThicknessSlot(double thickness);
	void topAngleThesholdSlot(double angle);
	void bottomAngleThesholdSlot(double angle);
	void checkRemeshSlot(int state);
	void targetRemeshLengthSlot(double length);
	void beginSliceSlot();
	void recoverSlot();

private:
	//更新参数
	void UpdateParameter();
	void paintEvent(QPaintEvent* event);

private:
	Ui::QCurveSlicerWidgetClass *ui;
	//参数设置
	Settings* setting;
	//polyData数据存储器
	PolyDataStorage* polyDataStorage;
	//曲面切片器
	SliceFilter* slicer;
};
