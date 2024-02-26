#include "ResamplePolyLineFilter.h"

ResamplePolyLineFilter::ResamplePolyLineFilter()
{
}

void ResamplePolyLineFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;

	vtkSmartPointer<vtkSplineFilter> splineFilter = vtkSmartPointer<vtkSplineFilter>::New();
	splineFilter->SetInputData(this->polyData);
	if (this->numOfSub == -1)
	{
		splineFilter->SetNumberOfSubdivisions(this->polyData->GetNumberOfPoints());
	}
	else
	{
		splineFilter->SetNumberOfSubdivisions(this->numOfSub);
	}
	splineFilter->Update();

	vtkSmartPointer<vtkTriangleFilter> spline = vtkSmartPointer<vtkTriangleFilter>::New();
	spline->SetInputConnection(splineFilter->GetOutputPort());
	spline->Update();
	
	this->outputData = spline->GetOutput();
	this->outputPort = spline->GetOutputPort();
}

void ResamplePolyLineFilter::SetNumberOfSubdivision(int num)
{
	this->numOfSub = num;
}
