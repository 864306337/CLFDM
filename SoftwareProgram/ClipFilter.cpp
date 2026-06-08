#include "ClipFilter.h"
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>
#include <vtkAppendPolyData.h>
#include <vtkCleanPolyData.h>
#include <vtkTriangleFilter.h>

ClipFilter::ClipFilter()
{
	tolerance = 0.5;
	
	clippedOutputData = vtkSmartPointer<vtkPolyData>::New();
	clippedOutputPort = vtkSmartPointer<vtkAlgorithmOutput>::New();
}

ClipFilter::ClipFilter(vtkPolyData* originModel)
{
	tolerance = 0.5;
	polyData = originModel;
	clippedOutputData = vtkSmartPointer<vtkPolyData>::New();
	clippedOutputPort = vtkSmartPointer<vtkAlgorithmOutput>::New();
}

void ClipFilter::SetOriginalModel(vtkPolyData* input)
{
	polyData = input;
}

void ClipFilter::Filter(vtkPolyData* input)
{
	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(input);

	vtkClipPolyData* clipFilter = vtkClipPolyData::New();
	clipFilter->SetInputData(this->polyData);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();

	this->outputData = clipFilter->GetOutput();
	this->outputPort = clipFilter->GetOutputPort();

	vtkAppendPolyData* appendFilter = vtkAppendPolyData::New();
	appendFilter->SetInputData(input);
	appendFilter->AddInputData(clipFilter->GetClippedOutput());
	appendFilter->Update();

	this->clippedOutputData = appendFilter->GetOutput();
	this->clippedOutputPort = appendFilter->GetOutputPort();
}

void ClipFilter::Filter(vtkAlgorithmOutput* input)
{
	vtkCleanPolyData* cleanFilter = vtkCleanPolyData::New();
	cleanFilter->SetInputConnection(input);
	cleanFilter->Update();

	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(cleanFilter->GetOutput());
	vtkClipPolyData* clipFilter = vtkClipPolyData::New();
	clipFilter->SetInputData(this->polyData);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();

	this->outputData = clipFilter->GetOutput();
	this->outputPort = clipFilter->GetOutputPort();

	vtkAppendPolyData* appendFilter = vtkAppendPolyData::New();
	appendFilter->SetInputConnection(input);
	appendFilter->AddInputData(clipFilter->GetClippedOutput());
	appendFilter->Update();

	this->clippedOutputData = appendFilter->GetOutput();
	this->clippedOutputPort = appendFilter->GetOutputPort();
}

void ClipFilter::Filter(vtkPolyData* originModel, vtkPolyData* slicer)
{
	polyData = originModel;

	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(slicer);

	

	vtkClipPolyData* clipFilter = vtkClipPolyData::New();
	clipFilter->SetInputData(originModel);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();

	this->outputData = clipFilter->GetOutput();
	this->outputPort = clipFilter->GetOutputPort();

	vtkAppendPolyData* appendFilter = vtkAppendPolyData::New();
	appendFilter->SetInputData(slicer);
	appendFilter->AddInputData(clipFilter->GetClippedOutput());
	appendFilter->Update();

	this->clippedOutputData = appendFilter->GetOutput();
	this->clippedOutputPort = appendFilter->GetOutputPort();
}

void ClipFilter::SetTolerance(double input)
{
	this->tolerance = input;
}

double ClipFilter::GetTolerance()
{
	return this->tolerance;
}

vtkPolyData* ClipFilter::GetOutputData()
{
	return this->outputData;
}

vtkPolyData* ClipFilter::GetClippedOutputData()
{
	return this->clippedOutputData;
}

vtkAlgorithmOutput* ClipFilter::GetOutputPort()
{
	return this->outputPort;
}

vtkAlgorithmOutput* ClipFilter::GetClippedOutputPort()
{
	return this->clippedOutputPort;
}
