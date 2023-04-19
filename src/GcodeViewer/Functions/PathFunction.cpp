#include "PathFunction.h"

#include "MainWindow.h"
#include "QtConcurrent/qtconcurrentrun.h"

#include "Logging.h"

PathFunction::PathFunction()
{
	this->setting = Settings::GetInstance();
	//初始化本文
	SetTypeName("路径类型");
	SetFirstButtonName("路径规划");
	//类型声明填充
	AddType("等宽度路径规划", UniformPlanner);
	AddType("变宽度路径规划", VariablePlanner);

	//初始化默认切片器
	SetIndex(UniformPlanner);
	//填充信息
	AddParameter("是否Remesh", 1, CLFDM::checkbox);
	AddParameter("是否Smooth", 1, CLFDM::checkbox);
	AddParameter("是否Subdivision", 0, CLFDM::checkbox);
	AddParameter("是否使用CGAL增强", 0, CLFDM::checkbox);
	AddParameter("路径宽度", 0.4, CLFDM::spinbox, 0.2, 0.6, 0.1);
	AddParameter("Remesh目标边长", 1.00, CLFDM::spinbox, 0.5, 2.5, 0.1);
	AddParameter("路径样式", 0, CLFDM::combobox);
	AddPatern("交替样式", 0);
	AddPatern("边界样式", 1);
	AddPatern("轴向样式", 2);
}

PathFunction::~PathFunction()
{
	delete path;
}

void PathFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

void PathFunction::Execute()
{
	ProgressBar(0);
	LOG("Begin Path Planning...");
	switch (GetIndex())
	{
	case UniformPlanner:
	{
		QtConcurrent::run(this, &PathFunction::ExecuteUniformPlanner);
		break;
	}
	case VariablePlanner:
	{
		QtConcurrent::run(this, &PathFunction::ExecuteVariablePlanner);
		break;
	}
	default:
		break;
	}
	setting->PathExecuteButtonDependency();
	return;
}

void PathFunction::Recover()
{
	BaseFunction::Recover();
	setting->PathRecoverButtonDependency();
}

void PathFunction::ExecuteUniformPlanner()
{
	//初始化路径规划器
	path = new PathPlanningFilter();
	//读取参数
	path->SetSettings(setting);
	//执行路径规划
	polyDataStorage = PolyDataStorage::GetInstance();
	path->Filter(polyDataStorage->GetCurveLayers());
	//存储结果
	polyDataStorage->SetCurvePaths(path->GetPathsPolyData());
	polyDataStorage->SetCurveData(path->GetPrintPaths());
	polyDataStorage->Add(path->GetOutputData());

	setting->PathExecuteButtonDependency();

	renderUpdate = true;
	ProgressBar(100);
	LOG("End Path Planning...");
}

void PathFunction::ExecuteVariablePlanner()
{
	setting->PathExecuteButtonDependency();

	renderUpdate = true;
	ProgressBar(100);
	LOG("End Path Planning...");
	return;
}
