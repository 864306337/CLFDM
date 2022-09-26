#pragma once
#include "BaseFunction.h"
#include "PathPlanningFilter.h"

#include <QStackedWidget>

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
	void ExecuteUniformPlanner();
	void ExecuteVariablePlanner();

private:
	PathPlanningFilter* path;
	
	QStackedWidget* paramWidgets;
};