#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "QToolKit.h"
#include "QPrinterSettings.h"
#include <QtConcurrent>

#include "Actor.h"
#include "Window.h"
#include "Logging.h"
#include "Settings.h"
#include "Animation.h"
#include "FileReader.h"
#include "PlaneSlicer.h"
#include "GcodeWriter.h"
#include "EditorManager.h"
#include "PolyDataStorage.h"
#include "PathPlanningFilter.h"
#include "SupportStructurePlane.h"

static MainWindow* mw;
int progressValue = 0;
bool renderUpdate = false;

MainWindow::MainWindow(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindow())
{

	if(this->parentWidget() != nullptr)
	{
		setAttribute(Qt::WA_DeleteOnClose);		//只作用于新建的主窗口
	}
	qsettings = new QSettings("./sysConfig.ini",QSettings::IniFormat);
	qsettings->setIniCodec(QTextCodec::codecForName("GB2312"));
	setting = Settings::GetInstance();
	toolkitManager = ToolKitManager::GetInstance();
	coder = QTextCodec::codecForName("GBK");

	/***********************   定时器   *********************************/
	oneSecTimer = new QTimer;
	oneSecTimer->start(1000);

	/*********************** 生成UI界面 *********************************/
	ui->setupUi(this);
	this->setWindowIcon(QIcon(":/MainWindow/images/logo.png"));
	/*********************** 菜单栏界面 *********************************/
	ui->actionUndo->setVisible(false);
	ui->actionRedo->setVisible(false);

	recentFileMenu = new QMenu(coder->toUnicode("打开最近文件"), this);
	for (int i = 0; i < maxRecentFiles; ++i)
	{
		recentFileActions[i] = new QAction(this);
		recentFileActions[i]->setVisible(false);
		QObject::connect(recentFileActions[i], SIGNAL(triggered()), this, SLOT(currentFileSlot()));
		recentFileMenu->addAction(recentFileActions[i]);
	}
	ui->actionCurrentFile->setVisible(false);
	ui->menuFile->addMenu(recentFileMenu);
	updateRecentFileActions();

	/*********************** 窗口指针 用于调试及输出 *********************/
	mw = this;
	logging_init(this);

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
	ui->plainTextEdit_main_outputZone->appendPlainText(coder->toUnicode("Ready!"));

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
	labTitle->setText(QString::fromLocal8Bit("季华实验室自由成型增材制造团队"));
	ui->statusBar->addPermanentWidget(labTitle);
	
	// 显示临时消息
	ui->statusBar->showMessage(coder->toUnicode("准备就绪"), 5000);

	//---------------------连接QAction和槽函数-------------------
	ConnectActionAndSlot();

}

MainWindow::~MainWindow()
{
	delete ui;
}

// MainWindow 初始化过程

// 信息栏输出内容
//void MainWindow::LOG(string s)
//{
//	ui->plainTextEdit_main_outputZone->appendPlainText(coder->toUnicode(s.c_str()));
//}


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
	renderWindow->Render();
}

int MainWindow::GetProgress()
{
	return ui->progressBar_main->value();
}

void MainWindow::newProjectSlot()
{
	MainWindow* other = new MainWindow(this);
	other->setWindowTitle("New Project");
	other->show();
}


void MainWindow::clearPlatformSlot()
{
	this->InitRenderWindow();
	setting->ClearPlatformDependency();
	this->mainTabWidget->Reset();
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
	QWidget* processStateWidget = new QWidget();
	processStateWidget->setWindowTitle(coder->toUnicode("执行日志"));
	processStateWidget->setBaseSize(800, 600);

	QPlainTextEdit* stateMessage = new QPlainTextEdit(processStateWidget);
	stateMessage->setPlainText(ui->plainTextEdit_main_outputZone->toPlainText());
	stateMessage->canPaste();
	stateMessage->setReadOnly(true);

	QGridLayout* stateLayout = new QGridLayout(processStateWidget);
	stateLayout->addWidget(stateMessage);
	
	processStateWidget->show();
}

