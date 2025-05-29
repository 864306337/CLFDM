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
	AddType("平面切片", PlaneSourceSlicer);
	AddType("自定义等厚度曲面切片", CustomUniformSlicer);

	//初始化默认切片器(等厚度曲面切片)
	SetIndex(UniformSlicer);
	//填充信息
	AddParameter("曲面层厚", 0.4, CLFDM::spinbox, 0.2, 0.4, 0.1);
	AddParameter("上表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("下表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("是否Remesh", 1, CLFDM::checkbox);
	AddParameter("Remesh目标边长", 1.00, CLFDM::spinbox, 0.5, 2.5, 0.1);
	
	//初始化变层厚曲面切片器
	SetIndex(VariableSlicer);
	AddParameter("分层方法", 0, CLFDM::combobox, 0, 0, 0);
	AddPatern("曲面参数化映射", 0);
	AddPatern("纹理贴图映射", 1);
	AddParameter("预计分层数量", 4, CLFDM::spinbox, 1, 10, 1);
	AddParameter("最小可变层厚", 0.2, CLFDM::spinbox, 0.1, 0.8, 0.1);
	AddParameter("最大可变层厚", 0.6, CLFDM::spinbox, 0.1, 0.8, 0.1);
	AddParameter("上表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("下表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);

	//初始化平面切片器
	SetIndex(PlaneSourceSlicer);
	AddParameter("平面层厚", 0.4, CLFDM::spinbox, 0.2, 2.0, 0.1);

	SetIndex(CustomUniformSlicer);
	AddParameter("分层方向", 0, CLFDM::combobox, 0, 0, 0);
	AddPatern("自底向上分层", 0);
	AddPatern("自顶向下分层", 1);
	AddPatern("自上下向内分层", 2);
	AddParameter("曲面层厚", 0.4, CLFDM::spinbox, 0.2, 0.4, 0.1);
	AddParameter("上表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("下表面提取角度阈值", 20, CLFDM::spinbox, 0, 30, 1);
	AddParameter("是否Remesh", 1, CLFDM::checkbox);
	AddParameter("Remesh目标边长", 1.00, CLFDM::spinbox, 0.5, 2.5, 0.1);
	//指定默认选项
	SetIndex(UniformSlicer);
}

SliceFunction::~SliceFunction()
{
	delete slicer;
}

void SliceFunction::Execute()
{
	LOG("Begin Slice...");

	switch (GetIndex())
	{
	case UniformSlicer:
	{
		// ExecuteUniformSlicer();
		setting->add("切片算法类型", "0");
		QtConcurrent::run(this, &SliceFunction::ExecuteUniformSlicer);
		break;
	}
	case VariableSlicer:
	{
		setting->add("切片算法类型", "1");
		QtConcurrent::run(this, &SliceFunction::ExecuteVariableSlicer);
		break;
	}
	case PlaneSourceSlicer:
	{
		setting->add("切片算法类型", "2");
		QtConcurrent::run(this, &SliceFunction::ExecutePlaneSlicer);
		break;
	}
	case CustomUniformSlicer:
	{
		setting->add("切片算法类型", "3");
		QtConcurrent::run(this, &SliceFunction::ExecuteCustomUniformSlicer);
		break;
	}
	default:
		break;
	}
	setting->SliceExecutuButtonDependency();
	return;
}

void SliceFunction::Recover()
{
	BaseFunction::Recover();
	setting->SliceRecoverButtonDependency();
}

void SliceFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

void printTime(int a)
{
	string tim = to_string(a);
	string res = "Time: ";
	res += tim;
	LOG(QString::fromStdString(res));
}


void SliceFunction::ExecuteUniformSlicer()
{
	QTime tim1;
	//初始化切片器
	tim1.start();
	slicer = new SliceStrategy(UniformSlice);
	slicer->SetSettings(setting);
	int a = tim1.elapsed();

	//执行切片
	tim1.restart();
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Execute(polyDataStorage->Get());
	a = tim1.elapsed();
	printTime(a);
	
	//存储结果
	tim1.restart();
	polyDataStorage->SetCurveLayers(slicer->GetLayers());
	polyDataStorage->Add(slicer->GetLayersPolyData());
	a = tim1.elapsed();

	setting->SliceExecutuButtonDependency();
	renderUpdate = true;
	ProgressBar(100);
	LOG("End Slice...");
}

void SliceFunction::ExecuteVariableSlicer()
{
	QTime tim1;
	//初始化
	tim1.start();
	//切片器初始化
	slicer = new SliceStrategy(VariableSlice);
	slicer->SetSettings(setting);
	int a = tim1.elapsed();
	//执行切片
	tim1.restart();
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Execute(polyDataStorage->Get());
	a = tim1.elapsed();
	//数据更新
	tim1.restart();
	polyDataStorage->SetCurveLayers(slicer->GetLayers());
	polyDataStorage->Add(slicer->GetLayersPolyData());
	a = tim1.elapsed();
	setting->SliceExecutuButtonDependency();

	renderUpdate = true;
	ProgressBar(100);
	LOG("End Slice...");
}

void SliceFunction::ExecutePlaneSlicer()
{
	QTime tim1;
	//初始化
	tim1.start();
	//切片器初始化
	slicer = new SliceStrategy(PlaneSlice);
	slicer->SetSettings(setting);
	int a = tim1.elapsed();
	//执行切片
	tim1.restart();
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Execute(polyDataStorage->Get());
	a = tim1.elapsed();
	//数据更新
	tim1.restart();
	polyDataStorage->SetCurveLayers(slicer->GetLayers());
	polyDataStorage->Add(slicer->GetLayersPolyData());
	a = tim1.elapsed();
	setting->SliceExecutuButtonDependency();

	renderUpdate = true;
	ProgressBar(100);
	LOG("End Slice...");
}

void SliceFunction::ExecuteCustomUniformSlicer()
{
	QTime tim1;
	//初始化切片器
	tim1.start();
	slicer = new SliceStrategy(CustomUniformSlice);
	slicer->SetSettings(setting);
	int a = tim1.elapsed();

	//执行切片
	tim1.restart();
	polyDataStorage = PolyDataStorage::GetInstance();
	slicer->Execute(polyDataStorage->Get());
	a = tim1.elapsed();
	printTime(a);

	//存储结果
	tim1.restart();
	polyDataStorage->SetCurveLayers(slicer->GetLayers());
	polyDataStorage->Add(slicer->GetLayersPolyData());
	a = tim1.elapsed();

	setting->SliceExecutuButtonDependency();
	renderUpdate = true;
	ProgressBar(100);
	LOG("End Slice...");
}
