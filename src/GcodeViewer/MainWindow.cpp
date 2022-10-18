#include "MainWindow.h"

#include "QToolKit.h"

MainWindow::MainWindow(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindow())
{
	setting = Settings::GetInstance();
	toolkitManager = ToolKitManager::GetInstance();
	coder = QTextCodec::codecForName("GBK");

	/*********************** 生成UI界面 *********************************/
	ui->setupUi(this);

	//ui->displayFrame->setStyleSheet("QWidget{background:#ff0000;}QWidget:hover{background:#00ff00;}");
	//ui->statusFrame->setStyleSheet("QWidget{background:#ff0000;}QWidget:hover{background:#00ff00;}");
	//ui->gridLayout->setColumnStretch(0, 6);
	//ui->gridLayout->setColumnStretch(1, 4);
	//ui->gridLayout->setRowStretch(0, 9);
	//ui->gridLayout->setRowStretch(1, 1);

	/*********************** 3D显示区部分 *******************************/
	qvtkWidget = new QVTKOpenGLNativeWidget(); 
	qvtkWidget->setMinimumSize(600, 400);
	renderWindow = new RenderWindow();
	qvtkWidget->setRenderWindow(renderWindow->Get());
	QGridLayout* displayGrid = new QGridLayout(ui->displayFrame);
	displayGrid->addWidget(qvtkWidget);  
	ui->displayFrame->setLayout(displayGrid);
	InitRenderWindow();

	/********************** 配置栏部分 *******************************/
	mainTabWidget = ui->controlWidget;

	/********************** 输出栏部分 ******************************/
	ui->plainTextEdit_main_outputZone->appendPlainText("Hello Wold!");

	/********************** 进度条栏 *******************************/
	// 显示进度
	ui->progressBar_main->setValue(0);  // 初始设置为 0


	/********************* 状态显示栏 ******************************/
	// 固定状态栏高度
	ui->statusBar->setFixedHeight(25);

	// 去掉状态栏右下角的三角
	ui->statusBar->setSizeGripEnabled(false);

	// 显示永久消息
	QLabel* labTitle = new QLabel;
	labTitle->setText("JHL 3D Printing Team");
	ui->statusBar->addPermanentWidget(labTitle);
	
	// 显示临时消息
	ui->statusBar->showMessage("Hello World", 5000);

	//---------------------连接QAction和槽函数-------------------
	ConnectActionAndSlot();

}

MainWindow::~MainWindow()
{
	delete ui;
}

// MainWindow 初始化过程


void MainWindow::rotateSlot()
{
	QToolKit* rotateTool = new QToolKit(this, "RotateTool");
	rotateTool->show();
}

void MainWindow::translateSlot()
{
	QToolKit* translateTool = new QToolKit(this, "TranslateTool");
	translateTool->show();
	Render();
}

void MainWindow::scaleSlot()
{
	QToolKit* scaleTool = new QToolKit(this, "ScaleTool");
	scaleTool->show();
}

void MainWindow::Render(int tag)
{
	polyDataStorage = PolyDataStorage::GetInstance();
	Window* win = new Window();
	Actor* actor = new Actor();
	actor->SetInput(polyDataStorage->Get());
	actor->SetRandomColorOn();
	win->AddActor(actor->GetActor());
	win->DisplayCoordinateSystem(true);
	win->DisplayPrintPlatform();
	win->SetBackgroundColor(1, 1, 1);

	renderWindow->Init();
	renderWindow->Add(win->GetRenderer());
}

void MainWindow::newProjectSlot()
{
}


void MainWindow::clearPlatformSlot()
{
	this->InitRenderWindow();
	setting->SetAllFlagEnable(false);
}

void MainWindow::frontViewSlot()
{
	renderWindow->FrontView();
}

void MainWindow::leftViewSlot()
{
	renderWindow->LeftView();
}

void MainWindow::topViewSlot()
{
	renderWindow->TopView();
}

void MainWindow::resetViewSlot()
{
	renderWindow->ResetView();
}

void MainWindow::displaySurfaceSlot()
{
	renderWindow->DisplaySurface();
}

void MainWindow::displayWireframeSlot()
{
	renderWindow->DisplayWireframe();
}

void MainWindow::controlFunctionSlot()
{

}

void MainWindow::processStateSlot()
{

}

void MainWindow::setParameterSlot()
{

}

void MainWindow::saveParameterSlot()
{

}

void MainWindow::loadParameterSlot()
{

}

void MainWindow::aboutSlot()
{
	
}

void MainWindow::editLayerSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	if (!polyDataStorage->GetCurveLayers())
	{
		QMessageBox::warning(this, "Warning",coder->toUnicode("请先执行曲面切片"));
		return;
	}
	LayerEditor* layerEditor = new LayerEditor(this);
	layerEditor->show();
}


