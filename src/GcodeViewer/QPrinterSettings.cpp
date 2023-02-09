#include "QPrinterSettings.h"
#include "Settings.h"
#include <QFormLayout>
#include <QMessageBox>
#include <QTextCodec>
#include <QScrollBar>
#include <QLineEdit>

QPrinterSettings::QPrinterSettings(QWidget* parents)
{
	ui = new Ui::PrinterSettings();
	setAttribute(Qt::WA_DeleteOnClose);

	ui->setupUi(this);
	SetupUI();
	SetupConnection();
}

QPrinterSettings::~QPrinterSettings()
{

}

void QPrinterSettings::SetupUI()
{
	//初始化喷头数量参数
	ui->printerCombox->addItem("CLFDM");
	ui->printerCombox->setCurrentIndex(0);
	ui->loadButton->setVisible(false);
	ui->numberOfExtruderSpinBox->setMinimum(1);
	
	//喷头设置窗口设置
	scrollWidget = new QWidget(this);
	scrollWidget->setFixedWidth(500);
	QFormLayout* scorlllayout = new QFormLayout(scrollWidget);
	AddExtruderParam(scrollWidget);
	ui->scrollArea->setWidget(scrollWidget);
}

void QPrinterSettings::SetupConnection()
{
	QObject::connect(ui->numberOfExtruderSpinBox, SIGNAL(valueChanged(int)), this, SLOT(ChangeExtruderSlot(int)));
	QObject::connect(ui->confirmButton, SIGNAL(clicked()), this, SLOT(ConfirmSlot()));
	QObject::connect(ui->applyButton, SIGNAL(clicked()), this, SLOT(ApplySlot()));
	QObject::connect(ui->cancelButton, SIGNAL(clicked()), this, SLOT(CancelSlot()));
}

void QPrinterSettings::UpdateParameter()
{
	Settings* setting = Settings::GetInstance();
	setting->add("曲面层厚", std::to_string(ui->curveThicknessSpinBox->value()));
	setting->add("平面层厚", std::to_string(ui->planeThicknessSpinBox->value()));
	setting->add("曲面打印速度", std::to_string(ui->printSpeedSpinBox->value()));
	setting->add("支撑垫高", std::to_string(ui->supportStepSpinBox->value()));
	setting->add("调整因子", std::to_string(ui->alphaSpinBox->value()));
	setting->add("平台温度", std::to_string(ui->platformTempertureSpinBox->value()));
	setting->add("平台风扇转速", std::to_string(ui->platformFanSpinBox->value()));
	setting->add("最大转角", std::to_string(ui->maxDegreeSpinBox->value()));
	setting->add("喷嘴直接", std::to_string(ui->nozzleDiameterSpinBox->value()));
	setting->add("喷嘴温度", std::to_string(ui->nozzleTempertureSpinBox->value()));
	setting->add("喷嘴风扇转速", std::to_string(ui->nozzleFanSpinBox->value()));
	setting->add("丝材直径", std::to_string(ui->filementDiameterSpinBox->value()));
	setting->add("回抽长度", std::to_string(ui->retractSpinBox->value()));
}

void QPrinterSettings::AddExtruderParam(QWidget* parent)
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//创建组框架
	QGroupBox* extruderBox = new QGroupBox();
	std::string title = "喷头";
	std::string num = std::to_string(extruderParam.size() + 1);
	title = title + num;
	extruderBox->setTitle(coder->toUnicode(title.c_str()));
	parent->layout()->addWidget(extruderBox);
	
	QLabel* name = new QLabel(coder->toUnicode("名称:"));
	QLineEdit* nameEdit = new QLineEdit();

	QLabel* diameter = new QLabel(coder->toUnicode("直径[mm]:"));
	QDoubleSpinBox* diameterEdit = new QDoubleSpinBox();
	diameterEdit->setDecimals(2);
	diameterEdit->setMaximum(2.0);
	diameterEdit->setMinimum(0.1);
	diameterEdit->setSingleStep(0.01);
	diameterEdit->setValue(0.4);

	QLabel* temperature = new QLabel(coder->toUnicode("温度偏移[C]:"));
	QSpinBox* temperatureEdit = new QSpinBox();
	temperatureEdit->setMaximum(100);
	temperatureEdit->setMinimum(0);
	temperatureEdit->setSingleStep(1);
	temperatureEdit->setValue(0);

	QLabel* xoffset = new QLabel(coder->toUnicode("X轴偏移[mm]:"));
	QDoubleSpinBox* xoffsetEdit = new QDoubleSpinBox();
	xoffsetEdit->setDecimals(1);
	xoffsetEdit->setMaximum(50);
	xoffsetEdit->setMinimum(0);
	xoffsetEdit->setSingleStep(0.1);
	xoffsetEdit->setValue(0);

	QLabel* yoffset = new QLabel(coder->toUnicode("Y轴偏移[mm]:"));
	QDoubleSpinBox* yoffsetEdit = new QDoubleSpinBox();
	yoffsetEdit->setDecimals(1);
	yoffsetEdit->setMaximum(50);
	yoffsetEdit->setMinimum(0);
	yoffsetEdit->setSingleStep(0.1);
	yoffsetEdit->setValue(0);

	QLabel* zoffset = new QLabel(coder->toUnicode("Z轴偏移[mm]:"));
	QDoubleSpinBox* zoffsetEdit = new QDoubleSpinBox();
	zoffsetEdit->setDecimals(1);
	zoffsetEdit->setMaximum(50);
	zoffsetEdit->setMinimum(0);
	zoffsetEdit->setSingleStep(0.1);
	zoffsetEdit->setValue(0);
	
	QGridLayout* layout = new QGridLayout(extruderBox);
	layout->setRowStretch(0, 6);
	layout->setRowStretch(1, 6);
	layout->setRowStretch(2, 6);
	layout->addWidget(name, 0, 0);
	layout->addWidget(nameEdit, 0, 1);
	layout->addWidget(diameter, 1, 0);
	layout->addWidget(diameterEdit, 1, 1);
	layout->addWidget(temperature, 1, 2);
	layout->addWidget(temperatureEdit, 1, 3);
	layout->addWidget(xoffset, 2, 0);
	layout->addWidget(xoffsetEdit, 2, 1);
	layout->addWidget(yoffset, 2, 2);
	layout->addWidget(yoffsetEdit, 2, 3);
	layout->addWidget(zoffset, 2, 4);
	layout->addWidget(zoffsetEdit, 2, 5);

	this->extruderParam.push_back(extruderBox);
}

void QPrinterSettings::ConfirmSlot()
{
	UpdateParameter();
	CancelSlot();
}

void QPrinterSettings::ApplySlot()
{
	UpdateParameter();
}

void QPrinterSettings::CancelSlot()
{
	this->close();
}

void QPrinterSettings::ChangeExtruderSlot(int i)
{
	//判断当前值与挤出头参数窗口数的大小
	if (extruderParam.size() < i)		//需要增加窗口
	{
		AddExtruderParam(scrollWidget);
	}
	else if (extruderParam.size() > i)	//需要减少窗口
	{
		QWidget* param = extruderParam.back();
		extruderParam.pop_back();
		scrollWidget->layout()->removeWidget(param);
		param->close();
	}
}
