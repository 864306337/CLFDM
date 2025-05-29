#pragma once
#include <vtkPolyData.h>
#include <vtkPointSet.h>
#include <vtkAlgorithmOutput.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkAppendPolyData.h>
#include <vtkPolyDataCollection.h>
#include <vector>
#include <Windows.h>
using namespace std;

class Actor
{
public:
	Actor();
	Actor(vtkPolyData* input);
	Actor(vtkAlgorithmOutput* input);
	Actor(vtkPolyDataMapper* input);
	~Actor();

	void SetInput(vtkPolyData* input);
	void SetInput(vtkPolyDataCollection* collection);
	void SetInput(vector<vtkPolyData*> container);
	void SetInput(vtkAlgorithmOutput* input);
	void SetInput(vtkPolyDataMapper* input);

	void SetRandomColorOn();
	void SetWireFrame();
	void SetColor(double r, double g, double b);

	vtkActor* GetActor();

protected:
	vtkActor* MapperToActor(vtkPolyDataMapper* mapper);

private:
	vtkPolyData* polyData;
	vtkAlgorithmOutput* port;
	vtkPolyDataMapper* mapper;
	vtkActor* actor;

	bool randomColor;
	double color[3] = { 1,1,1 };
};

