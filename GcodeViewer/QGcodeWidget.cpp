#include "QGcodeWidget.h"

QGcodeWidget::QGcodeWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QGcodeWidgetClass())
{
	ui->setupUi(this);

	setting = Settings::GetInstance();
	gcoder = new GcodeWriter();

	//连接信号和槽
	QObject::connect(ui->nozzleDiameterSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleDiameterSlot(double)));
	QObject::connect(ui->nozzleTemperSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleTempterSlot(double)));
	QObject::connect(ui->nozzleFanSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleFanSpeedSlot(double)));
	QObject::connect(ui->platformFanSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformFanSpeedSlot(double)));
	QObject::connect(ui->platformTemperSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformTemperSlot(double)));
	QObject::connect(ui->platformAngleSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformAngleSlot(double)));
	QObject::connect(ui->filamentDiameterSpinBox, SIGNAL(valueChanged(double)), this, SLOT(filamentDiameterSlot(double)));
	QObject::connect(ui->retractLengthSpinBox, SIGNAL(valueChanged(double)), this, SLOT(retractLenthSlot(double)));
	QObject::connect(ui->curveSpeedSpinBox, SIGNAL(valueChanged(double)), this, SLOT(curveSpeedSlot(double)));
	QObject::connect(ui->planeSpeedSpinBox, SIGNAL(valueChanged(double)), this, SLOT(planeSpeedSlot(double)));
	QObject::connect(ui->alphaSpinBox, SIGNAL(valueChanged(double)), this, SLOT(alphaSlot(double)));
	QObject::connect(ui->generateGcodeButton, SIGNAL(clicked()), this, SLOT(generateGcodeSlot()));

}

QGcodeWidget::~QGcodeWidget()
{
	delete ui;
}

void QGcodeWidget::nozzleDiameterSlot(double value)
{
	setting->SetNozzleDiameter(value);
	gcoder->SetNozzleDiameter(setting->GetNozzleDiameter());
}

void QGcodeWidget::nozzleTempterSlot(double value)
{
	setting->SetNozzleTemperature(value);
	gcoder->SetNozzleTemperature(setting->GetNozzleTemperature());
}

void QGcodeWidget::nozzleFanSpeedSlot(double value)
{
	setting->SetNozzleFanSpeed(value);
	gcoder->SetNozzleFanSpeed(setting->GetNozzleFanSpeed());
}

void QGcodeWidget::platformFanSpeedSlot(double value)
{
	setting->SetPlatformFanSpeed(value);
	gcoder->SetPlatformFanSpeed(setting->GetPlatformFanSpeed());
}

void QGcodeWidget::platformTemperSlot(double value)
{
	setting->SetPlatformTemperature(value);
	gcoder->SetPlatformTemperature(setting->GetPlatformTemperature());
}

void QGcodeWidget::platformAngleSlot(double value)
{
	setting->SetMaxDegree(value);
	gcoder->SetPlatformMaxDegree(setting->GetMaxDegree());
}

void QGcodeWidget::filamentDiameterSlot(double value)
{
	setting->SetFilamentDiameter(value);
	gcoder->SetFilamentDiameter(setting->GetFilamentDiameter());
}

void QGcodeWidget::retractLenthSlot(double value)
{
	setting->SetRetractLength(value);
	gcoder->SetRetractLength(setting->GetRetractLength());
}

void QGcodeWidget::curveSpeedSlot(double value)
{
	setting->SetCurveSpeed(value);
	gcoder->SetCurveSpeed(setting->GetCurveSpeed());
}

void QGcodeWidget::planeSpeedSlot(double value)
{
	setting->SetPlaneSpeed(value);
	gcoder->SetPlaneSpeed(setting->GetPlaneSpeed());
}

void QGcodeWidget::alphaSlot(double value)
{
	setting->SetExtrudeScale(value);
	gcoder->SetExtrudeScale(setting->GetExtrudeScale());
}

void QGcodeWidget::generateGcodeSlot()
{
	QString filename = QFileDialog::getSaveFileName(this, tr("Save Gcode File"), "D:/", tr("Gcode(*.gcode)"));
	if (filename.isEmpty())
	{
		QMessageBox::warning(this, "Warning!", "Failed to open file");
	}
	else
	{
		polyDataStorage = PolyDataStorage::GetInstance();
		gcoder->SetSupportStep(setting->GetSupportStep());
		gcoder->SetFilepath(filename.toStdString());
		if (gcoder->GenerateGcode(polyDataStorage->GetCurveData(), polyDataStorage->GetPlaneData()) == true)
		{
			QMessageBox::warning(this, "Success!", "Generate Gcode Done!");
		}

	}
}

void QGcodeWidget::UpdateParameter()
{
	ui->nozzleDiameterSpinBox->setValue(setting->GetNozzleDiameter());
	ui->nozzleTemperSpinBox->setValue(setting->GetNozzleTemperature());
	ui->nozzleFanSpinBox->setValue(setting->GetNozzleFanSpeed());
	ui->platformFanSpinBox->setValue(setting->GetPlatformFanSpeed());
	ui->platformTemperSpinBox->setValue(setting->GetPlatformTemperature());
	ui->platformAngleSpinBox->setValue(setting->GetMaxDegree());
	ui->filamentDiameterSpinBox->setValue(setting->GetFilamentDiameter());
	ui->retractLengthSpinBox->setValue(setting->GetRetractLength());
	ui->curveSpeedSpinBox->setValue(setting->GetCurveSpeed());
	ui->planeSpeedSpinBox->setValue(setting->GetPlaneSpeed());
	ui->alphaSpinBox->setValue(setting->GetExtrudeScale());
}

void QGcodeWidget::paintEvent(QPaintEvent* event)
{
	UpdateParameter();
}
