#pragma once

#include <QWidget>
#include "ui_QGcodeWidget.h"

#include <QFileDialog>
#include <QMessageBox>

#include "GcodeWriter.h"
#include "Settings.h"
#include "PolyDataStorage.h"

QT_BEGIN_NAMESPACE
namespace Ui { class QGcodeWidgetClass; };
QT_END_NAMESPACE

class QGcodeWidget : public QWidget
{
	Q_OBJECT

public:
	QGcodeWidget(QWidget *parent = nullptr);
	~QGcodeWidget();
	
private slots:
	void nozzleDiameterSlot(double value);
	void nozzleTempterSlot(double value);
	void nozzleFanSpeedSlot(double value);
	void platformFanSpeedSlot(double value);
	void platformTemperSlot(double value);
	void platformAngleSlot(double value);
	void filamentDiameterSlot(double value);
	void retractLenthSlot(double value);
	void curveSpeedSlot(double value);
	void planeSpeedSlot(double value);
	void alphaSlot(double value);
	void generateGcodeSlot();

private:
	void UpdateParameter();
	void paintEvent(QPaintEvent* event);

private:
	Ui::QGcodeWidgetClass *ui;

	Settings* setting;
	PolyDataStorage* polyDataStorage;
	GcodeWriter* gcoder;
};
