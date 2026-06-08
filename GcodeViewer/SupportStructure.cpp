#include "SupportStructure.h"

void SupportStructure::SetPath(vtkPolyData* input)
{
	this->path = input;
}

void SupportStructure::SetLayer(vtkPolyData* input)
{
	this->layer = input;
	//在这里对layer做一个层垫高的位移
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Translate(0, 0, this->step);
	t->Update();
	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
	transform->SetInputData(layer);
	transform->SetTransform(t);
	transform->Update();
	this->layer = transform->GetOutput();
}

vtkPolyData* SupportStructure::GetPath()
{
	return this->path;
}

vtkPolyData* SupportStructure::GetLayer()
{
	return this->layer;
}

vtkPolyData* SupportStructure::GetSupportStructure()
{
	return this->supportStructure;
}

void SupportStructure::SetSupportStructureStep(double input)
{
	this->step = input;
}

double SupportStructure::GetSupportStructureStep()
{
	return this->step;
}
