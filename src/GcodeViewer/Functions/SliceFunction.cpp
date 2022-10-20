#include "SliceFunction.h"

#include "QtConcurrent/qtconcurrentrun.h"

SliceFunction::SliceFunction()
{
	this->setting = Settings::GetInstance();
	SetTypeName("切片类型");
	SetFirstButtonName("开始切片");
	//填充切片器类型
	AddType("等厚度曲面切片", UniformSlicer);
	AddType("变厚度曲面切片", VariableSlicer);

	//初始化默认切片器(等厚度曲面切片)
	SetIndex(UniformSlicer);
	//填充信息
	AddParameter("曲面层厚", 0.4, CLFDM::spinbox, 0.2, 0.4, 0.1);
	AddParameter("上表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("下表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("是否Remesh", 1, CLFDM::checkbox);
	AddParameter("Remesh目标边长", 1.00, CLFDM::spinbox, 0.5, 2.5, 0.1);
}

SliceFunction::~SliceFunction()
{
	delete slicer;
}

void algorithm()
{
	
}

void SliceFunction::Execute()
{
	LOG("开始切片...");
	switch (GetIndex())
	{
	case UniformSlicer:
	{
		// ExecuteUniformSlicer();
		QtConcurrent::run(this, &SliceFunction::ExecuteUniformSlicer);
		break;
	}
	case VariableSlicer:
	{
		QtConcurrent::run(this, &SliceFunction::ExecuteVariableSlicer);
		break;
	}
	default:
		break;
	}
	setting->SetEnablePlanner(true);
	
	return;
}

void SliceFunction::Recover()
{
	BaseFunction::Recover();
	setting->SetEnablePlanner(false);
}

void SliceFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

void SliceFunction::ExecuteUniformSlicer()
{
	//初始化切片器
	slicer = new SliceFilter();
	slicer->SetSettings(setting);
	//执行切片
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Filter(polyDataStorage->Get());
	//存储结果
	polyDataStorage->SetCurveLayers(slicer->GetResultLayers());
	polyDataStorage->Add(slicer->GetResultLayersData());

	LOG("结束切片...");
}

void SliceFunction::ExecuteVariableSlicer()
{
	return;
}
