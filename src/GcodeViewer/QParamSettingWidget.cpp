#include "QParamSettingWidget.h"

QParamSettingWidget::QParamSettingWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QParamSettingWidgetClass())
{
	ui->setupUi(this);

	setting = Settings::GetInstance();
	//绑定参数设置槽
	QObject::connect(ui->curveThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(curveThicknessSlot(double)));
	QObject::connect(ui->planeThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(planeThicknessSlot(double)));
	QObject::connect(ui->printSpeedSpinBox, SIGNAL(valueChanged(double)), this, SLOT(printSpeedSlot(double)));
	QObject::connect(ui->alphaSpinBox, SIGNAL(valueChanged(double)), this, SLOT(alphaSlot(double)));
	QObject::connect(ui->supportStepSpinBox, SIGNAL(valueChanged(double)), this, SLOT(supportStepSlot(double)));
	QObject::connect(ui->nozzleDiameterSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleDiameterSlot(double)));
	QObject::connect(ui->nozzleTemperSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleTemperSlot(double)));
	QObject::connect(ui->nozzleFanSpinBox, SIGNAL(valueChanged(double)), this, SLOT(nozzleFanSlot(double)));
	QObject::connect(ui->platformTemperSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformTemperSlot(double)));
	QObject::connect(ui->platformFanSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformFanSlot(double)));
	QObject::connect(ui->platformAngleSpinBox, SIGNAL(valueChanged(double)), this, SLOT(platformAngleSlot(double)));
	QObject::connect(ui->filamentDiameterSpinBox, SIGNAL(valueChanged(double)), this, SLOT(filamentDiameterSlot(double)));
	QObject::connect(ui->retractLengthSpinBox, SIGNAL(valueChanged(double)), this, SLOT(retractSlot(double)));
	QObject::connect(ui->saveButton, SIGNAL(clicked()), this, SLOT(saveButtonSlot()));
	QObject::connect(ui->loadButton, SIGNAL(clicked()), this, SLOT(loadButtonSlot()));
}

QParamSettingWidget::~QParamSettingWidget()
{
	delete ui;
}

void QParamSettingWidget::UpdateParameter()
{
	ui->curveThicknessSpinBox->setValue(setting->GetCurveThickness());
	ui->planeThicknessSpinBox->setValue(setting->GetPlaneThickness());
	ui->printSpeedSpinBox->setValue(setting->GetCurveSpeed());
	ui->alphaSpinBox->setValue(setting->GetExtrudeScale());
	ui->supportStepSpinBox->setValue(setting->GetSupportStep());
	ui->nozzleDiameterSpinBox->setValue(setting->GetNozzleDiameter());
	ui->nozzleTemperSpinBox->setValue(setting->GetNozzleTemperature());
	ui->nozzleFanSpinBox->setValue(setting->GetNozzleFanSpeed());
	ui->platformTemperSpinBox->setValue(setting->GetPlatformTemperature());
	ui->platformAngleSpinBox->setValue(setting->GetMaxDegree());
	ui->filamentDiameterSpinBox->setValue(setting->GetFilamentDiameter());
	ui->filamentDiameterSpinBox->setValue(setting->GetRetractLength());
}

void QParamSettingWidget::paintEvent(QPaintEvent* event)
{
	UpdateParameter();
}

void QParamSettingWidget::curveThicknessSlot(double thickness)
{
	setting->SetCurveThickness(thickness);
}

void QParamSettingWidget::planeThicknessSlot(double thickness)
{
	setting->SetPlaneThickness(thickness);
}

void QParamSettingWidget::printSpeedSlot(double speed)
{
	setting->SetCurveSpeed(speed);
}

void QParamSettingWidget::alphaSlot(double alpha)
{
	setting->SetExtrudeScale(alpha);
}

void QParamSettingWidget::supportStepSlot(double step)
{
	setting->SetSupportStep(step);
}

void QParamSettingWidget::nozzleDiameterSlot(double diameter)
{
	setting->SetNozzleDiameter(diameter);
}

void QParamSettingWidget::nozzleTemperSlot(double temper)
{
	setting->SetNozzleTemperature(temper);
}

void QParamSettingWidget::nozzleFanSlot(double fan)
{
	setting->SetNozzleFanSpeed(fan);
}

void QParamSettingWidget::platformTemperSlot(double temper)
{
	setting->SetPlatformTemperature(temper);
}

void QParamSettingWidget::platformFanSlot(double fan)
{
	setting->SetPlatformFanSpeed(fan);
}

void QParamSettingWidget::platformAngleSlot(double angle)
{
	setting->SetMaxDegree(angle);
}

void QParamSettingWidget::filamentDiameterSlot(double diameter)
{
	setting->SetFilamentDiameter(diameter);
}

void QParamSettingWidget::retractSlot(double retract)
{
	setting->SetRetractLength(retract);
}

void QParamSettingWidget::saveButtonSlot()
{
	//将setting中保存的设置集合输出到文件中
	QString pathname = QFileDialog::getSaveFileName(this, tr("Save Parameter File"), "D:/",tr("Parameter(*.json)"));
	if (pathname.isEmpty())
	{
		//QMessageBox::warning(this, "Warning!", "Failed to open file");
	}
	else
	{
		setting->SetParamFilepath(pathname.toStdString());
		setting->WriteJson();
	}
}

void QParamSettingWidget::loadButtonSlot()
{
	QString filename = QFileDialog::getOpenFileName(this, tr("Open Parameter File"), "D://", tr("Parameter(*json)"));
	if (filename.isEmpty())
	{
		//QMessageBox::warning(this, "Warning!", "Failed to open file");
	}
	else
	{
		setting->SetParamFilepath(filename.toStdString());
		setting->ReadJson();
		//更新参数
		UpdateParameter();
	}
}
