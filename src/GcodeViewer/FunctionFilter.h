#pragma once
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>
#include <vtkAlgorithmOutput.h>
#include <vtkPolyDataCollection.h>
#include "Settings.h"
#include "pathNode.h"

class FunctionFilter
{
public:
	FunctionFilter();

	virtual void Filter(vtkPolyData* input);
	virtual void Filter(vtkPolyDataCollection* input);
	virtual void Filter(vtkAlgorithmOutput* input);
	virtual void SetSettings(Settings* input) {};
	virtual vtkPolyData* GetOutputData();
	virtual vtkAlgorithmOutput* GetOutputPort();

//为Slicer提供的接口
public:
	virtual vtkPolyDataCollection* GetResultLayers() { return nullptr; };
	virtual vtkPolyData* GetResultLayersData() { return nullptr; };

//为路径规划器提供的接口
public:
	virtual vector<vector<pathNode>> GetPrintPaths();
	virtual vector<vtkPolyData*> GetPathsPolyData();

protected:
	vtkSmartPointer<vtkPolyData> polyData;
	vtkSmartPointer<vtkAlgorithmOutput> outputPort;
	vtkSmartPointer<vtkPolyData> outputData;
};

