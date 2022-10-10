#pragma once
#include <vtkCommand.h>
#include <vtkCallbackCommand.h>
#include <vtkWidgetEvent.h>
#include <vtkWidgetEventTranslator.h>
#include <vtkAbstractWidget.h>
#include <vtkWidgetRepresentation.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRendererCollection.h>
#include <vtkCoordinate.h>
#include <vtkSmartPointer.h>

class vtkBaseWidget
{
public:
	vtkBaseWidget() {};

	virtual void Init() = 0;

protected:
	vtkAbstractWidget* widget;
	vtkCommand* command;
	vtkRenderWindowInteractor* renderWindowInteractor;
};

