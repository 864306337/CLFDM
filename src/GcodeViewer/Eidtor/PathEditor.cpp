#include "PathEditor.h"
#include "MainWindow.h"
#include <QDebug>

PathEditor::PathEditor(QWidget* parent) : QDialog(parent)
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
	//初始化数据
	setting = Settings::GetInstance();
	polyDataStorage = PolyDataStorage::GetInstance();
	//获取数据
	paths = polyDataStorage->GetCurvePaths();
	//设置界面
	SetupUI();
}

PathEditor::~PathEditor()
{
	actors->Delete();
	renderer->Delete();
	renderWindow->Delete();
	pick->Delete();
	picker->Delete();
}

void PathEditor::reject()
{
	Complete();
	QDialog::reject();
}

void PathEditor::layerChangedSlot(int value)
{
	auto slider = qobject_cast<RangeSlider*>(sender());
	int lower = slider->GetLowerValue();
	int upper = slider->GetUpperValue();
	renderer->RemoveAllViewProps();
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
	renderWindow->Render();
}

void PathEditor::singleLayerSlot(int value)
{
	curId = value - 1;
	//清空现有Actor
	renderer->RemoveAllViewProps();
	renderWindow->Render();
	//重新加入新的Actor
	actors->InitTraversal();
	for (int i = 0; i < value; i++)
	{
		auto a = actors->GetNextActor();
		auto p = paths[i];
		if (i == value - 1)
		{
			renderer->AddActor(a);
			callback->SetCurrentPath(p);
			curPath = p;
		}
	}
	renderWindow->Render();
}

void PathEditor::Complete()
{
	polyDataStorage->Add(paths);
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	for (int i = 0; i < paths.size(); i++)
	{
		append->AddInputData(paths[i]);
	}
	append->Update();
	//数据缓存应该退一个再进去
	polyDataStorage->Undo();
	polyDataStorage->Add(append->GetOutput());
	MainWindow* mw = qobject_cast<MainWindow*>(this->parentWidget());
	mw->Render();
}

void PathEditor::deleteSlot()
{
	if (!curPath)
	{
		return;
	}
	//提取框选的顶点id
	vtkIdType selected = callback->GetSelectedPointId();
	if (selected == -1 || deletedPointIds.count(selected) > 0)
	{
		return;
	}
	deletedPointIds.insert(selected);
	//提取顶点
	curPath->BuildLinks();
	vtkSmartPointer<vtkIdList> cellList = vtkSmartPointer<vtkIdList>::New();
	curPath->GetPointCells(selected, cellList);
	//记录相邻顶点
	set<vtkIdType> neiPoints;	
	//删除相邻连线
	for (int i = 0; i < cellList->GetNumberOfIds(); i++)
	{
		vtkIdType cellId = cellList->GetId(i);
		vtkSmartPointer<vtkIdList> neiPointIds = vtkSmartPointer<vtkIdList>::New();
		curPath->GetCellPoints(cellId, neiPointIds);
		neiPoints.emplace(neiPointIds->GetId(0));
		neiPoints.emplace(neiPointIds->GetId(1));
		curPath->DeleteCell(cellId);
	}
	//刷新数据
	ReflashPrintPaths(selected);
	curPath->DeletePoint(selected);
	curPath->RemoveDeletedCells();
	curPath->Modified();
	//根据邻居点新增连线
	neiPoints.erase(selected);
	if (neiPoints.size() > 1)
	{
		vtkIdType preId;
		vtkIdType nextId;
		int index = 0;
		for (auto iter = neiPoints.begin(); iter != neiPoints.end(); iter++)
		{
			if (index == 0)
			{
				preId = (*iter);
				index++;
			}
			else
			{
				nextId = (*iter);
			}
		}
		vtkIdType newCellPoints[2] = { preId,nextId };
		curPath->InsertNextCell(VTK_POLY_LINE, 2, newCellPoints);
		curPath->Modified();
	}
	renderWindow->Render();
}

