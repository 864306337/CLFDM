#include "GcodeEditor.h"
#include "QAnimationPlayer.h"
#include "QGcodePathReader.h"

GcodeEditor::GcodeEditor(QWidget* parent) :QDialog(parent)
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
	SetupUI();
	SetupThread();
}

GcodeEditor::~GcodeEditor()
{
	//结束线程
	animThread->quit();
	animThread->wait();
	viewThread->quit();
	viewThread->wait();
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
	gcodeText->setText(text);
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
	viewButton->setDisabled(1);
	QMessageBox::about(NULL, "Warnning!", "This will take a few minutes, please wait.");
	QObject::connect(pathReader, SIGNAL(resultReady()), this, SLOT(finishedViewSlot()));
	emit playView(filename);
}

void GcodeEditor::animSlot()
{
	emit playAnim(filename);
}

void GcodeEditor::finishedViewSlot()
{
	viewButton->setEnabled(1);
	QObject::disconnect(pathReader, SIGNAL(resultReady()), this, SLOT(finishedViewSlot()));
}


void GcodeEditor::SetupUI()
{
	QTextCodec* coder = QTextCodec::codecForName("GBK");
	//设置界面大小
	this->setMinimumSize(512, 512);
	this->setBaseSize(600, 500);
	//创建描述标签
	description = new QLabel(coder->toUnicode("Gcode编辑器"));
	//创建文本框
	gcodeText = new QTextEdit();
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
	animThread = new QThread();
	animThread->setStackSize(0);
	animPlayer = new QAnimationPlayer();
	animPlayer->moveToThread(animThread);

	viewThread = new QThread();
	pathReader = new QGcodePathReader();
	pathReader->moveToThread(viewThread);
	
	//绑定线程槽函数
	QObject::connect(this, SIGNAL(playAnim(QString)), animPlayer, SLOT(play(QString)));
	QObject::connect(animThread, SIGNAL(finished()), animThread, SLOT(deleteLater()));
	QObject::connect(animThread, SIGNAL(finished()), animPlayer, SLOT(deleteLater()));
	QObject::connect(this, SIGNAL(playView(QString)), pathReader, SLOT(play(QString)));
	QObject::connect(viewThread, SIGNAL(finished()), viewThread, SLOT(deleteLater()));
	QObject::connect(viewThread, SIGNAL(finished()), pathReader, SLOT(deleteLater()));

	//启动线程
	animThread->start();
	viewThread->start();
}