void MainWindow::ConnectActionAndSlot()
{
	//连接工具栏
	QObject::connect(ui->actionNewProject, SIGNAL(triggered()), this, SLOT(newProjectSlot()));
	QObject::connect(ui->actionOpen_File, SIGNAL(triggered()), this, SLOT(openFileSlot()));
	QObject::connect(ui->actionCurrentFile, SIGNAL(triggered()), this, SLOT(currentFileSlot()));
	QObject::connect(ui->actionSavaProject, SIGNAL(triggered()), this, SLOT(saveProjectSlot()));
	QObject::connect(ui->actionUndo, SIGNAL(triggered()), this, SLOT(undoSlot()));
	QObject::connect(ui->actionRedo, SIGNAL(triggered()), this, SLOT(redoSlot()));
	QObject::connect(ui->actionReload, SIGNAL(triggered()), this, SLOT(reloadSlot()));
	QObject::connect(ui->actionRotate, SIGNAL(triggered()), this, SLOT(rotateSlot()));
	QObject::connect(ui->actionTranslate, SIGNAL(triggered()), this, SLOT(translateSlot()));
	QObject::connect(ui->actionScale, SIGNAL(triggered()), this, SLOT(scaleSlot()));
	QObject::connect(ui->actionClear, SIGNAL(triggered()), this, SLOT(clearPlatformSlot()));
	QObject::connect(ui->actionFrontView, SIGNAL(triggered()), this, SLOT(frontViewSlot()));
	QObject::connect(ui->actionLeftView, SIGNAL(triggered()), this, SLOT(leftViewSlot()));
	QObject::connect(ui->actionTopView, SIGNAL(triggered()), this, SLOT(topViewSlot()));
	QObject::connect(ui->actionResetView, SIGNAL(triggered()), this, SLOT(resetViewSlot()));
	QObject::connect(ui->actionDisplayFace, SIGNAL(triggered()), this, SLOT(displaySurfaceSlot()));
	QObject::connect(ui->actionDisplayWireFrame, SIGNAL(triggered()), this, SLOT(displayWireframeSlot()));
	QObject::connect(ui->actionControlFunction, SIGNAL(triggered()), this, SLOT(controlFunctionSlot()));
	QObject::connect(ui->actionProcessState, SIGNAL(triggered()), this, SLOT(processStateSlot()));
	QObject::connect(ui->actionParameterSetting, SIGNAL(triggered()), this, SLOT(setParameterSlot()));
	QObject::connect(ui->actionSaveParameter, SIGNAL(triggered()), this, SLOT(saveParameterSlot()));
	QObject::connect(ui->actionLoadParameter, SIGNAL(triggered()), this, SLOT(loadParameterSlot()));
	QObject::connect(ui->actionAbout, SIGNAL(triggered()), this, SLOT(aboutSlot()));
	QObject::connect(ui->actionEditLayer, SIGNAL(triggered()), this, SLOT(editLayerSlot()));
}

void MainWindow::InitRenderWindow()
{
	Window *win = new Window();
	win->SetBackgroundColor(1, 1, 1);
	win->DisplayPrintPlatform();
	win->DisplayCoordinateSystem(true);
	////窗口渲染
	renderWindow->Init();
	renderWindow->Add(win->GetRenderer());
}

void MainWindow::ReloadMesh()
{
	polyDataStorage = PolyDataStorage::GetInstance();

	Actor* actor = new Actor();
	actor->SetInput(polyDataStorage->Get(0));
	actor->SetRandomColorOn();

	Window* win = new Window();
	win->AddActor(actor->GetActor());
	win->DisplayCoordinateSystem(true);
	win->DisplayPrintPlatform();
	win->SetBackgroundColor(1, 1, 1);

	renderWindow->Init();
	renderWindow->Add(win->GetRenderer());
}

void MainWindow::UpdateWidgetEnable()
{
	//工具控件
	ui->actionRotate->setEnabled((setting->GetEnableToolkit()));
	ui->actionScale->setEnabled(setting->GetEnableToolkit());
	ui->actionTranslate->setEnabled(setting->GetEnableToolkit());
	ui->actionReload->setEnabled(setting->GetEnableToolkit());

}

void MainWindow::paintEvent(QPaintEvent* event)
{
	UpdateWidgetEnable();
}

void MainWindow::openFileSlot()
{
	
	QString filename = QFileDialog::getOpenFileName(this, tr("Open File"), "D:/", tr("Model(*.stl;*.obj;*.ply);;All File(*.*)"));
	QFileInfo fileInfo(filename);
	if (filename.isEmpty())
	{
		QMessageBox::warning(this, "Warning!", "Failed to open stl file");
	}
	else
	{
		QString fileSuffix = fileInfo.suffix();

		if (fileSuffix == "stl")
		{
			STLReader* reader = new STLReader(filename.toStdString());
			reader->read();

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->SetEnableToolkit(true);
			setting->SetEnableSlicer(true);
		}
		else if (fileSuffix == "obj")
		{
			OBJReader* reader = new OBJReader(filename.toStdString());
			reader->read();

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->SetEnableToolkit(true);
			setting->SetEnableSlicer(true);
		}
		else if (fileSuffix == "ply")
		{
			PLYReader* reader = new PLYReader(filename.toStdString());
			reader->read();

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->SetEnableToolkit(true);
			setting->SetEnableSlicer(true);
		}
		else
		{ 
			cout << "Failed to Open File! Only Support .stl / .obj / .pyl !" << endl;
		}
		/*FileReader *reader = new FileReader();
		reader->SetFileName(filename.toStdString());
		reader->StlRead();
		
		polyDataStorage = PolyDataStorage::GetInstance();
		polyDataStorage->Add(reader->GetPolyData());

		this->Render(0);

		setting->SetEnableToolkit(true);
		setting->SetEnableSlicer(true);*/


	}
}

void MainWindow::currentFileSlot()
{
}

void MainWindow::saveProjectSlot()
{
}

void MainWindow::undoSlot()
{
}

void MainWindow::redoSlot()
{
}

void MainWindow::reloadSlot()
{
	ReloadMesh();
	setting->SetAllFlagEnable(false);
	setting->SetEnableToolkit(true);
	setting->SetEnableSlicer(true);
}
