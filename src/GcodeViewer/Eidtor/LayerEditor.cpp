#include "LayerEditor.h"

LayerEditor::LayerEditor(QWidget* parent) : QDialog(parent)
{
	//初始化数据
	setting = Settings::GetInstance();
	polyDataStorage = PolyDataStorage::GetInstance();
	//获取数据
	layers = polyDataStorage->GetCurveLayers();
	//设置界面
	SetupUI();
	
	
}

LayerEditor::~LayerEditor()
{

}

void LayerEditor::layerChangedSlot(int value)
{
	auto slider = qobject_cast<RangeSlider*>(sender());
	int lower = slider->GetLowerValue();
	int upper = slider->GetUpperValue();
	//清空现有Actor
	auto as = renderer->GetActors();
	as->InitTraversal();
	for (int i = 0; i < as->GetNumberOfItems(); i++)
	{
		renderer->RemoveActor(as->GetNextActor());
	}
	//重新加入新的Actor
	actors->InitTraversal();
	for (int i = 0; i < upper; i++)
	{
		auto a = actors->GetNextActor();
		if (i >= lower)
		{
			renderer->AddActor(a);
		}
	}
	renderer->Render();
}

void LayerEditor::singleLayerSlot(int value)
{
	//清空现有Actor
	auto as = renderer->GetActors();
	as->InitTraversal();
	for (int i = 0; i < as->GetNumberOfItems(); i++)
	{
		renderer->RemoveActor(as->GetNextActor());
	}
	//重新加入新的Actor
	actors->InitTraversal();
	for (int i = 0; i < value; i++)
	{
		auto a = actors->GetNextActor();
		if (i == value-1)
		{
			renderer->AddActor(a);
		}
	}
	renderer->Render();
}

void LayerEditor::SetupUI()
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//设置界面
	this->setMinimumSize(512, 512);
	this->setBaseSize(600, 500);
	//创建描述标签
	label = new QLabel(coder->toUnicode("切片编辑器"));
	//初始化场景
	SetupScene();
	//创建一个VTK窗口
	vtkwidget = new QVTKOpenGLNativeWidget();
	vtkwidget->setMinimumSize(500, 400);
	vtkwidget->setRenderWindow(renderWindow);
	//创建双滑块滑动条
	rangeSlider = new RangeSlider(Qt::Horizontal,RangeSlider::Option::DoubleHandles);
	int minumun = 0;
	int maximun = 0;
	if (!layers)
		maximun = 0;
	else
		maximun = layers->GetNumberOfItems();
	rangeSlider->SetMinimum(minumun);
	rangeSlider->SetMaximum(maximun);
	rangeSlider->SetLowerValue(minumun);
	rangeSlider->SetUpperValue(maximun);
	//创建层号标签
	layerLabel = new QLabel(coder->toUnicode("层号："));
	//创建层号标签盒
	lowwerBox = new QSpinBox();
	lowwerBox->setValue(minumun);
	lowwerBox->setMinimum(minumun);
	lowwerBox->setMaximum(maximun);
	upperBox = new QSpinBox();
	upperBox->setValue(maximun);
	upperBox->setMinimum(minumun);
	upperBox->setMaximum(maximun);
	//创建单层显示盒
	singleLayerBox = new QSpinBox();
	singleLayerBox->setValue(0);
	singleLayerBox->setMinimum(minumun);
	singleLayerBox->setMaximum(maximun);
	//调整布局
	QFormLayout* layout = new QFormLayout();
	layout->addRow(label);
	layout->addRow(vtkwidget);
	layout->addRow(layerLabel);
	layout->addRow(rangeSlider);
	layout->addRow(coder->toUnicode("低层："),lowwerBox);
	layout->addRow(coder->toUnicode("高层："), upperBox);
	layout->addRow(coder->toUnicode("单层："), singleLayerBox);
	this->setLayout(layout);

	//绑定槽函数
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), lowwerBox, SLOT(setValue(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), upperBox, SLOT(setValue(int)));
	QObject::connect(lowwerBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setLowerValue(int)));
	QObject::connect(upperBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setUpperValue(int)));
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(singleLayerBox, SIGNAL(valueChanged(int)), this, SLOT(singleLayerSlot(int)));
}

void LayerEditor::SetupScene()
{
	if (!layers)
	{
		renderer = vtkRenderer::New();
		renderWindow = vtkGenericOpenGLRenderWindow::New();
		renderWindow->AddRenderer(renderer);
		return;
	}
	layers->InitTraversal();
	actors = vtkActorCollection::New();
	actors->InitTraversal();
	renderer = vtkRenderer::New();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		Actor* actor = new Actor();
		actor->SetInput(layers->GetNextItem());
		actor->SetRandomColorOn();
		actors->AddItem(actor->GetActor());
		renderer->AddActor(actor->GetActor());
	}
	renderer->SetBackground(1, 1, 1);
	renderWindow = vtkGenericOpenGLRenderWindow::New();
	renderWindow->AddRenderer(renderer);

}
