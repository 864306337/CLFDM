#include "RotateTool.h"

#include <iostream>
#include <Windows.h>
using namespace std;

RotateTool::RotateTool()
{
	//初始化描述
	SetTitle("旋转");
	SetDescription("请输入绝对坐标下的旋转角度值(°)");
	//初始化参数列表
	AddParameter("roll", 0);
	AddParameter("pitch", 0);
	AddParameter("yaw", 0);

	transform = vtkTransformPolyDataFilter::New();
}

RotateTool::~RotateTool()
{
	transform->Delete();
}

bool RotateTool::ExecuteTool()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	
	auto paramList = GetParameterList();
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->RotateX(paramList[0].second);
	t->RotateY(paramList[1].second);
	t->RotateZ(paramList[2].second);
	t->Update();
	
	transform->SetInputData(polyDataStorage->Get());
	transform->SetTransform(t);
	transform->Update();

	vtkPolyData* ref = vtkPolyData::New();
	ref->DeepCopy(transform->GetOutput());
	polyDataStorage->Add(ref);
	//判断数据有效性(只提供建议，不干预用户操作)
	if (IsOutOfRange(ref) == true)
	{
		return false;
	}
	return true;
}
