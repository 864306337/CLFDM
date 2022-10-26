#include "GcodeEditor.h"

GcodeEditor::GcodeEditor(QWidget* parent) :QDialog(parent)
{
	SetupUI();
}

GcodeEditor::~GcodeEditor()
{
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
		QMessageBox::about(NULL, "文件", "文件打开失败");
	}
	QTextStream stream(&f);
	stream << gcodeText->toPlainText();
	f.close();
}

void GcodeEditor::animSlot()
{
	FileReader* reader = new FileReader();
	reader->SetFileName(filename.toStdString());
	reader->GcodeRead();
	//TODO:将参数设置暴露到UI上
	Animation* anim = new Animation();
	anim->SetFrameRate(60);
	anim->SetVisualizeNozzleTrack(false);
	anim->SetPoints(reader->GetGcodePoints(), reader->GetGcodeRotates());
	QtConcurrent::run(anim, &Animation::Start);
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
	animButton = new QPushButton(coder->toUnicode("生成动画"));
	//调整布局
	QGridLayout* grid = new QGridLayout(this);
	grid->addWidget(description, 0, 0);
	grid->addWidget(gcodeText, 1, 0);
	grid->addWidget(openButton, 2, 0);
	grid->addWidget(saveButton, 3, 0);
	grid->addWidget(animButton, 4, 0);

	//绑定槽函数
	QObject::connect(openButton, SIGNAL(clicked()), this, SLOT(openSlot()));
	QObject::connect(saveButton, SIGNAL(clicked()), this, SLOT(saveSlot()));
	QObject::connect(animButton, SIGNAL(clicked()), this, SLOT(animSlot()));

}
