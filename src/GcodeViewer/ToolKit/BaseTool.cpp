#include "BaseTool.h"

void BaseTool::UpdateParameter(int index, double value)
{
	parameterList[index].second = value;
}

void BaseTool::UpdateParameter(string key, double value)
{
	for (auto iter = parameterList.begin(); iter != parameterList.end(); iter++)
	{
		if (iter->first == key)
		{
			iter->second = value;
			break;
		}
	}
}

void BaseTool::Recover()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	polyDataStorage->Undo();
}

void BaseTool::SetDescription(string input)
{
	description = input;
}

string BaseTool::GetDescription()
{
	return description;
}

void BaseTool::SetTitle(string input)
{
	title = input;
}

string BaseTool::GetTitle()
{
	return title;
}

void BaseTool::SetExecuteText(string text)
{
	executeText = text;
}

string BaseTool::GetExecuteText()
{
	return executeText;
}

void BaseTool::SetRecoverText(string text)
{
	recoverText = text;
}

string BaseTool::GetRecoverText()
{
	return recoverText;
}

void BaseTool::AddParameter(string key, double value)
{
	parameterList.push_back(pair<string, double>(key, value));
}

vector<pair<string, double>> BaseTool::GetParameterList()
{
	return parameterList;
}

void BaseTool::AddText(string t)
{
	text = t;
}

string BaseTool::GetText()
{
	return text;
}

bool BaseTool::IsOutOfRange(vtkPolyData* polyData)
{
	//定义打印范围
	double range[6] = { -75.0, 75.0,-75.0,75.0,0.0,250.0 };
	//获取模型包围盒
	double* bounds = polyData->GetBounds();
	//判断包围盒与打印范围
	if (bounds[0] < range[0] || bounds[1] > range[1])
	{
		return true;
	}
	if (bounds[2] < range[2] || bounds[3] > range[3])
	{
		return true;
	}
	if (bounds[4] < range[4] || bounds[5] > range[5])
	{
		return true;
	}
	return false;
}
