#include "SupportStructure.h"

void SupportStructure::SetPath(vtkPolyData* input)
{
	this->path = input;
}

void SupportStructure::SetLayer(vtkPolyData* input)
{
	this->layer = input;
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
