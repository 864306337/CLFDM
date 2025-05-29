#pragma once

#include <QWidget>

#include <vtkPolyData.h>
#include <vtkPolyDataCollection.h>
#include <vector>
#include <qDebug>

#include "PolyDataStorage.h"
#include "Actor.h"
#include "Window.h"
#include <Windows.h>
using namespace std;

class QMainWidget  : public QWidget
{
	Q_OBJECT

public:
	QMainWidget(QWidget *parent);
	~QMainWidget();

signals:
	//传递渲染器信号
	void sendRenderer(vtkRenderer* renderer);

public slots:
	//接受vtkPolyData数据
	void receivePolyDataSlot(vtkPolyData* polyData);
	//接受vtkPolyDataCollection数据
	void receivePolyDataSlot(vtkPolyDataCollection* polyDataCollection);
	//接受vector存储的vtkPolyData数据
	void receivePolyDataSlot(vector<vtkPolyData*> polyDataVector);


private:
	//接收的vtkPolyData数据
	PolyDataStorage *polyDataStorage;

};
