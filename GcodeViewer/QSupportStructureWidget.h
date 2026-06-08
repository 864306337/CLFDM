#pragma once

#include <QWidget>
#include "ui_QSupportStructureWidget.h"
#include <QLayout>
#include <QDebug>
#include "QSupportStructurePlaneWidget.h"
#include "QSupportStructureGridWidget.h"

#include "Settings.h"

#define SUPPORT_STRUCTURE_NON 0
#define SUPPORT_STRUCTURE_PLANE 1
#define SUPPORT_STRUCTURE_GRID 2


QT_BEGIN_NAMESPACE
namespace Ui { class QSupportStructureWidgetClass; };
QT_END_NAMESPACE


class QSupportStructureWidget : public QWidget
{
	Q_OBJECT

public:
	QSupportStructureWidget(QWidget *parent = nullptr);
	~QSupportStructureWidget();

	QPushButton* GetGenerateSupportButton();

signals:
	void sendPolyData(vtkPolyData* polyData);
	void sendPolyData(vector<vtkPolyData*> poly);

private slots:
	void updateParamWidget(int index);

	void recoverSlot();

private:
	Ui::QSupportStructureWidgetClass *ui;
	PolyDataStorage* polyDataStorage;

	QSupportStructurePlaneWidget* plane;
	QSupportStructureGridWidget* grid;

	Settings* setting;
};
