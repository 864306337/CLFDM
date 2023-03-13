#pragma once
#include "BaseEditor.h"
#include "FileReader.h"
#include "Animation.h"
#include "Window.h"
#include "Actor.h"
#include <QLabel>
#include <QTextCodec>
#include <QPushButton>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QtConcurrent>
#include <QPlainTextEdit>

class QAnimationPlayer;
class QGcodePathReader;

//Gcode文件编辑器，实现打开、编辑、保存功能，和生成路径模型与动画的功能
class GcodeEditor : public QDialog, public BaseEditor
{
	Q_OBJECT
public:
	GcodeEditor(QWidget* parent = nullptr);
	~GcodeEditor();

public slots:
	void openSlot();
	void saveSlot();
	void viewSlot();
	void animSlot();
	void finishedViewSlot();
	void receiveModelSlot();

signals:
	void playAnim(QString name);
	void playView(QString name);

protected:
	//初始化界面
	void SetupUI();
	//创建线程
	void SetupThread();

private:
	QLabel* description;				//描述标签
	QPlainTextEdit* gcodeText;			//文本信息
	QPushButton* openButton;			//打开按钮
	QPushButton* saveButton;			//保存按钮
	QPushButton* viewButton;			//视图按钮
	QPushButton* animButton;			//动画按钮

	QString filename;					//Gcode文件名
	QString text;						//Gcode文本内容

	QThread* animThread;				//动画线程
	QAnimationPlayer* animPlayer;		//动画播放器
	QThread* viewThread;				//预览线程
	QGcodePathReader* pathReader;		//路径预览器
};