void MainWindow::setParameterSlot()
{
	QPrinterSettings* printer = new QPrinterSettings(this);
	printer->setWindowModality(Qt::ApplicationModal);
	printer->show();
}

void MainWindow::saveParameterSlot()
{
	QString savefile = QFileDialog::getSaveFileName(nullptr, QObject::tr("Save Parameter File"), "D:/", QObject::tr("Param(*.json)"));
	if (savefile.isEmpty())
		return;

	/**********************************
	*        支持中文名
	***********************************/
	QByteArray mstr = savefile.toLocal8Bit();
	string str = string(mstr);
	setting = Settings::GetInstance();
	setting->SetParamFilepath(str);
	setting->WriteJson();

	QMessageBox::warning(this, "Success!", coder->toUnicode("保存成功"));
}

void MainWindow::loadParameterSlot()
{
	QString paramfile = QFileDialog::getOpenFileName(this, tr("Open Param File"), "D:/", tr("Param File(*.json)"));
	if (paramfile.isEmpty()) return;
	/**********************************
	*        支持中文名
	***********************************/
	QByteArray mstr = paramfile.toLocal8Bit();
	string str = string(mstr);

	setting = Settings::GetInstance();
	setting->SetParamFilepath(str);
	setting->ReadJson();
}

void MainWindow::aboutSlot()
{
	QPixmap logo(":/MainWindow/images/logo1.png");
	logo = logo.scaled(250, 47, Qt::KeepAspectRatio, Qt::SmoothTransformation);

	QSharedPointer<QMessageBox> aboutBox = QSharedPointer<QMessageBox>(new QMessageBox);
	
	aboutBox->setWindowTitle(coder->toUnicode("关于本软件"));
	aboutBox->setText(coder->toUnicode("软件版本：1.0<br> CLFDM由季华实验室自由成型增材制造团队研发<br> 面向五轴3D打印曲面切片及路径规划的解决方案"));
	aboutBox->setIconPixmap(logo);
	aboutBox->exec();
}

void MainWindow::editLayerSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	if (!polyDataStorage->GetCurveLayers())
	{
		QMessageBox::warning(this, "Warning",coder->toUnicode("请先执行曲面切片"));
		return;
	}
	EditorManager* manager = EditorManager::Getinstance();
	LayerEditor* layerEditor = static_cast<LayerEditor*>(manager->createEditor(this, layer_editor));
	layerEditor->setWindowModality(Qt::ApplicationModal);
	layerEditor->show();
}

void MainWindow::editPathSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	if (polyDataStorage->GetCurvePaths().size() == 0)
	{
		QMessageBox::warning(this, "Warning", coder->toUnicode("请先执行路径规划"));
		return;
	}
	EditorManager* manager = EditorManager::Getinstance();
	PathEditor* pathEditor = static_cast<PathEditor*>(manager->createEditor(this, path_editor));
	pathEditor->setWindowModality(Qt::ApplicationModal);
	pathEditor->show();
}

void MainWindow::editSupportSlot()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	if (!polyDataStorage->GetSupportStructure())
	{
		QMessageBox::warning(this, "Warning", coder->toUnicode("请先生成支撑结构"));
		return;
	}
	EditorManager* manager = EditorManager::Getinstance();
	SupportEditor* supportEditor = static_cast<SupportEditor*>(manager->createEditor(this, support_editor));
	supportEditor->setWindowModality(Qt::ApplicationModal);
	supportEditor->show();
}

void MainWindow::openGcodeSlot()
{
	EditorManager* manager = EditorManager::Getinstance();
	GcodeEditor* gcodeEditor = static_cast<GcodeEditor*>(manager->createEditor(this, gcode_editor));
	//gcodeEditor->setWindowModality(Qt::ApplicationModal);
	gcodeEditor->show();
}

void MainWindow::updateUI()
{
	//ui->progressBar_main->setValue(progressValue);

	if (renderUpdate == true)
	{
		this->Render();
		renderUpdate = false;
	}
}

void MainWindow::updateLogSlot(QString text)
{
	ui->plainTextEdit_main_outputZone->appendPlainText(text);
}

