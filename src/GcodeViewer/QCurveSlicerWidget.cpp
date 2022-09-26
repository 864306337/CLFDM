#include "QCurveSlicerWidget.h"

QCurveSlicerWidget::QCurveSlicerWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QCurveSlicerWidgetClass())
{
	ui->setupUi(this);
	
	setting = Settings::GetInstance();
	slicer = new SliceFilter();
	//连接参数槽
	QObject::connect(ui->thicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(curveThicknessSlot(double)));
	QObject::connect(ui->topAngleSpinBox, SIGNAL(valueChanged(double)), this, SLOT(topAngleThesholdSlot(double)));
	QObject::connect(ui->bottomAngleSpinBox, SIGNAL(valueChanged(double)), this, SLOT(bottomAngleThesholdSlot(double)));
	QObject::connect(ui->remeshCheckBox, SIGNAL(stateChanged(int)), this, SLOT(checkRemeshSlot(int)));
	QObject::connect(ui->remeshParameterSpinBox, SIGNAL(valueChanged(double)), this, SLOT(targetRemeshLengthSlot(double)));
	QObject::connect(ui->curveSliceButton, SIGNAL(clicked()), this, SLOT(beginSliceSlot()));
	QObject::connect(ui->recoverButton, SIGNAL(clicked()), this, SLOT(recoverSlot()));
}

QCurveSlicerWidget::~QCurveSlicerWidget()
{
	delete ui;
}

void QCurveSlicerWidget::curveThicknessSlot(double thickness)
{
	setting->SetCurveThickness(thickness);
	slicer->SetSettings(setting);
}

void QCurveSlicerWidget::topAngleThesholdSlot(double angle)
{
	slicer->SetTopAngleTheshold(angle);
}

void QCurveSlicerWidget::bottomAngleThesholdSlot(double angle)
{
	slicer->SetBottomAngleTheshold(angle);
}

void QCurveSlicerWidget::checkRemeshSlot(int state)
{
	slicer->SetRemeshOn(state);
}

void QCurveSlicerWidget::targetRemeshLengthSlot(double length)
{
	slicer->SetRemeshParameter(length);
}

void QCurveSlicerWidget::beginSliceSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Filter(polyDataStorage->GetPolyData());
	polyDataStorage->SetCurveLayers(slicer->GetResultLayers());
	emit sendPolyData(slicer->GetResultLayers());
	setting->SetEnablePlanner(true);
}

void QCurveSlicerWidget::recoverSlot()
{
	delete slicer;
	slicer = new SliceFilter();
	polyDataStorage = PolyDataStorage::GetInstance();
	emit sendPolyData(polyDataStorage->GetPolyData());
	setting->SetEnablePlanner(false);
}

void QCurveSlicerWidget::UpdateParameter()
{
	ui->thicknessSpinBox->setValue(setting->GetCurveThickness());
}

void QCurveSlicerWidget::paintEvent(QPaintEvent* event)
{
	UpdateParameter();
}
