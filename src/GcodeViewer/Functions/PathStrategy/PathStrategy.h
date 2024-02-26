#pragma once
#include "PathPlanningFilter.h"
#include "VariablePathPlanningFilter.h"

//切片算法类型
enum PathStrategyType{ UniformPath, VariablePath };

//切片算法策略
class PathStrategy 
{
public: 
	PathStrategy(FunctionFilter* filter);
	PathStrategy(PathStrategyType type);
	~PathStrategy();
	//设置参数接口
	void SetSettings(Settings* input);
	//执行策略接口
	void Execute(vtkPolyDataCollection* input);
	//获取具体策略对象
	FunctionFilter* GetStrategy();
	//获取分层打印路径数据
	vector<vector<pathNode>> GetPrintPaths();
	//获取分层打印路径模型
	vector<vtkPolyData*> GetPathsPolyData();
	//获取整体打印路径模型
	vtkPolyData* GetOutputData();

private:
	FunctionFilter* pathFilter;
};