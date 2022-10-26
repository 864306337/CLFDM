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
