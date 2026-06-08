#include "BottomFilter.h"
#include <vtkPlane.h>
#include <vtkCutter.h>
#include <vtkCleanPolyData.h>
#include <vtkTriangleFilter.h>

BottomFilter::BottomFilter()
{
	this->bottomHeight = 0.25;
}

void BottomFilter::SetBottomHeight(float height)
{
	this->bottomHeight = height;
}

float BottomFilter::GetBottomHeight()
{
	return this->bottomHeight;
}

void BottomFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;
	//1.定义底部切割面
	vtkPlane* plane = vtkPlane::New();
	plane->SetOrigin(0, 0, this->bottomHeight);
	plane->SetNormal(0, 0, -1);
	//2.切割模型底面
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetInputData(polyData);
	cutter->SetCutFunction(plane);
	cutter->GenerateCutScalarsOff();
	cutter->Update();
	//3.提取所需内容：底边+顶点
	vtkCleanPolyData* bottomBoundry = vtkCleanPolyData::New();
	bottomBoundry->SetInputConnection(cutter->GetOutputPort());
	bottomBoundry->Update();

	this->outputData = bottomBoundry->GetOutput();
	this->outputPort = bottomBoundry->GetOutputPort();
	this->bottomPoints = bottomBoundry->GetOutput()->GetPoints();
}

void BottomFilter::Filter(vtkAlgorithmOutput* input)
{
	vtkNew<vtkTriangleFilter> transform;
	transform->SetInputConnection(input);
	this->Filter(transform->GetOutput());
}

vtkPoints* BottomFilter::GetBottomPoints()
{
	return this->bottomPoints;
}
