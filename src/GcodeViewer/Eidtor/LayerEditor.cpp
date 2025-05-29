#include "LayerEditor.h"
#include "MainWindow.h"
#include "PathEditor.h"
#include "OffsetFilter.h"
#include <vtkFeatureEdges.h>
#include <vtkPolyDataConnectivityFilter.h>


LayerEditor::LayerEditor(QWidget* parent) : QDialog(parent)
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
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
	actors->Delete();
	renderer->Delete();
	renderWindow->Delete();
	pick->Delete();
	picker->Delete();
}

void LayerEditor::reject()
{
	if (!Verify())
	{
		return;
	}
	Complete();
	QDialog::reject();
}

void LayerEditor::layerChangedSlot(int value)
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

void LayerEditor::singleLayerSlot(int value)
{
	curId = value - 1;
	//清空现有Actor
	renderer->RemoveAllViewProps();
	renderWindow->Render();
	//重新加入新的Actor
	actors->InitTraversal();
	layers->InitTraversal();
	for (int i = 0; i < value; i++)
	{
		auto a = actors->GetNextActor();
		auto l = layers->GetNextItem();
		if (i == value-1)
		{
			renderer->AddActor(a);
			callback->SetCurrentLayer(l);
			curLayer = l;
		}
	}
	renderWindow->Render();
}

void LayerEditor::deleteSlot()
{
	if (!curLayer)
		return;
	//提取框选的面片ID
	curLayer->BuildLinks();
	auto ids = callback->GetSelectedIds();
	if (!ids)
	{
		return;
	}
	for (int i = 0; i < ids->GetNumberOfValues(); i++)
	{
		//提取id
		vtkIdType id = ids->GetValue(i);
		//删除面片
		curLayer->DeleteCell(id);
	}
	curLayer->RemoveDeletedCells();
	curLayer->Modified();
	//刷新渲染器
	renderWindow->Render();
}

void LayerEditor::fillHoleSlot()
{
	if (!curLayer)
		return;
	vtkSmartPointer<vtkFillHolesFilter> fillHole = vtkSmartPointer<vtkFillHolesFilter>::New();
	fillHole->SetInputData(curLayer);
	fillHole->SetHoleSize(20);
	fillHole->Update();
	//替换原来的层片
	curLayer->SetPoints(fillHole->GetOutput()->GetPoints());
	curLayer->SetPolys(fillHole->GetOutput()->GetPolys());
	curLayer->Modified();
	//刷新窗口
	renderWindow->Render();
}

void LayerEditor::smoothSlot()
{
	if (!curLayer)
		return;
	//vtkSmartPointer<vtkSmoothPolyDataFilter> smooth = vtkSmartPointer<vtkSmoothPolyDataFilter>::New();
	//smooth->SetInputData(curLayer);
	//smooth->SetBoundarySmoothing(false);
	//smooth->SetNumberOfIterations(5);
	//smooth->Update();
	////替换原来的层片
	//curLayer->SetPoints(smooth->GetOutput()->GetPoints());
	//curLayer->SetPolys(smooth->GetOutput()->GetPolys());
	//curLayer->Modified();
	
	layers->InitTraversal();
	vtkPolyData* l;
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		l = layers->GetNextItem();
	}

	OffsetFilter* offset = new OffsetFilter();
	offset->SetThickness(setting->get<double>("曲面层厚"));
	offset->OffsetSurfaceUpward(l);
	auto newl = offset->GetUpwardData();

	vtkSmartPointer<vtkDoubleArray> thicknessField = vtkSmartPointer<vtkDoubleArray>::New();
	thicknessField->SetNumberOfTuples(newl->GetNumberOfPoints());
	thicknessField->SetNumberOfComponents(1);
	thicknessField->FillValue(setting->get<double>("曲面层厚"));
	thicknessField->SetName("Thickness");
	newl->GetPointData()->SetScalars(thicknessField);

	layers->AddItem(newl);
	layers->Modified();

	//刷新窗口
	renderWindow->Render();
}

void LayerEditor::removeSlot()
{
	if (!curLayer)
		return;
	layers->RemoveItem(this->curId);
	layers->Modified();
	curLayer->Delete();
	qDebug() << "剩余层数:" << layers->GetNumberOfItems() ;
	//刷新渲染器
	renderWindow->Render();
}

