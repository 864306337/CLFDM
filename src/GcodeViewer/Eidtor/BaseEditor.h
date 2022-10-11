#pragma once
#include <QTextCodec>
#include <QLabel>
#include <QSlider>
#include <QVTKOpenGLNativeWidget.h>
#include <QFormLayout>
#include <QDialog>
#include <QSpinBox>

#include <vtkRenderer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackball.h>

#include "PolyDataStorage.h"
#include "Settings.h"

class BaseEditor 
{
public:
	BaseEditor(){};

public:
	PolyDataStorage* polyDataStorage;
	Settings* setting;
};