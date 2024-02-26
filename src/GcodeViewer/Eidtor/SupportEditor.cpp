#include "SupportEditor.h"
#include "MainWindow.h"

SupportEditor::SupportEditor(QWidget* parent) : QDialog(parent)
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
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
	mapper->Delete();
	actorSupport->Delete();
	renderer->Delete();
	renderWindow->Delete();
	pick->Delete();

}

void SupportEditor::reject()
{
	Complete();
	QDialog::reject();
}

void SupportEditor::viewSupportSlot()
{
	mapper->SetInputData(support);
	actorSupport->SetMapper(mapper);
	actorSupport->Modified();
	renderWindow->Render();
}

void SupportEditor::viewSliceSlot()
{
	mapper->SetInputData(slice);
	actorSupport->SetMapper(mapper);
	actorSupport->Modified();
	renderWindow->Render();
}

void SupportEditor::deleteSlot()
{
	if(!support)
	{
		return;
	}
	vtkIdTypeArray* selectedCellIds = callback->GetSelectedCellIds();
	if (!selectedCellIds)
	{
		return;
	}
	if (selectedCellIds->GetNumberOfValues() == 0)
	{
		return;
	}
	for (int i = 0; i < selectedCellIds->GetNumberOfValues(); i++)
	{
		vtkIdType cellId = selectedCellIds->GetValue(i);
		support->DeleteCell(cellId);
	}
	support->RemoveDeletedCells();
	support->Modified();
	renderWindow->Render();
}

void SupportEditor::resliceSlot()
{
	if (!support)
	{
		return;
	}
	slicer->SetSettings(setting);
	slicer->Filter(support);
	slice = slicer->GetOutputData();
	
	
	viewSliceSlot();
}

void SupportEditor::Complete()
{
	//更新支撑结构模型和切片模型
	polyDataStorage->SetSupportStructure(support);
	polyDataStorage->SetSupportSlice(slice);
	//更新平面切片路径点信息数据
	if (slicer->GetLayers().size() > 0)
	{
		polyDataStorage->SetPlaneData(slicer->GetPlanPaths());
		vtkSmartPointer<vtkPolyData> result = slicer->GetWholeSlicePolyData(
			polyDataStorage->GetPolyDataVector(), setting->get <double>("支撑垫高"));
		polyDataStorage->Undo();
		polyDataStorage->Add(result);
	}
	MainWindow* mw = qobject_cast<MainWindow*>(this->parentWidget());
	mw->Render();
}

void SupportEditor::SetupUI()
{
	//加载样式表
	QFile qssFile(":/Style/styles/styleEditor.qss");
	QString qss;
	qssFile.open(QFile::ReadOnly);
	if (qssFile.isOpen())
	{
		qss = QLatin1String(qssFile.readAll());
		this->setStyleSheet(qss);
		qssFile.close();
	}

	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//设置界面
	this->setMaximumSize(600, 500);
	this->setMinimumSize(600, 500);
	this->setBaseSize(600, 500);
	//创建描述标签
	label = new QLabel(coder->toUnicode("支撑结构编辑(按R键切换 浏览模式 和 框选模式)"));
	label->setStyleSheet("font-weight: bold");
	//初始化场景
	SetupScene();
	vtkwidget = new QVTKOpenGLNativeWidget();
	vtkwidget->setMinimumSize(500, 400);
	vtkwidget->setRenderWindow(renderWindow);
	vtkwidget->interactor()->SetInteractorStyle(pick);
	vtkwidget->interactor()->SetPicker(picker);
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
	QObject::connect(resliceButton, SIGNAL(clicked()), this, SLOT(resliceSlot()));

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
	mapper->ScalarVisibilityOff();
	actorSupport->SetMapper(mapper);
	actorSupport->GetProperty()->SetColor(0, 1, 0);
	renderer->AddActor(actorSupport);
	renderer->SetBackground(1, 1, 1);
	renderWindow = vtkGenericOpenGLRenderWindow::New();
	renderWindow->AddRenderer(renderer);
	//交互方式设置
	pick = vtkInteractorStyleRubberBandPick::New();
	picker = vtkCellPicker::New();
	callback = vtkSmartPointer<vtkHightLightCallback>::New();
	callback->SetCurrentSupport(support);
	callback->SetRenderer(renderer);
	picker->AddObserver(vtkCommand::EndPickEvent, callback);
	//初始化切片器
	slicer = new PlaneSlicer();
}

void SupportEditor::vtkHightLightCallback::Execute(vtkObject* caller, unsigned long, void*)
{
	vtkCellPicker* cellPicker = static_cast<vtkCellPicker*>(caller);
	vtkIdType selectedCellId = cellPicker->GetCellId();
	vtkSmartPointer<vtkIdFilter> idFilter = vtkSmartPointer<vtkIdFilter>::New();
	idFilter->SetInputData(cur);
	idFilter->CellIdsOn();
	idFilter->SetCellIdsArrayName("CellIds");
	idFilter->Update();

	vtkSmartPointer<vtkPolyDataConnectivityFilter> connectivity = vtkSmartPointer<vtkPolyDataConnectivityFilter>::New();
	connectivity->SetInputConnection(idFilter->GetOutputPort());
	connectivity->SetExtractionModeToCellSeededRegions();
	connectivity->AddSeed(selectedCellId);
	connectivity->Update();

	vtkSmartPointer<vtkPolyData> selectedRegion = connectivity->GetOutput();
	ids = dynamic_cast<vtkIdTypeArray*>(selectedRegion->GetCellData()->GetArray("CellIds"));
	submapper->SetInputConnection(connectivity->GetOutputPort());
	submapper->ScalarVisibilityOff();
	subactor->GetProperty()->SetColor(1, 0, 0);
	r->AddActor(subactor);
}

void SupportEditor::vtkHightLightCallback::SetCurrentSupport(vtkPolyData* input)
{
	cur = input;
}

void SupportEditor::vtkHightLightCallback::SetRenderer(vtkRenderer* input)
{
	r = input;
	submapper = vtkSmartPointer<vtkDataSetMapper>::New();
	subactor = vtkSmartPointer<vtkActor>::New();
	subactor->SetMapper(submapper);
}

vtkSmartPointer<vtkIdTypeArray> SupportEditor::vtkHightLightCallback::GetSelectedCellIds()
{
	return ids;
}