#pragma once
#include <vtkPolyData.h>
#include <vtkPointSet.h>
#include <vtkAlgorithmOutput.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataCollection.h>
#include <vtkAppendPolyData.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkAppendPolyData.h>

class Actor
{
public:
	Actor();
	Actor(vtkPolyData* input);
	Actor(vtkAlgorithmOutput* input);
	Actor(vtkPolyDataMapper* input);
	~Actor();
	
	void SetInput(vtkPolyData *input);
	void SetInput(vtkAlgorithmOutput* input);
	void SetInput(vtkPolyDataMapper* input);
	void SetInput(vtkPolyDataCollection* input);

	void SetRandomColorOn();
	void SetWireFrame();

	vtkActor* GetActor();

protected:
	vtkActor* MapperToActor(vtkPolyDataMapper* mapper);

private:
	vtkPolyData* polyData;
	vtkAlgorithmOutput* port;
	vtkPolyDataMapper* mapper;
	vtkActor* actor;

	bool randomColor;
};

