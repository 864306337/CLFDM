#pragma once
#include "SliceFilter.h"
#include "VariableSliceFilter.h"
#include "PlaneSlicer.h"
#include "UniformSliceFilter.h"

//切片算法类型
enum StrategyType{ UniformSlice, VariableSlice, PlaneSlice, CustomUniformSlice };

//切片算法策略
class SliceStrategy 
{
public: 
	SliceStrategy(FunctionFilter* filter);
	SliceStrategy(StrategyType type);
	~SliceStrategy();
	//设置参数接口
	void SetSettings(Settings* input);
	//执行策略接口
	void Execute(vtkPolyData* input);
	//获取具体策略对象
	FunctionFilter* GetStrategy();
	//获取切片分层数据
	vtkPolyDataCollection* GetLayers();
	//获取切片整体数据
	vtkPolyData* GetLayersPolyData();

private:
	FunctionFilter* sliceFilter;
};