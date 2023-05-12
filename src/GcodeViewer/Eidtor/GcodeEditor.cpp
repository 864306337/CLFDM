#include "GcodeEditor.h"
#include "QAnimationPlayer.h"
#include "QGcodePathReader.h"


GcodeEditor::GcodeEditor(QWidget* parent) :QDialog(parent)
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
	setMaximumSize(700, 700);
	setMinimumSize(600, 600);
	setBaseSize(600, 600);
	SetupUI();
	SetupThread();
}

GcodeEditor::~GcodeEditor()
{
	//结束线程
	//animThread->quit();
	//animThread->wait();
	//viewThread->quit();
	//viewThread->wait();
}

void GcodeEditor::openSlot()
{
	//打开Gcode文件
	filename = QFileDialog::getOpenFileName(nullptr, QObject::tr("Open Gcode File"), "D:/", QObject::tr("Gcode(*.gcode)"));
	//判断文件是否读取成功
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", "Failed to open file");
		return;
	}

	//读取文件内容
	QFile f(filename);
	if (!f.open(QIODevice::ReadWrite | QIODevice::Text))
	{
		QMessageBox::about(NULL, "文件", "文件打开失败");
	}
	QTextStream gcodeInput(&f);
	text = gcodeInput.readAll();
	gcodeText->setPlainText(text);
	f.close();
}

void GcodeEditor::saveSlot()
{
	filename = QFileDialog::getSaveFileName(nullptr, QObject::tr("Save Gcode File"), "D:/", QObject::tr("Gcode(*.gcode)"));
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", "Failed to open file");
		return;
	}
	QFile f(filename);
	if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QMessageBox::about(NULL, "Warning!", "Failed to open file");
	}
	QTextStream stream(&f);
	stream << gcodeText->toPlainText();
	f.close();
}

void GcodeEditor::viewSlot()
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", coder->toUnicode("请先打开一个Gcode文件"));
		return;
	}
	viewButton->setEnabled(false);
	QMessageBox::StandardButton result = QMessageBox::warning(NULL, "tips", coder->toUnicode("生成三维模型过程可能耗费数分钟，是否继续"), QMessageBox::Yes |QMessageBox::Cancel);
	switch (result)
	{
	case QMessageBox::Yes:
		QObject::connect(pathReader, SIGNAL(resultReady()), this, SLOT(finishedViewSlot()));
		emit playView(filename);
		break;
	case QMessageBox::Cancel:
		viewButton->setEnabled(true);
		break;
	default:
		break;
	}
	
}

void GcodeEditor::animSlot()
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", coder->toUnicode("请先打开一个Gcode文件"));
		return;
	}
	animButton->setEnabled(false);
	QMessageBox::StandardButton result = QMessageBox::warning(NULL, "tips", coder->toUnicode("打印动画播放时间较长且期间无法进行其他操作，是否继续"), QMessageBox::Yes | QMessageBox::Cancel);
	switch (result)
	{
		case QMessageBox::Yes:
			emit playAnim(filename);
			break;
		case QMessageBox::Cancel:
			break;
		default:
			break;
	}
	animButton->setEnabled(true);
}

void GcodeEditor::finishedViewSlot()
{
	viewButton->setEnabled(true);
	QObject::disconnect(pathReader, SIGNAL(resultReady()), this, SLOT(finishedViewSlot()));
}

void GcodeEditor::receiveModelSlot()
{
	PolyDataStorage* polyDataStorage = PolyDataStorage::GetInstance();
}


void GcodeEditor::SetupUI()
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
	//创建描述标签
	description = new QLabel(coder->toUnicode("Gcode编辑器"));
	description->setStyleSheet("font-weight: bold");
	//创建文本框
	gcodeText = new QPlainTextEdit();
	gcodeText->setMinimumSize(500, 400);
	//创建按钮
	openButton = new QPushButton(coder->toUnicode("打开文件"));
	saveButton = new QPushButton(coder->toUnicode("保存文件"));
	viewButton = new QPushButton(coder->toUnicode("生成模型"));
	animButton = new QPushButton(coder->toUnicode("生成动画"));
	//调整布局
	QGridLayout* grid = new QGridLayout(this);
	grid->addWidget(description, 0, 0);
	grid->addWidget(gcodeText, 1, 0);
	grid->addWidget(openButton, 2, 0);
	grid->addWidget(saveButton, 3, 0);
	grid->addWidget(viewButton, 4, 0);
	grid->addWidget(animButton, 5, 0);

	//绑定槽函数
	QObject::connect(openButton, SIGNAL(clicked()), this, SLOT(openSlot()));
	QObject::connect(saveButton, SIGNAL(clicked()), this, SLOT(saveSlot()));
	QObject::connect(viewButton, SIGNAL(clicked()), this, SLOT(viewSlot()));
	QObject::connect(animButton, SIGNAL(clicked()), this, SLOT(animSlot()));
}

void GcodeEditor::SetupThread()
{
	//初始化线程
	//animThread = new QThread();
	//animThread->setStackSize(0);
	animPlayer = new QAnimationPlayer();
	//animPlayer->moveToThread(animThread);

	//viewThread = new QThread();
	pathReader = new QGcodePathReader();
	//pathReader->moveToThread(viewThread);
	
	//绑定线程槽函数
	QObject::connect(this, SIGNAL(playAnim(QString)), animPlayer, SLOT(play(QString)));
	//QObject::connect(animThread, SIGNAL(finished()), animThread, SLOT(deleteLater()));
	//QObject::connect(animThread, SIGNAL(finished()), animPlayer, SLOT(deleteLater()));
	QObject::connect(this, SIGNAL(playView(QString)), pathReader, SLOT(play(QString)));
	//QObject::connect(viewThread, SIGNAL(finished()), viewThread, SLOT(deleteLater()));
	//QObject::connect(viewThread, SIGNAL(finished()), pathReader, SLOT(deleteLater()));
	QObject::connect(pathReader, SIGNAL(resultReady()), this, SLOT(receiveModelSlot()));

	//启动线程
	//animThread->start();
	//viewThread->start();
}

