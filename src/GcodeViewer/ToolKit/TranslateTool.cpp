#include "TranslateTool.h"

TranslateTool::TranslateTool()
{
	//初始化描述
	SetTitle("位移");
	SetDescription("请输入绝对坐标下的位移值(mm)");
	//初始化参数列表
	AddParameter("x", 0);
	AddParameter("y", 0);
	AddParameter("z", 0);

	transform = vtkTransformPolyDataFilter::New();
}

TranslateTool::~TranslateTool()
{
	transform->Delete();
}

bool TranslateTool::ExecuteTool()
{
	polyDataStorage = PolyDataStorage::GetInstance();

	auto paramList = GetParameterList();
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Translate(paramList[0].second, paramList[1].second, paramList[2].second);
	t->Update();

	transform->SetInputData(polyDataStorage->Get());
	transform->SetTransform(t);
	transform->Update();
	//保存数据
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
