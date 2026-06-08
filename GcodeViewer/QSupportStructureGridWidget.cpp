#include "QSupportStructureGridWidget.h"

QSupportStructureGridWidget::QSupportStructureGridWidget(QWidget *parent)
	: QWidget(parent)
{
	//-----界面布局设计-----
	QTextCodec* coder = QTextCodec::codecForName("GBK");

	interval = new QLabel(coder->toUnicode("网格间隔"));

	intervalSpinBox = new QDoubleSpinBox();
	intervalSpinBox->setDecimals(0);
	intervalSpinBox->setMinimum(1);
	intervalSpinBox->setMaximum(5);
	intervalSpinBox->setValue(2);
	intervalSpinBox->setSingleStep(1);

	curveThickness = new QLabel(coder->toUnicode("曲面层厚"));

	curveThicknessSpinBox = new QDoubleSpinBox();
	curveThicknessSpinBox->setDecimals(1);
	curveThicknessSpinBox->setMinimum(0.2);
	curveThicknessSpinBox->setMaximum(0.4);
	curveThicknessSpinBox->setValue(0.4);
	curveThicknessSpinBox->setSingleStep(0.1);

	planeThickness = new QLabel(coder->toUnicode("平面层厚"));

	planeThicknessSpinBox = new QDoubleSpinBox();
	planeThicknessSpinBox->setDecimals(1);
	planeThicknessSpinBox->setMinimum(0.2);
	planeThicknessSpinBox->setMaximum(0.4);
	planeThicknessSpinBox->setValue(0.2);
	planeThicknessSpinBox->setSingleStep(0.1);

	supportStep = new QLabel(coder->toUnicode("支撑结构垫高"));
	supportStepSpinBox = new QDoubleSpinBox();
	supportStepSpinBox->setDecimals(1);
	supportStepSpinBox->setMinimum(0);
	supportStepSpinBox->setMaximum(4);
	supportStepSpinBox->setValue(2);
	supportStepSpinBox->setSingleStep(0.1);

	boundaryCheck = new QCheckBox(coder->toUnicode("是否生成边缘支撑"));
	boundaryCheck->setChecked(true);

	QFormLayout* mainLayout = new QFormLayout(this);
	mainLayout->addRow(interval, intervalSpinBox);
	mainLayout->addRow(curveThickness, curveThicknessSpinBox);
	mainLayout->addRow(planeThickness, planeThicknessSpinBox);
	mainLayout->addRow(supportStep, supportStepSpinBox);
	mainLayout->addWidget(boundaryCheck);
	setLayout(mainLayout);

	//-----数据初始化-----
	setting = Settings::GetInstance();
	support = new SupportStructureGrid();
	slicer = new PlaneSlicer();

	//-----信号和槽连接-----
	QObject::connect(intervalSpinBox, SIGNAL(valueChanged(double)), this, SLOT(gridIntervalSlot(double)));
	QObject::connect(curveThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(gridCurveThicknessSlot(double)));
	QObject::connect(planeThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(gridPlaneThicknessSlot(double)));
	QObject::connect(boundaryCheck, SIGNAL(stateChanged(int)), this, SLOT(gridBoundaryCheckSlot(int)));
	
	//父窗口传数据
	QObject::connect(this, SIGNAL(sendPolyData(vtkPolyData*)), window(), SIGNAL(sendPolyData(vtkPolyData*)));

}

QSupportStructureGridWidget::~QSupportStructureGridWidget()
{}

void QSupportStructureGridWidget::gridIntervalSlot(double value)
{
	support->SetInterval(value);
}

void QSupportStructureGridWidget::gridCurveThicknessSlot(double value)
{
	setting->SetCurveThickness(value);
	support->SetCurveThickness(value);
}

void QSupportStructureGridWidget::gridPlaneThicknessSlot(double value)
{
	setting->SetPlaneThickness(value);
	slicer->SetLayerHeight(value);
}

void QSupportStructureGridWidget::gridBoundaryCheckSlot(int state)
{
	support->SetGenerateBoundarySupport(true);
}

void QSupportStructureGridWidget::gridSupportStepSlot(double value)
{
	setting->SetSupportStep(value);
	support->SetSupportStructureStep(value);
}

void QSupportStructureGridWidget::generateSupportSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	vtkPolyDataCollection* layers = polyDataStorage->GetCurveLayers();
	//生成支撑结构
	support->SetLayer(layers->GetNextItem());
	support->GenerateSupportStructure();
	//支撑结构平面切片
	slicer->Filter(support->GetSupportStructure());
	//保存切片路径信息
	polyDataStorage->SetPlaneData(slicer->GetPlanPaths());
	//发送模型数据给根窗口显示
	emit sendPolyData(slicer->GetWholeSlicePolyData(polyDataStorage->GetCurvePaths(), setting->GetSupportStep()));
	setting->SetEnableGcode(true);
}

void QSupportStructureGridWidget::UpdataParameter()
{
	curveThicknessSpinBox->setValue(setting->GetCurveThickness());
	planeThicknessSpinBox->setValue(setting->GetPlaneThickness());
}

void QSupportStructureGridWidget::paintEvent(QPaintEvent* event)
{
	UpdataParameter();
}