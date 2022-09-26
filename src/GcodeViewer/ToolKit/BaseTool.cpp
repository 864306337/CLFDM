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

void BaseTool::ExecuteTool()
{
	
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

void BaseTool::AddParameter(string key, double value)
{
	parameterList.push_back(pair<string, double>(key, value));
}

vector<pair<string, double>> BaseTool::GetParameterList()
{
	return parameterList;
}