void PathEditor::deleteOnlySlot()
{
	if (!curPath)
	{
		return;
	}
	//提取框选的顶点id
	vtkIdType selected = callback->GetSelectedPointId();
	if (selected == -1 || deletedPointIds.count(selected) > 0)
	{
		return;
	}
	deletedPointIds.insert(selected);
	//提取顶点
	curPath->BuildLinks();
	vtkSmartPointer<vtkIdList> cellList = vtkSmartPointer<vtkIdList>::New();
	curPath->GetPointCells(selected, cellList);
	//删除cell
	for (int i = 0; i < cellList->GetNumberOfIds(); i++)
	{
		curPath->DeleteCell(cellList->GetId(i));
	}
	//删除顶点
	ReflashPrintPaths(selected);
	curPath->DeletePoint(selected);
	curPath->RemoveDeletedCells();
	curPath->Modified();
	renderWindow->Render();
}

void PathEditor::insertSlot()
{
}

void PathEditor::SetupUI()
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
	this->setMaximumSize(700, 700);
	this->setMinimumSize(600, 600);
	this->setBaseSize(600, 600);
	//创建描述标签
	label = new QLabel(coder->toUnicode("路径编辑器(按R键切换 浏览模式 和 框选模式)"));
	label->setStyleSheet("font-weight: bold");
	//初始化场景
	SetupScene();
	//创建一个VTK显示窗口
	vtkwidget = new QVTKOpenGLNativeWidget();
	vtkwidget->setMinimumSize(500, 400);
	vtkwidget->setRenderWindow(renderWindow);
	vtkwidget->interactor()->SetInteractorStyle(pick);
	vtkwidget->interactor()->SetPicker(picker);
	//创建双滑块滑动条
	rangeSlider = new RangeSlider(Qt::Horizontal, RangeSlider::Option::DoubleHandles);
	int minumun = 0;
	int maximun = 0;
	if (paths.size() == 0)
		maximun = 0;
	else
		maximun = paths.size();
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
	singleLayerBox->setValue(curId);
	singleLayerBox->setMinimum(minumun);
	singleLayerBox->setMaximum(maximun);
	//创建删除面片按钮
	deleteButton = new QPushButton(coder->toUnicode("删除路径点"));
	deleteButton->setToolTip(coder->toUnicode("删除顶点后自动连接相邻顶点"));
	deleteOnlyButton = new QPushButton(coder->toUnicode("仅删除路径点"));
	deleteOnlyButton->setToolTip(coder->toUnicode("仅删除顶点，将留下空缺"));
	insertButton = new QPushButton(coder->toUnicode("插入新路径点"));
	deleteButton->setToolTip(coder->toUnicode("在路径中加入新的路径点"));
	//调整布局
	QGridLayout* layout = new QGridLayout(this);
	layout->addWidget(label, 0, 0);
	layout->addWidget(vtkwidget, 1, 0);
	layout->addWidget(layerLabel, 2, 0);
	layout->addWidget(rangeSlider, 3, 0);
	QHBoxLayout* hbox1 = new QHBoxLayout();
	hbox1->addWidget(new QLabel(coder->toUnicode("低层：")), 1);
	hbox1->addWidget(lowwerBox, 1);
	hbox1->addSpacing(2);
	layout->addLayout(hbox1, 4, 0);
	QHBoxLayout* hbox2 = new QHBoxLayout();
	hbox2->addWidget(new QLabel(coder->toUnicode("高层：")), 1);
	hbox2->addWidget(upperBox, 1);
	hbox2->addSpacing(2);
	layout->addLayout(hbox2, 5, 0);
	QHBoxLayout* hbox3 = new QHBoxLayout();
	hbox3->addWidget(new QLabel(coder->toUnicode("指定层：")), 1);
	hbox3->addWidget(singleLayerBox, 1);
	hbox3->addSpacing(2);
	layout->addLayout(hbox3, 6, 0);
	QHBoxLayout* hbox4 = new QHBoxLayout();
	hbox4->addWidget(deleteButton, 1);
	hbox4->addWidget(deleteOnlyButton, 1);
	//hbox4->addWidget(insertButton, 1);
	layout->addLayout(hbox4, 7, 0);
	
	//绑定槽函数
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), lowwerBox, SLOT(setValue(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), upperBox, SLOT(setValue(int)));
	QObject::connect(lowwerBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setLowerValue(int)));
	QObject::connect(upperBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setUpperValue(int)));
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(singleLayerBox, SIGNAL(valueChanged(int)), this, SLOT(singleLayerSlot(int)));
	QObject::connect(deleteButton, SIGNAL(clicked()), this, SLOT(deleteSlot()));
	QObject::connect(deleteOnlyButton, SIGNAL(clicked()), this, SLOT(deleteOnlySlot()));
	QObject::connect(insertButton, SIGNAL(clicked()), this, SLOT(insertSlot()));
}

