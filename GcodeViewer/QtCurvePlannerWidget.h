#pragma once

#include <QWidget>
#include "ui_QtCurvePlannerWidget.h"

#include "Settings.h"
#include "PolyDataStorage.h"
#include "PathPlanningFilter.h"

QT_BEGIN_NAMESPACE
namespace Ui { class QtCurvePlannerWidgetClass; };
QT_END_NAMESPACE

class QtCurvePlannerWidget : public QWidget
{
	Q_OBJECT

public:
	QtCurvePlannerWidget(QWidget *parent = nullptr);
	~QtCurvePlannerWidget();

signals:
	void sendPolyData(vector<vtkPolyData*> polyData);
	void sendPolyData(vtkPolyDataCollection* polyData);

private slots:
	void pathPlannerTypeSlot(int index);
	void checkRemeshSlot(int state);
	void checkSmoothSlot(int state);
	void checkSubdivisionSlot(int state);
	void pathWidthSlot(double value);
	void pathPatternSlot(int index);
	void pathPlannerSlot();
	void recoverSlot();

	void UpdataParameter();
private:
	void paintEvent(QPaintEvent* event);

private:
	Ui::QtCurvePlannerWidgetClass *ui;

	Settings* setting;
	PolyDataStorage* polyDataStorage;

	PathPlanningFilter* uniformPlanner;

};
