#include "FunctionFilter.h"
#include <vtkTriangleFilter.h>


FunctionFilter::FunctionFilter()
{
	polyData = vtkSmartPointer<vtkPolyData>::New();
	outputData = vtkSmartPointer<vtkPolyData>::New();
	outputPort = vtkSmartPointer<vtkAlgorithmOutput>::New();
}

void FunctionFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;
	vtkTriangleFilter* Filter = vtkTriangleFilter::New();
	Filter->SetInputData(this->polyData);
	Filter->Update();

	this->outputPort = Filter->GetOutputPort();
	this->outputData = Filter->GetOutput();
}

void FunctionFilter::Filter(vtkPolyDataCollection* input)
{
}

void FunctionFilter::Filter(vtkAlgorithmOutput* input)
{
	vtkTriangleFilter* Filter = vtkTriangleFilter::New();
	Filter->SetInputConnection(input);
	Filter->Update();

	this->outputPort = Filter->GetOutputPort();
	this->outputData = Filter->GetOutput();
}

vtkPolyData* FunctionFilter::GetOutputData()
{
	return outputData;
}

vtkAlgorithmOutput* FunctionFilter::GetOutputPort()
{
	return outputPort;
}

vector<vector<pathNode>> FunctionFilter::GetPrintPaths()
{
	return vector<vector<pathNode>>();
}

vector<vtkPolyData*> FunctionFilter::GetPathsPolyData()
{
	return vector<vtkPolyData*>();
}