void PathEditor::SetupScene()
{
	if (paths.size() == 0)
	{
		renderer = vtkRenderer::New();
		renderWindow = vtkGenericOpenGLRenderWindow::New();
		renderWindow->AddRenderer(renderer);
		return;
	}
	actors = vtkActorCollection::New();
	actors->InitTraversal();
	renderer = vtkRenderer::New();
	for (int i = 0; i < paths.size(); i++)
	{
		Actor* actor = new Actor();
		actor->SetInput(paths[i]);
		actor->SetColor(0, 0, 1);
		actors->AddItem(actor->GetActor());
		renderer->AddActor(actor->GetActor());
	}
	renderer->SetBackground(1, 1, 1);
	renderWindow = vtkGenericOpenGLRenderWindow::New();
	renderWindow->AddRenderer(renderer);

	pick = vtkInteractorStyleRubberBandPick::New();
	picker = vtkPointPicker::New();
	callback = vtkSmartPointer<vtkHightLightCallback>::New();
	callback->SetCurrentPath(paths[0]);
	callback->SetRenderer(renderer);
	picker->AddObserver(vtkCommand::EndPickEvent, callback);
	
}

void PathEditor::ReflashPrintPaths(vtkIdType pid)
{
	//取出当前层的路径信息
	polyDataStorage = PolyDataStorage::GetInstance();
	Path path = polyDataStorage->GetCurveData().at(curId);
	//取出顶点坐标
	double p[3];
	curPath->GetPoint(pid, p);
	//遍历路径点信息，找到相同坐标后剔除该顶点
	for (auto iter = path.begin(); iter != path.end(); iter++)
	{
		//取出路径点坐标做比较
		double* q = iter->corrdinate;
		if (p[0] == q[0] && p[1] == q[1] && p[2] == q[2])
		{
			path.erase(iter);
			qDebug() << "find path node and deleted";
			break;
		}
	}
	//更新数据
	Paths paths = polyDataStorage->GetCurveData();
	paths[curId] = path;
	polyDataStorage->SetCurveData(paths);
}

void PathEditor::vtkHightLightCallback::Execute(vtkObject* caller, unsigned long, void*)
{
	vtkPointPicker* pointPicker = static_cast<vtkPointPicker*>(caller);
	//获取拾取的顶点坐标
	pointId = pointPicker->GetPointId();
	//获取拾取的坐标
	double p[3];
	cur->GetPoint(pointId, p);
	//渲染该点球体
	vtkSmartPointer<vtkSphereSource> selectedPoint = vtkSmartPointer<vtkSphereSource>::New();
	selectedPoint->SetCenter(p);
	selectedPoint->SetRadius(0.1);
	selectedPoint->SetPhiResolution(12);
	selectedPoint->SetThetaResolution(12);
	selectedPoint->Update();

	mapper->SetInputConnection(selectedPoint->GetOutputPort());
	mapper->ScalarVisibilityOff();

	actor->GetProperty()->SetColor(1, 0, 0);
	
	r->AddActor(actor);
}

void PathEditor::vtkHightLightCallback::SetRenderer(vtkRenderer* input)
{
	r = input;
	mapper = vtkSmartPointer<vtkDataSetMapper>::New();
	actor = vtkSmartPointer<vtkActor>::New();
	actor->SetMapper(mapper);
}

vtkIdType PathEditor::vtkHightLightCallback::GetSelectedPointId()
{
	return pointId;
}

void PathEditor::vtkHightLightCallback::SetCurrentPath(vtkPolyData* p)
{
	cur = p;
}