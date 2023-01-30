#pragma once
#include <QTextCodec>
#include <QLabel>
#include <QSlider>
#include <QVTKOpenGLNativeWidget.h>
#include <QFormLayout>
#include <QGridLayout>
#include <QDialog>
#include <QSpinBox>
#include <QPushButton>

#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackball.h>

#include "PolyDataStorage.h"
#include "Settings.h"

class BaseEditor 
{
public:
	virtual ~BaseEditor(){};

public:
	PolyDataStorage* polyDataStorage;
	Settings* setting;
};