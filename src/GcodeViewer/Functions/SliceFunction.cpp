#include "SliceFunction.h"

#include <QTime>
#include <QtConcurrent>

#include "Logging.h"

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

void printTime(int a)
{
	string tim = to_string(a);
	string res = "初始化切片器用时：";
	res += tim;
	LOG(res);
}


void SliceFunction::ExecuteUniformSlicer()
{
	QTime tim1;
	//初始化切片器
	tim1.start();
	slicer = new SliceFilter();
	slicer->SetSettings(setting);
	int a = tim1.elapsed();
	printTime(a);

	//执行切片
	tim1.restart();
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Filter(polyDataStorage->Get());
	a = tim1.elapsed();
	printTime(a);
	
	//存储结果
	tim1.restart();
	polyDataStorage->SetCurveLayers(slicer->GetResultLayers());
	polyDataStorage->Add(slicer->GetResultLayersData());
	a = tim1.elapsed();
	printTime(a);

	renderUpdate = true;

	LOG("结束切片...");

	setting->SetEnablePlanner(true);
}

void SliceFunction::ExecuteVariableSlicer()
{
	return;
}
