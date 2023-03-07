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
	ui->curveThicknessSpinBox->setValue(setting->get<double>("曲面层厚"));
	ui->planeThicknessSpinBox->setValue(setting->get<double>("平面层厚"));
	ui->printSpeedSpinBox->setValue(setting->get<double>("曲面打印速度"));
	ui->alphaSpinBox->setValue(setting->get<double>("调整因子"));
	ui->supportStepSpinBox->setValue(setting->get<double>("支撑垫高"));
	ui->nozzleDiameterSpinBox->setValue(setting->get<double>("喷嘴直径"));
	ui->nozzleTemperSpinBox->setValue(setting->get<double>("喷嘴温度"));
	ui->nozzleFanSpinBox->setValue(setting->get<double>("喷嘴风扇转速"));
	ui->platformTemperSpinBox->setValue(setting->get<double>("平台温度"));
	ui->platformAngleSpinBox->setValue(setting->get<double>("最大转角"));
	ui->filamentDiameterSpinBox->setValue(setting->get<double>("丝材直径"));
	ui->retractLengthSpinBox->setValue(setting->get<double>("回抽长度"));
}

void QParamSettingWidget::paintEvent(QPaintEvent* event)
{
	UpdateParameter();
}

void QParamSettingWidget::curveThicknessSlot(double thickness)
{
	setting->SetCurveThickness(thickness);
	setting->add("曲面层厚", to_string(thickness));
}

void QParamSettingWidget::planeThicknessSlot(double thickness)
{
	setting->SetPlaneThickness(thickness);
	setting->add("平面层厚", to_string(thickness));
}

void QParamSettingWidget::printSpeedSlot(double speed)
{
	setting->SetCurveSpeed(speed);
	setting->add("曲面打印速度", to_string(speed));
}

void QParamSettingWidget::alphaSlot(double alpha)
{
	setting->SetExtrudeScale(alpha);
	setting->add("调整因子", to_string(alpha));
}

void QParamSettingWidget::supportStepSlot(double step)
{
	setting->SetSupportStep(step);
	setting->add("支撑垫高", to_string(step));
}

void QParamSettingWidget::nozzleDiameterSlot(double diameter)
{
	setting->SetNozzleDiameter(diameter);
	setting->add("喷嘴直径", to_string(diameter));
}

void QParamSettingWidget::nozzleTemperSlot(double temper)
{
	setting->SetNozzleTemperature(temper);
	setting->add("喷嘴温度", to_string(temper));
}

void QParamSettingWidget::nozzleFanSlot(double fan)
{
	setting->SetNozzleFanSpeed(fan);
	setting->add("喷嘴风扇转速", to_string(fan));
}

void QParamSettingWidget::platformTemperSlot(double temper)
{
	setting->SetPlatformTemperature(temper);
	setting->add("平台温度", to_string(temper));
}

void QParamSettingWidget::platformFanSlot(double fan)
{
	setting->SetPlatformFanSpeed(fan);
	setting->add("平台风扇转速", to_string(fan));
}

void QParamSettingWidget::platformAngleSlot(double angle)
{
	setting->SetMaxDegree(angle);
	setting->add("最大转角", to_string(angle));
}

void QParamSettingWidget::filamentDiameterSlot(double diameter)
{
	setting->SetFilamentDiameter(diameter);
	setting->add("丝材直径", to_string(diameter));
}

void QParamSettingWidget::retractSlot(double retract)
{
	setting->SetRetractLength(retract);
	setting->add("回抽长度", to_string(retract));
}

void QParamSettingWidget::saveButtonSlot()
{
	//将setting中保存的设置集合输出到文件中
	QString pathname = QFileDialog::getSaveFileName(this, tr("Save Parameter File"), "D:/",tr("Parameter(*.json)"));
	if (pathname.isEmpty())
	{
		QMessageBox::warning(this, "Warning!", "Failed to open file");
		return;
	}
	QByteArray mstr = pathname.toLocal8Bit();
	string str = string(mstr);
	setting->SetParamFilepath(str);
	setting->WriteJson();
}

void QParamSettingWidget::loadButtonSlot()
{
	QString filename = QFileDialog::getOpenFileName(this, tr("Open Parameter File"), "D://", tr("Parameter(*json)"));
	if (filename.isEmpty())
	{
		QMessageBox::warning(this, "Warning!", "Failed to open file");
		return;
	}
	QByteArray mstr = filename.toLocal8Bit();
	string str = string(mstr);
	setting->SetParamFilepath(str);
	setting->ReadJson();
	//更新参数
	UpdateParameter();
}
