#include "PathStrategy.h"

PathStrategy::PathStrategy(FunctionFilter* filter)
{
	this->pathFilter = filter;
}

PathStrategy::PathStrategy(PathStrategyType type)
{
	switch (type)
	{
	case UniformPath:
		pathFilter = new PathPlanningFilter();
		break;
	case VariablePath:
		pathFilter = new VariablePathPlanningFilter();
		break;
	default:break;
	}
}

PathStrategy::~PathStrategy()
{
	delete pathFilter;
}

void PathStrategy::SetSettings(Settings* input)
{
	pathFilter->SetSettings(input);
}

void PathStrategy::Execute(vtkPolyDataCollection* input)
{
	pathFilter->Filter(input);
}

FunctionFilter* PathStrategy::GetStrategy()
{
	return this->pathFilter;
}

vector<vector<pathNode>> PathStrategy::GetPrintPaths()
{
	return this->pathFilter->GetPrintPaths();
}

vector<vtkPolyData*> PathStrategy::GetPathsPolyData()
{
	return this->pathFilter->GetPathsPolyData();
}

vtkPolyData* PathStrategy::GetOutputData()
{
	return this->pathFilter->GetOutputData();
}

