#include "QGcodePathReader.h"
#include "PolyDataStorage.h"
#include <QGridLayout>
#include <QtConcurrent>

QGcodePathReader::QGcodePathReader(QObject* parent)
{
	//创建对象
	reader = new FileReader();
	actor = new Actor();
	window = new Window();
	renderWindow = new RenderWindow();
	vtkDialog = new QDialog();
	vtkWidget = new QVTKOpenGLNativeWidget();
	waitting = new QWaitting();
	//设置vtk窗口UI
	vtkDialog->setFixedSize(600, 600);
	vtkWidget->setMinimumSize(500, 500);
	vtkWidget->setMaximumSize(600, 600);
	vtkWidget->setRenderWindow(renderWindow->Get());
	QGridLayout* layout = new QGridLayout(vtkDialog);
	layout->addWidget(vtkWidget);
	//连接信号与槽
	QObject::connect(this, SIGNAL(resultReady()), this, SLOT(Render()));
}


QGcodePathReader::~QGcodePathReader()
{
	delete reader;
	delete actor;
	delete window;
	delete renderWindow;

	delete vtkWidget;
	delete vtkDialog;
}

void QGcodePathReader::Compute()
{
	PolyDataStorage* storage = PolyDataStorage::GetInstance();
	storage->SetGcodeModel(reader->GcodeToModel());
	emit resultReady();
}

void QGcodePathReader::Render()
{
	PolyDataStorage* storage = PolyDataStorage::GetInstance();
	actor->SetInput(storage->GetGcodeModel());
	actor->SetRandomColorOn();

	//打开渲染窗口
	window->AddActor(actor->GetActor());
	window->DisplayPrintPlatform(true);
	window->SetBackgroundColor(1, 1, 1);

	renderWindow->Init();
	renderWindow->Add(window->GetRenderer());
	renderWindow->Render();

	waitting->close();
	vtkDialog->setWindowModality(Qt::ApplicationModal);
	vtkDialog->setWindowFlag(Qt::WindowStaysOnTopHint);
	vtkDialog->show();
}

void QGcodePathReader::play(QString name)
{
	waitting->show();
	//读取Gcode文件
	reader->SetFileName(name.toStdString());
	reader->GcodeRead();
	//生成三维模型
	QFuture<void> result = QtConcurrent::run(this, &QGcodePathReader::Compute);
}