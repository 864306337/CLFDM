#pragma once
#include "BaseFunction.h"

#include <QStackedWidget>
#include <PathStrategy/PathStrategy.h>

#define UniformPlanner 0
#define VariablePlanner 1

class PathFunction : public BaseFunction
{
public:
	PathFunction();
	~PathFunction();

	void UpdateParameter(int index, double value) override;
	
	void Execute() override;
	void Recover() override;
private:
	//执行等宽度路径规划算法
	void ExecuteUniformPlanner();
	//执行变宽度路径规划算法
	void ExecuteVariablePlanner();

private:
	PathStrategy* path;
	
	QStackedWidget* paramWidgets;
};