#include "ScaleTool.h"

ScaleTool::ScaleTool()
{
	//初始化描述
	SetTitle("缩放");
	SetDescription("请输入绝对坐标下的缩放比例值(倍率)");
	//初始化参数列表
	AddParameter("x", 1.0);
	AddParameter("y", 1.0);
	AddParameter("z", 1.0);

	transform = vtkTransformPolyDataFilter::New();
}

ScaleTool::~ScaleTool()
{
	transform->Delete();
}

void ScaleTool::ExecuteTool()
{
	polyDataStorage = PolyDataStorage::GetInstance();

	auto paramList = GetParameterList();
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Scale(paramList[0].second, paramList[1].second, paramList[2].second);
	t->Update();

	transform->SetInputData(polyDataStorage->Get());
	transform->SetTransform(t);
	transform->Update();

	vtkPolyData* ref = vtkPolyData::New();
	ref->DeepCopy(transform->GetOutput());

	polyDataStorage->Add(ref);
}



