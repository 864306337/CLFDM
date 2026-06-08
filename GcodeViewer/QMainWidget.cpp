#include "QMainWidget.h"

QMainWidget::QMainWidget(QWidget *parent)
	: QWidget(parent)
{
	polyDataStorage = PolyDataStorage::GetInstance();
}

QMainWidget::~QMainWidget()
{}

void QMainWidget::receivePolyDataSlot(vtkPolyData * polyData)
{
	polyDataStorage->SetPolyData(polyData);
	Window win;
	Actor actor;
	actor.SetInput(polyData);
	actor.SetRandomColorOn();
	win.AddActor(actor.GetActor());
	win.SetBackgroundColor(1, 1, 1);
	win.DisplayPrintPlatform();
	win.DisplayCoordinateSystem(true);
	emit sendRenderer(win.GetRenderer());
}

void QMainWidget::receivePolyDataSlot(vtkPolyDataCollection* polyDataCollection)
{
	polyDataStorage->SetPolyDataCollection(polyDataCollection);
	Window win;
	polyDataCollection->InitTraversal();
	for (int i = 0; i < polyDataCollection->GetNumberOfItems(); i++)
	{
		Actor actor;
		actor.SetInput(polyDataCollection->GetNextItem());
		actor.SetRandomColorOn();
		win.AddActor(actor.GetActor());
	}
	win.SetBackgroundColor(1, 1, 1);
	win.DisplayPrintPlatform();
	win.DisplayCoordinateSystem(true);
	emit sendRenderer(win.GetRenderer());
}

void QMainWidget::receivePolyDataSlot(vector<vtkPolyData*> polyDataVector)
{
	polyDataStorage->SetPolyDataVector(polyDataVector);
	Window win;
	for (int i = 0; i < polyDataVector.size(); i++)
	{
		Actor actor;
		actor.SetInput(polyDataVector[i]);
		win.AddActor(actor.GetActor());
	}
	win.SetBackgroundColor(1, 1, 1);
	win.DisplayPrintPlatform();
	win.DisplayCoordinateSystem(true);
	emit sendRenderer(win.GetRenderer());
}