void MainWindow::updateProgressBarSlot(double val)
{
	ui->progressBar_main->setValue(val);
	if (renderUpdate == true)
	{
		this->Render();
		renderUpdate = false;
	}
}

void MainWindow::ConnectActionAndSlot()
{
	//连接工具栏
	QObject::connect(ui->actionNewProject, SIGNAL(triggered()), this, SLOT(newProjectSlot()));
	QObject::connect(ui->actionOpen_File, SIGNAL(triggered()), this, SLOT(openFileSlot()));
	QObject::connect(ui->actionSavaProject, SIGNAL(triggered()), this, SLOT(saveProjectSlot()));
	QObject::connect(ui->actionSaveAs, SIGNAL(triggered()), this, SLOT(saveAsSlot()));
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
	QObject::connect(ui->actionEditPath, SIGNAL(triggered()), this, SLOT(editPathSlot()));
	QObject::connect(ui->actionEditSupport, SIGNAL(triggered()), this, SLOT(editSupportSlot()));
	QObject::connect(ui->actionOpenGcode, SIGNAL(triggered()), this, SLOT(openGcodeSlot()));
	// 1 秒 定时中断，用于刷新界面显示内容
	QObject::connect(this->oneSecTimer, SIGNAL(timeout()), this, SLOT(updateUI()));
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
	polyDataStorage->Reload();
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

void MainWindow::SaveFile(QString filename)
{
	/**************************
		1. 查询是否有数据需要保存
	***************************/
	polyDataStorage = PolyDataStorage::GetInstance();

	if (polyDataStorage->GetNumberOfPolyData() == 0)
	{
		QMessageBox::warning(this, "Warning!", coder->toUnicode("没有数据可以保存"));
		return;
	}

	/**************************
		2. 查询文件名是否合法 & 根据文件后缀保存文件
	***************************/
	QFileInfo fileInfo(filename);
	QString fileSuffix = fileInfo.completeSuffix();
	//判断文件后缀
	if (fileSuffix == "stl")
	{
		STLReader* stlWriter = new STLReader(filename.toStdString());
		stlWriter->write(polyDataStorage->Get());
	}
	else if (fileSuffix == "obj")
	{
		OBJReader* objWriter = new OBJReader(filename.toStdString());
		objWriter->write(polyDataStorage->Get());
	}
	else if (fileSuffix == "ply")
	{
		PLYReader* plyWriter = new PLYReader(filename.toStdString());
		plyWriter->write(polyDataStorage->Get());
	}
	else
	{
		QMessageBox::warning(this, "Warning", coder->toUnicode("保存失败，文件格式错误"));
		return;
	}
	QMessageBox::information(this, "Success!", coder->toUnicode("保存成功"));
}

void MainWindow::UpdateWidgetEnable()
{
	//工具控件
	ui->actionRotate->setEnabled((setting->GetEnableToolkit()));
	ui->actionScale->setEnabled(setting->GetEnableToolkit());
	ui->actionTranslate->setEnabled(setting->GetEnableToolkit());
	ui->actionReload->setEnabled(setting->GetEnableReload());

}

void MainWindow::loadFile(QString filename)
{
	QFileInfo fileInfo(filename);

	// 判断文件是否读取成功
	if (filename.isEmpty())
	{
		QMessageBox::warning(this, "Warning!", coder->toUnicode("没有打开文件"));
	}
	else
	{
		// 判断文件后缀
		QString fileSuffix = fileInfo.suffix();

		if (fileSuffix == "stl")
		{
			STLReader* reader = new STLReader(filename.toStdString());
			if (!reader->read())
			{
				QMessageBox::warning(this, "Warning!", coder->toUnicode("STL文件错误，无法打开"));
				updateLogSlot("The STL model is error");
				return;
			}

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Init();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->OpenFileButtonDependency();

			updateLogSlot("The STL model is successfully opened");
		}
		else if (fileSuffix == "obj")
		{
			OBJReader* reader = new OBJReader(filename.toStdString());
			if (!reader->read())
			{
				QMessageBox::warning(this, "Warning!", coder->toUnicode("OBJ文件错误，无法打开"));
				updateLogSlot("The OBJ model is error");
				return;
			}

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Init();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->OpenFileButtonDependency();

			updateLogSlot("The OBJ model is successfully opened");
		}
		else if (fileSuffix == "ply")
		{
			PLYReader* reader = new PLYReader(filename.toStdString());
			if (!reader->read())
			{
				QMessageBox::warning(this, "Warning!", coder->toUnicode("PLY文件错误，无法打开"));
				updateLogSlot("The PLY model is error");
				return;
			}

			polyDataStorage = PolyDataStorage::GetInstance();
			polyDataStorage->Init();
			polyDataStorage->Add(reader->GetPolyData());

			this->Render(0);

			setting->OpenFileButtonDependency();

			updateLogSlot("The PLY model is successfully opened");
		}
		else
		{
			QMessageBox::warning(this, "Warning!", "Failed to Open File! Only Support .stl / .obj / .pyl !");
		}
		ProgressBar(100);
		setCurrentFile(filename);
		//刷新算法标签页的按钮
		this->mainTabWidget->Reset();
	}
	
}

void MainWindow::setCurrentFile(const QString &filename)
{
	curFile = filename;
	setWindowFilePath(curFile);

	QStringList files = qsettings->value("recentFileList").toStringList();
	files.removeAll(filename);
	files.prepend(filename);
	
	while (files.size() > maxRecentFiles)
	{
		files.removeLast();
	}

	qsettings->setValue("recentFileList", files);
	QStringList files1 = qsettings->value("recentFileList").toStringList();
	
	mw->updateRecentFileActions();
}

void MainWindow::updateRecentFileActions()
{
	QStringList files = qsettings->value("recentFileList").toStringList();
	
	int numRecentFiles = qMin(files.size(), (int)maxRecentFiles);

	for (int i = 0; i < numRecentFiles; ++i)
	{
		QString text = QFileInfo(files[i]).fileName();
		recentFileActions[i]->setText(text);
		recentFileActions[i]->setData(files[i]);
		recentFileActions[i]->setVisible(true);
	}
	
	for (int j = numRecentFiles; j < maxRecentFiles; ++j)
	{
		recentFileActions[j]->setVisible(false);
	}
}

void MainWindow::paintEvent(QPaintEvent* event)
{
	UpdateWidgetEnable();
}

void MainWindow::openFileSlot()
{
	// 获取需要打开的文件
	QString filename = QFileDialog::getOpenFileName(this, tr("Open File"), "D:/", tr("Model(*.stl;*.obj;*.ply);;All File(*.*)"));
	
	loadFile(filename);
}

void MainWindow::currentFileSlot()
{
	QAction* action = qobject_cast<QAction*>(sender());
	if (action)
	{
		loadFile(action->data().toString());
	}
}

void MainWindow::saveProjectSlot()
{
	/*****************************
		1.获取要保存的文件路径
	******************************/
	QString filename;
	if (curFile.isEmpty())
	{
		filename = QFileDialog::getOpenFileName(this, tr("Open File"), curFile, tr("Model(*.stl;*.obj;*.ply);;All File(*.*)"));
		if (filename.isEmpty())
		{
			return;
		}
	}
	else
	{
		auto result = QMessageBox::warning(this, "Warning", coder->toUnicode("将覆盖原文件，是否继续?"), QMessageBox::Yes, QMessageBox::Cancel);
		switch (result)
		{
		case QMessageBox::Yes:
			filename = curFile;
			break;
		case QMessageBox::Cancel:
			return;
			break;
		default:
			break;
		}
	}

	/*****************************
		2.Save the File
	******************************/
	SaveFile(filename);
}

void MainWindow::saveAsSlot()
{
	QFileDialog saveDialog;
	saveDialog.confirmOverwrite();
	QString savefile = saveDialog.getSaveFileName(nullptr, QObject::tr("Save Model File"), "D:/", QObject::tr("Model(*.stl *.obj *.ply)"));
	
	if (savefile.isEmpty())
		return;

	SaveFile(savefile);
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
	setting->ReloadButtonDependency();
	this->mainTabWidget->Reset();
}