void LayerEditor::SetupUI()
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
	label = new QLabel(coder->toUnicode("切片编辑器(按R键切换 浏览模式 和 框选模式)"));
	label->setStyleSheet("font-weight: bold");
	//初始化场景
	SetupScene();
	//创建一个VTK窗口
	vtkwidget = new QVTKOpenGLNativeWidget();
	vtkwidget->setMinimumSize(500, 400);
	vtkwidget->setRenderWindow(renderWindow);
	vtkwidget->interactor()->SetInteractorStyle(pick);
	vtkwidget->interactor()->SetPicker(picker);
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
	singleLayerBox->setValue(curId);
	singleLayerBox->setMinimum(minumun);
	singleLayerBox->setMaximum(maximun);
	//创建删除面片按钮
	deleteButton = new QPushButton(coder->toUnicode("删除面片"));
	//创建填孔按钮
	fillHoleButton = new QPushButton(coder->toUnicode("表面填孔"));
	//创建平滑按钮
	smoothButton = new QPushButton(coder->toUnicode("增加层片"));
	//创建移除按钮
	removeButton = new QPushButton(coder->toUnicode("移除层片"));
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
	hbox4->addWidget(fillHoleButton, 1);
	hbox4->addWidget(smoothButton, 1);
	hbox4->addWidget(removeButton, 1);
	layout->addLayout(hbox4, 7, 0);
	//this->setLayout(layout);

	//绑定槽函数
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), lowwerBox, SLOT(setValue(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), upperBox, SLOT(setValue(int)));
	QObject::connect(lowwerBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setLowerValue(int)));
	QObject::connect(upperBox, SIGNAL(valueChanged(int)), rangeSlider, SLOT(setUpperValue(int)));
	QObject::connect(rangeSlider, SIGNAL(lowerValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(rangeSlider, SIGNAL(upperValueChanged(int)), this, SLOT(layerChangedSlot(int)));
	QObject::connect(singleLayerBox, SIGNAL(valueChanged(int)), this, SLOT(singleLayerSlot(int)));
	QObject::connect(deleteButton, SIGNAL(clicked()), this, SLOT(deleteSlot()));
	QObject::connect(fillHoleButton, SIGNAL(clicked()), this, SLOT(fillHoleSlot()));
	QObject::connect(smoothButton, SIGNAL(clicked()), this, SLOT(smoothSlot()));
	QObject::connect(removeButton, SIGNAL(clicked()), this, SLOT(removeSlot()));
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

	pick = vtkInteractorStyleRubberBandPick::New();
	picker = vtkAreaPicker::New();
	callback = vtkSmartPointer<vtkHightLightCallback>::New();
	layers->InitTraversal();
	callback->SetCurrentLayer(layers->GetNextItem());
	callback->SetRenderer(renderer);
	picker->AddObserver(vtkCommand::EndPickEvent, callback);
}

void LayerEditor::Complete()
{
	polyDataStorage->Add(layers);
	polyDataStorage->SetCurveLayers(layers);
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	layers->InitTraversal();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		append->AddInputData(layers->GetNextItem());
	}
	append->Update();
	polyDataStorage->Undo();
	polyDataStorage->Add(append->GetOutput());
	MainWindow* mw = qobject_cast<MainWindow*>(this->parentWidget());
	mw->Render();
}

bool LayerEditor::Verify()
{
	bool isWrong = false;
	QString text;
	layers->InitTraversal();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		vtkPolyData* layer = layers->GetNextItem();
		//检查数据是否为空
		if (layer == nullptr)
		{
			isWrong = true;
			text = QString::fromLocal8Bit("存在切片为空，是否继续？");
		}
		//检查layer的面片数量或者顶点数量是否为0
		else if (layer->GetNumberOfPoints() == 0 || layer->GetNumberOfCells() == 0)
		{
			isWrong = true;
			text = QString::fromLocal8Bit("存在切片没有顶点或者三角面数据，是否继续？");
		}
		//检查边界数量是否不等于1(无边界或者出现孔洞)
		else
		{
			vtkNew<vtkFeatureEdges> feature;
			feature->SetInputData(layer);
			feature->SetBoundaryEdges(true);
			feature->SetFeatureEdges(false);
			feature->SetManifoldEdges(false);
			feature->SetNonManifoldEdges(false);

			vtkNew<vtkPolyDataConnectivityFilter> connectivity;
			connectivity->SetInputConnection(feature->GetOutputPort());
			connectivity->SetExtractionModeToAllRegions();
			connectivity->Update();

			if (connectivity->GetNumberOfExtractedRegions() != 1)
			{
				isWrong = true;
				text = QString::fromLocal8Bit("存在切片出现孔洞，可能会导致路径规划出错，是否继续？");
			}
		}
	}
	if (isWrong)
	{
		auto button = QMessageBox::warning(this, "Warning", text, QMessageBox::Yes, QMessageBox::No);
		switch (button)
		{
		case QMessageBox::Yes:
			return true;
			break;
		case QMessageBox::No:
			return false;
			break;
		default:
			return false;
			break;
		}
	}
	return true;
}

void LayerEditor::vtkHightLightCallback::Execute(vtkObject* caller, unsigned long, void*)
{
	vtkAreaPicker* areaPicker = static_cast<vtkAreaPicker*>(caller);
	//切割区域
	vtkPlanes* frustum = areaPicker->GetFrustum();
	//提前标记id
	vtkSmartPointer<vtkIdFilter> idFilter = vtkSmartPointer<vtkIdFilter>::New();
	idFilter->SetInputData(cur);
	idFilter->SetCellIdsArrayName("OriginalCellId");
	idFilter->Update();
	vtkNew<vtkExtractPolyDataGeometry> extractPolyDataGeometry;
	extractPolyDataGeometry->SetInputConnection(idFilter->GetOutputPort());
	extractPolyDataGeometry->SetImplicitFunction(frustum);
	extractPolyDataGeometry->Update();
	//把面片ID号提取出来，输出给编辑器用于删除面片
	ids = dynamic_cast<vtkIdTypeArray*>(extractPolyDataGeometry->GetOutput()->GetCellData()->GetArray("OriginalCellId"));
	//更新框选部分
	mapper->SetInputConnection(extractPolyDataGeometry->GetOutputPort());
	mapper->ScalarVisibilityOff();

	actor->GetProperty()->SetColor(1, 0, 0);
	actor->GetProperty()->SetPointSize(5);
	actor->GetProperty()->SetRepresentationToWireframe();
	
	r->AddActor(actor);
}

void LayerEditor::vtkHightLightCallback::SetCurrentLayer(vtkPolyData* l)
{
	cur = l;
}

void LayerEditor::vtkHightLightCallback::SetRenderer(vtkRenderer* input)
{
	r = input;
	mapper = vtkSmartPointer<vtkDataSetMapper>::New();
	actor = vtkSmartPointer<vtkActor>::New();
	actor->SetMapper(mapper);
}

vtkIdTypeArray* LayerEditor::vtkHightLightCallback::GetSelectedIds()
{
	return ids;
}
