#include "SupportEditor.h"
#include "MainWindow.h"

SupportEditor::SupportEditor(QWidget* parent) : QDialog(parent)
{
	//初始化数据
	setting = Settings::GetInstance();
	polyDataStorage = PolyDataStorage::GetInstance();
	//获取数据
	support = polyDataStorage->GetSupportStructure();
	slice = polyDataStorage->GetSupportSlice();
	//设置界面
	SetupUI();
}

SupportEditor::~SupportEditor()
{
}

void SupportEditor::reject()
{
	QDialog::reject();
}

void SupportEditor::viewSupportSlot()
{
	//support = polyDataStorage->GetSupportStructure();
	mapper->SetInputData(support);
	actorSupport->SetMapper(mapper);
	actorSupport->Modified();
	renderWindow->Render();
}

void SupportEditor::viewSliceSlot()
{
	//slice = polyDataStorage->GetSupportSlice();
	mapper->SetInputData(slice);
	actorSupport->SetMapper(mapper);
	actorSupport->Modified();
	renderWindow->Render();
}

void SupportEditor::deleteSlot()
{

}

void SupportEditor::resliceSlot()
{

}

void SupportEditor::SetupUI()
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//设置界面
	this->setMinimumSize(500, 500);
	this->setBaseSize(600, 500);
	//创建描述标签
	label = new QLabel(coder->toUnicode("支撑结构编辑"));
	//初始化场景
	SetupScene();
	vtkwidget = new QVTKOpenGLNativeWidget();
	vtkwidget->setMinimumSize(500, 400);
	vtkwidget->setRenderWindow(renderWindow);
	vtkwidget->interactor()->SetInteractorStyle(pick);
	//创建按钮
	viewSupportButton = new QPushButton(coder->toUnicode("显示支撑"));
	viewSupportButton->setToolTip(coder->toUnicode("显示生成的支撑结构"));
	deleteButton = new QPushButton(coder->toUnicode("删除选中的支撑结构"));
	viewSliceButton = new QPushButton(coder->toUnicode("显示切片"));
	viewSliceButton->setToolTip(coder->toUnicode("显示支撑结构的平面切片结果"));
	resliceButton = new QPushButton(coder->toUnicode("重新切片"));
	resliceButton->setToolTip(coder->toUnicode("对当前编辑后的支撑结构重新平面切片"));
	//设置布局
	QGridLayout* layout = new QGridLayout(this);
	layout->addWidget(label, 0, 0);
	layout->addWidget(vtkwidget, 1, 0);
	QHBoxLayout* hbox1 = new QHBoxLayout();
	hbox1->addWidget(viewSupportButton, 1);
	hbox1->addWidget(deleteButton, 1);
	layout->addLayout(hbox1, 2, 0);
	QHBoxLayout* hbox2 = new QHBoxLayout();
	hbox2->addWidget(viewSliceButton, 1);
	hbox2->addWidget(resliceButton, 1);
	layout->addLayout(hbox2, 3, 0);
	
	//绑定槽函数
	QObject::connect(viewSupportButton, SIGNAL(clicked()), this, SLOT(viewSupportSlot()));
	QObject::connect(viewSliceButton, SIGNAL(clicked()), this, SLOT(viewSliceSlot()));
	QObject::connect(deleteButton, SIGNAL(clicked()), this, SLOT(deleteSlot()));
	QObject::connect(resliceButton, SIGNAL(clicked()), this, SLOT(resliceButton()));

}

void SupportEditor::SetupScene()
{
	if (!support)
	{
		renderer = vtkRenderer::New();
		renderWindow = vtkGenericOpenGLRenderWindow::New();
		renderWindow->AddRenderer(renderer);
		return;
	}
	mapper = vtkPolyDataMapper::New();
	actorSupport = vtkActor::New();
	renderer = vtkRenderer::New();
	mapper->SetInputData(support);
	actorSupport->SetMapper(mapper);
	renderer->AddActor(actorSupport);
	renderer->SetBackground(1, 1, 1);
	renderer->SetUseSSAO(1);
	renderer->SetUseShadows(1);
	renderWindow = vtkGenericOpenGLRenderWindow::New();
	renderWindow->AddRenderer(renderer);
	//交互方式设置
	pick = vtkInteractorStyleRubberBandPick::New();

}
