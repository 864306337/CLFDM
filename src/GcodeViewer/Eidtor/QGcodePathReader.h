#pragma once
#include <QWidget>
#include "FileReader.h"
#include "Window.h"
#include "Actor.h"

//Gcode打印路径预览器(多线程)
class QGcodePathReader : public QObject
{
	Q_OBJECT
public:
	QGcodePathReader(QObject* parent = NULL);
	~QGcodePathReader();

public slots:
	void play(QString name);

signals:
	void resultReady();

private:
	FileReader* reader;
	Actor* actor;
	Window* window;
};