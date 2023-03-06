#pragma once
#include "Actor.h"
#include <vtkPlaneSource.h>
#include <vtkActor.h>

class PrintPlatform
{
public:
	PrintPlatform(int w = 150, int h = 150);
	vtkActor* getActor();
	vtkPolyData* GetData();
private:
	double* origin;
	double* point1;
	double* point2;
	double* center;
	double* normal;
	double resolution_x;
	double resolution_y;

	vtkPlaneSource* plane;

	Actor planeActor;
};

