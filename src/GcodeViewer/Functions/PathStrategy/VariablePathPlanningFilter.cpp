#include "VariablePathPlanningFilter.h"
#include <vtkAppendPolyData.h>
#include "Logging.h"

VariablePathPlanningFilter::VariablePathPlanningFilter()
{
}

VariablePathPlanningFilter::~VariablePathPlanningFilter()
{
}

void VariablePathPlanningFilter::SetSettings(Settings* input)
{
	settings = input;
	SetRemeshOn(input->get<double>("是否Remesh"));
	this->SetPathPatternMode(input->get<double>("路径样式"));
	this->SetRemeshParameter(input->get<double>("Remesh目标边长"));
}

void VariablePathPlanningFilter::Filter(vtkPolyDataCollection* input)
{
	layers = input;
	layers->InitTraversal();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		auto layer = layers->GetNextItem();
		//判断模式进行处理
		switch(patternMode)
		{
		case 0:	//交替样式
		{
			ComputeCombinePattern(layer, i);
			break;
		}
		case 1:	//边界样式
		{
			ComputeBoundaryPattern(layer, i);
			break;
		}
		case 2:	//轴向样式
		{
			ComputeAxisPattern(layer, i);
			break;
		}
		default:
			break;
		}
		string str = "Progressing layer ";
		str += to_string(i + 1);
		LOG(QString::fromStdString(str));
		ProgressBar(double(i) / double(layers->GetNumberOfItems()) * 100);
	}
	//处理运行结果数据
	if (pathsPolyData.size() > 0)
	{
		vtkAppendPolyData* append = vtkAppendPolyData::New();
		for (int i = 0; i < pathsPolyData.size(); i++)
		{
			append->AddInputData(pathsPolyData[i]);
		}
		append->Update();
		this->outputData = append->GetOutput();
	}
}

void VariablePathPlanningFilter::SetRemeshOn(bool flag)
{
	this->isRemeshOn = flag;
}

vector<vector<pathNode>> VariablePathPlanningFilter::GetPrintPaths()
{
	return printPaths;
}

vector<vtkPolyData*> VariablePathPlanningFilter::GetPathsPolyData()
{
	return pathsPolyData;
}

void VariablePathPlanningFilter::SetPathPatternMode(int mode)
{
	this->patternMode = mode;
}

vtkPolyData* VariablePathPlanningFilter::GetOutputData()
{
	return this->outputData;
}

void VariablePathPlanningFilter::SetRemeshParameter(double param)
{
	this->remeshParameter = param;
}

bool VariablePathPlanningFilter::ComputeCombinePattern(vtkPolyData* layer, int index)
{
	VariablePathFilter* path = new VariablePathFilter();
	path->SetSettings(settings);
	path->SetSourceType(SourceType::GeodesicTop);
	if (index == layers->GetNumberOfItems() - 1)
	{
		path->SetPathType(PathType::ParamBoundary);
	}
	else
	{
		switch ((index % 3))
		{
		case 0:
			path->SetPathType(PathType::ParamXAxis);

			break;
		case 1:
			path->SetPathType(PathType::ParamYAxis);
			break;
		case 2:
			path->SetPathType(PathType::ParamBoundary);
			break;
		default:
			break;
		}
	}
	path->Compute(layer);
	printPaths.emplace_back(path->GetPath());
	pathsPolyData.emplace_back(path->GetOutputData());
	return true;
}

bool VariablePathPlanningFilter::ComputeBoundaryPattern(vtkPolyData* layer, int index)
{
	VariablePathFilter* path = new VariablePathFilter();
	path->SetSettings(settings);
	path->SetSourceType(SourceType::GeodesicTop);
	path->SetPathType(PathType::ParamBoundary);
	path->Compute(layer);
	printPaths.emplace_back(path->GetPath());
	pathsPolyData.emplace_back(path->GetOutputData());
	return true;
}

bool VariablePathPlanningFilter::ComputeAxisPattern(vtkPolyData* layer, int index)
{
	VariablePathFilter* path = new VariablePathFilter();
	path->SetSettings(settings);
	path->SetSourceType(SourceType::GeodesicTop);
	if (index % 2 == 0)
	{
		path->SetPathType(PathType::ParamXAxis);
	}
	else if (index % 2 == 1)
	{
		path->SetPathType(PathType::ParamYAxis);
	}
	path->Compute(layer);
	printPaths.emplace_back(path->GetPath());
	pathsPolyData.emplace_back(path->GetOutputData());
	return true;
}
