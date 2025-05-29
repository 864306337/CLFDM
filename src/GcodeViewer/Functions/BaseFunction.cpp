#include "BaseFunction.h"

BaseFunction::BaseFunction()
{
	patternList.resize(10);
}

BaseFunction::~BaseFunction()
{
	
}

void BaseFunction::SetTabMessage(string description)
{
	message = description;
}

string BaseFunction::GetTabMessage()
{
	return message;
}

void BaseFunction::SetTypeName(string name)
{
	typeName = name;
}

string BaseFunction::GetTypeName()
{
	return typeName;
}

void BaseFunction::SetIndex(int i)
{
	index = i;
}

int BaseFunction::GetIndex()
{
	return index;
}

void BaseFunction::AddType(string key, double value)
{
	typeList.push_back(pair<string,double>(key, value));
}

vector<pair<string, double>> BaseFunction::GetType()
{
	return typeList;
}

void BaseFunction::AddPatern(string key, double value)
{
	patternList[index].push_back(pair<string,double>(key, value));
}

vector<pair<string, double>> BaseFunction::GetPattern()
{
	return patternList[index];
}

void BaseFunction::SetCurrentPattern(int i)
{
	currentPattern = i;
}

int BaseFunction::GetCurrentPattern()
{
	return currentPattern;
}

void BaseFunction::AddParameter(string key, double value, paramType type, double minv, double maxv, double step)
{
	ParamNode node;
	node.name = key;
	node.value = value;
	node.type = type;
	node.range[0] = minv;
	node.range[1] = maxv;
	node.step = step;
	if (nGroups < index + 1)
	{
		for (int i = nGroups; i < index + 1; i++)
		{
			vector<ParamNode> l;
			paramList.push_back(l);
		}
	}
	paramList[index].push_back(node);
	//加入到Setting
	setting = Settings::GetInstance();
	setting->add(node.name, std::to_string(value));
}

void BaseFunction::UpdateParameter(int row, double value)
{
	paramList[index][row].value = value;
	//更新参数管理器的值
	auto l = GetParameterList();
	auto n = l[row];
	cout <<row<<" "<< n.name << endl;
	setting = Settings::GetInstance();
	setting->add(n.name, std::to_string(value));
}

void BaseFunction::UpdateParameter(string key, double value)
{
	for (auto iter = paramList[index].begin(); iter != paramList[index].end(); iter++)
	{
		if (iter->name == key)
		{
			iter->value = value;
			break;
		}
	}
	setting->add(key, std::to_string(value));
}

string BaseFunction::GetParameterName(int row)
{
	auto l = GetParameterList();
	auto n = l[row];
	return n.name;
}

vector<ParamNode> BaseFunction::GetParameterList()
{
	return paramList[index];
}

void BaseFunction::Recover()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	polyDataStorage->Undo();
}

void BaseFunction::SetFirstButtonName(string name)
{
	buttonName1 = name;
}

string BaseFunction::GetFirstButtonName()
{
	return buttonName1;
}

void BaseFunction::SetSecondButtonName(string name)
{
	buttonName2 = name;
}

string BaseFunction::GetSecondButtonName()
{
	return buttonName2;
}

