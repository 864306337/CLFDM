#pragma once
#include <vtkPolyData.h>
#include <vtkAlgorithmOutput.h>
#include <vtkActor.h>
#include <vtkSmartPointer.h>
#include <vtkProperty.h>

class FunctionFilter
{
public:
	FunctionFilter();

	virtual void Filter(vtkPolyData* input);
	virtual void Filter(vtkAlgorithmOutput* input);

	virtual vtkPolyData* GetOutputData();
	virtual vtkAlgorithmOutput* GetOutputPort();
protected:
	vtkSmartPointer<vtkPolyData> polyData;
	vtkSmartPointer<vtkAlgorithmOutput> outputPort;
	vtkSmartPointer<vtkPolyData> outputData;
};

