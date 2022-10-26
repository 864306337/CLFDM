#pragma once
#include "BaseEditor.h"

#include <QTextCodec>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QtConcurrent>

#include "FileReader.h"
#include "Animation.h"

class GcodeEditor : public QDialog, public BaseEditor
{
	Q_OBJECT
public:
	GcodeEditor(QWidget* parent = nullptr);
	~GcodeEditor();

public slots:
	void openSlot();
	void saveSlot();
	void animSlot();

protected:
	//初始化界面
	void SetupUI();

private:
	QLabel* description;				//描述标签
	QTextEdit* gcodeText;				//文本信息
	QPushButton* openButton;			//打开按钮
	QPushButton* saveButton;			//保存按钮
	QPushButton* animButton;			//动画按钮

	QString filename;					//Gcode文件名
	QString text;						//Gcode文本内容

};