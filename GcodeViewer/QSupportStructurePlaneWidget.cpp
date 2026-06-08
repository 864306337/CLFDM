#include "QSupportStructurePlaneWidget.h"

QSupportStructurePlaneWidget::QSupportStructurePlaneWidget(QWidget *parent)
	: QWidget(parent)
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//-----界面布局设计-----
	interval = new QLabel(coder->toUnicode("墙壁间隔"));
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

	wallWidth = new QLabel(coder->toUnicode("墙壁宽度"));
	wallWidthSpinBox = new QDoubleSpinBox();
	wallWidthSpinBox->setDecimals(0);
	wallWidthSpinBox->setMinimum(1);
	wallWidthSpinBox->setMaximum(3);
	wallWidthSpinBox->setValue(1);
	wallWidthSpinBox->setSingleStep(1);

	boundaryCheck = new QCheckBox(coder->toUnicode("是否生成边缘支撑"));
	boundaryCheck->setChecked(true);

	orientedBox = new QComboBox();
	orientedBox->addItem(coder->toUnicode("Y轴方向"));
	orientedBox->addItem(coder->toUnicode("X轴方向"));

	supportStep = new QLabel(coder->toUnicode("支撑垫高"));
	supportStepSpinBox = new QDoubleSpinBox();
	supportStepSpinBox->setDecimals(1);
	supportStepSpinBox->setMinimum(0);
	supportStepSpinBox->setMaximum(4);
	supportStepSpinBox->setValue(2);
	supportStepSpinBox->setSingleStep(0.1);

	QFormLayout* mainLayout = new QFormLayout(this);
	mainLayout->addRow(interval, intervalSpinBox);
	mainLayout->addRow(curveThickness, curveThicknessSpinBox);
	mainLayout->addRow(planeThickness, planeThicknessSpinBox);
	mainLayout->addRow(supportStep, supportStepSpinBox);
	mainLayout->addRow(wallWidth, wallWidthSpinBox);
	mainLayout->addWidget(boundaryCheck);
	mainLayout->addRow(coder->toUnicode("墙壁支撑朝向"), orientedBox);
	setLayout(mainLayout);

	//-----数据初始化-----
	setting = Settings::GetInstance();
	support = new SupportStructurePlane();
	slicer = new PlaneSlicer();

	//-----连接信号和槽-----
	QObject::connect(intervalSpinBox, SIGNAL(valueChanged(double)), this, SLOT(planeIntervalSlot(double)));
	QObject::connect(curveThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(curveThicknessSlot(double)));
	QObject::connect(planeThicknessSpinBox, SIGNAL(valueChanged(double)), this, SLOT(planeThicknessSlot(double)));
	QObject::connect(wallWidthSpinBox, SIGNAL(valueChanged(double)), this, SLOT(wallWidthSlot(double)));
	QObject::connect(boundaryCheck, SIGNAL(stateChanged(int)), this, SLOT(generateBoundarySlot(int)));
	QObject::connect(orientedBox, SIGNAL(currentIndexChanged(int)), this, SLOT(supportOrientedSlot(int)));
	QObject::connect(supportStepSpinBox, SIGNAL(valueChanged(double)), this, SLOT(supportStepSlot(double)));
	//-----连接窗口polydata数据传递-----
	QObject::connect(this, SIGNAL(sendPolyData(vtkPolyData*)), window(), SIGNAL(sendPolyData(vtkPolyData*)));

}

QSupportStructurePlaneWidget::~QSupportStructurePlaneWidget()
{
}

void QSupportStructurePlaneWidget::planeIntervalSlot(double value)
{
	support->SetInterval(value);
}

void QSupportStructurePlaneWidget::curveThicknessSlot(double value)
{
	setting->SetCurveThickness(value);
	support->SetCurveThickness(value);
}

void QSupportStructurePlaneWidget::planeThicknessSlot(double value)
{
	setting->SetPlaneThickness(value);
	slicer->SetLayerHeight(value);
}

void QSupportStructurePlaneWidget::wallWidthSlot(double value)
{
	support->SetThickness(value);
	if (value == 1)
		support->SetGenerateSupportThickness(false);
	else
		support->SetGenerateSupportThickness(true);
}

void QSupportStructurePlaneWidget::generateBoundarySlot(int state)
{
	support->SetGenerateBoundarySupport(state);
}

void QSupportStructurePlaneWidget::supportOrientedSlot(int index)
{
	support->SetSupportOriented(index);
}

void QSupportStructurePlaneWidget::supportStepSlot(double value)
{
	setting->SetSupportStep(value);
	support->SetSupportStructureStep(value);
}

void QSupportStructurePlaneWidget::generateSupportSlot()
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

void QSupportStructurePlaneWidget::UpdataParameter()
{
	curveThicknessSpinBox->setValue(setting->GetCurveThickness());
	planeThicknessSpinBox->setValue(setting->GetPlaneThickness());
	supportStepSpinBox->setValue(setting->GetSupportStep());
}

void QSupportStructurePlaneWidget::paintEvent(QPaintEvent* event)
{
	UpdataParameter();
}
