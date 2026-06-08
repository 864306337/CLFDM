#include "QtCurvePlannerWidget.h"

QtCurvePlannerWidget::QtCurvePlannerWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QtCurvePlannerWidgetClass())
{
	ui->setupUi(this);
	setting = Settings::GetInstance();

	uniformPlanner = new PathPlanningFilter();
	//绑定参数设置槽
	QObject::connect(ui->pathTypeComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(pathPlannerTypeSlot(int)));
	QObject::connect(ui->checkRemesh, SIGNAL(stateChanged(int)), this, SLOT(checkRemeshSlot(int)));
	QObject::connect(ui->checkSmooth, SIGNAL(stateChanged(int)), this, SLOT(checkSmoothSlot(int)));
	QObject::connect(ui->checkSubdivision, SIGNAL(stateChanged(int)), this, SLOT(checkSubdivisionSlot(int)));
	QObject::connect(ui->pathWidthSpinBox, SIGNAL(valueChanged(double)), this, SLOT(pathWidthSlot(double)));
	QObject::connect(ui->pathPatternComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(pathPatternSlot(int)));
	QObject::connect(ui->plannerButton, SIGNAL(clicked()), this, SLOT(pathPlannerSlot()));
	QObject::connect(ui->recoverButton, SIGNAL(clicked()), this, SLOT(recoverSlot()));
}

QtCurvePlannerWidget::~QtCurvePlannerWidget()
{
	delete ui;
}

void QtCurvePlannerWidget::pathPlannerTypeSlot(int index)
{
	switch (index)
	{
	case 0:
		ui->pathWidthSpinBox->setEnabled(true);
		ui->pathPatternComboBox->setEnabled(true);
		ui->plannerButton->setEnabled(true);
		break;
	case 1:
		ui->pathWidthSpinBox->setEnabled(false);
		ui->pathPatternComboBox->setEnabled(false);
		ui->plannerButton->setEnabled(false);
		break;
	default:
		break;
	}
}

void QtCurvePlannerWidget::checkRemeshSlot(int state)
{
	uniformPlanner->SetRemeshOn(state);
}

void QtCurvePlannerWidget::checkSmoothSlot(int state)
{
	uniformPlanner->SetSmoothOn(state);
}

void QtCurvePlannerWidget::checkSubdivisionSlot(int state)
{
	uniformPlanner->SetSubdivision(state);
}

void QtCurvePlannerWidget::pathWidthSlot(double value)
{
	setting->SetNozzleDiameter(value);
	uniformPlanner->SetPathWidth(value);
}

void QtCurvePlannerWidget::pathPatternSlot(int index)
{
	uniformPlanner->SetPathPatternMode(index);
}

void QtCurvePlannerWidget::pathPlannerSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	uniformPlanner->Filter(polyDataStorage->GetCurveLayers());
	polyDataStorage->SetCurvePaths(uniformPlanner->GetPathsPolyData());
	polyDataStorage->SetCurveData(uniformPlanner->GetPrintPaths());
	emit sendPolyData(uniformPlanner->GetPathsPolyData());
	setting->SetEnableSupport(true);
}

void QtCurvePlannerWidget::recoverSlot()
{
	delete uniformPlanner;
	uniformPlanner = new PathPlanningFilter();
	polyDataStorage = PolyDataStorage::GetInstance();
	emit sendPolyData(polyDataStorage->GetCurveLayers());
	setting->SetEnableSupport(false);
}

void QtCurvePlannerWidget::UpdataParameter()
{
	ui->pathWidthSpinBox->setValue(setting->GetNozzleDiameter());
}

void QtCurvePlannerWidget::paintEvent(QPaintEvent* event)
{
	UpdataParameter();
}



