#include "ResamplePolyLineFilter.h"

ResamplePolyLineFilter::ResamplePolyLineFilter()
{
}

void ResamplePolyLineFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;

	vtkSmartPointer<vtkSplineFilter> splineFilter = vtkSmartPointer<vtkSplineFilter>::New();
	splineFilter->SetInputData(this->polyData);
	splineFilter->SetNumberOfSubdivisions(this->polyData->GetNumberOfPoints());
	splineFilter->Update();

	vtkSmartPointer<vtkTriangleFilter> spline = vtkSmartPointer<vtkTriangleFilter>::New();
	spline->SetInputConnection(splineFilter->GetOutputPort());
	spline->Update();
	
	this->outputData = spline->GetOutput();
	this->outputPort = spline->GetOutputPort();
}

void ResamplePolyLineFilter::Filter(vtkAlgorithmOutput* input)
{
	vtkNew<vtkTriangleFilter> triangle;
	triangle->SetInputConnection(input);
	triangle->Update();
	this->Filter(triangle->GetOutput());
}
