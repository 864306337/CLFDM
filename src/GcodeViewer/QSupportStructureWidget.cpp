#include "QSupportStructureWidget.h"

QSupportStructureWidget::QSupportStructureWidget(QWidget* parent)
	: QWidget(parent)
	, ui(new Ui::QSupportStructureWidgetClass())
{
	ui->setupUi(this);

	ui->ParamStackedWidget->setCurrentIndex(ui->SupportStructureBox->currentIndex());
	plane = new QSupportStructurePlaneWidget(ui->planeSupportPage);
	grid = new QSupportStructureGridWidget(ui->gridSupportPage);

	setting = Settings::GetInstance();

	//连接信号和槽
	QObject::connect(ui->SupportStructureBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateParamWidget(int)));
	QObject::connect(ui->SupportSturctureButton, SIGNAL(clicked()), plane, SLOT(generateSupportSlot()));
	QObject::connect(ui->recouverButton, SIGNAL(clicked()), this, SLOT(recoverSlot()));
}

QSupportStructureWidget::~QSupportStructureWidget()
{
	delete ui;
}

QPushButton* QSupportStructureWidget::GetGenerateSupportButton()
{
	return ui->SupportSturctureButton;
}

void QSupportStructureWidget::recoverSlot()
{
	plane->deleteLater();
	plane = new QSupportStructurePlaneWidget(ui->planeSupportPage);
	plane->show();

	grid->deleteLater();
	grid = new QSupportStructureGridWidget(ui->gridSupportPage);
	grid->show();

	polyDataStorage = PolyDataStorage::GetInstance();
	emit sendPolyData(polyDataStorage->GetCurvePaths());
	setting->SetEnableGcode(false);
}

void QSupportStructureWidget::updateParamWidget(int index)
{
	//更新参数界面
	ui->ParamStackedWidget->setCurrentIndex(index);
	//更新按钮连接
	QObject::disconnect(ui->SupportSturctureButton, SIGNAL(clicked()), 0, 0);
	switch (index)
	{
	case 0:
		ui->SupportSturctureButton->setEnabled(false);
		break;
	case 1:
		ui->SupportSturctureButton->setEnabled(true);
		QObject::connect(ui->SupportSturctureButton, SIGNAL(clicked()), plane, SLOT(generateSupportSlot()));
		break;
	case 2:
		ui->SupportSturctureButton->setEnabled(true);
		QObject::connect(ui->SupportSturctureButton, SIGNAL(clicked()), grid, SLOT(generateSupportSlot()));
		break;
	default:
		break;
	}
}
