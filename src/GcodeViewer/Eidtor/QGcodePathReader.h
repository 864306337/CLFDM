#pragma once
#include <QWidget>
#include "FileReader.h"
#include "RenderWindow.h"
#include "Window.h"
#include "Actor.h"
#include <QDialog>
#include <QVariant>
#include "QWaitting.h"
#include <QProgressBar>
#include <QVTKOpenGLNativeWidget.h>

//Gcode打印路径预览器(多线程)
class QGcodePathReader : public QObject
{
	Q_OBJECT
public:
	QGcodePathReader(QObject* parent = NULL);
	~QGcodePathReader();

private:
	//执行生成模型计算
	void Compute();

public slots:
	void play(QString name);
	void Render();
signals:
	void resultReady();

private:
	FileReader* reader;
	Actor* actor;
	Window* window;
	RenderWindow* renderWindow;

	QWaitting* waitting;
	QDialog* vtkDialog;
	QVTKOpenGLNativeWidget* vtkWidget;
};