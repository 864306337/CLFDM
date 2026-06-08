#pragma once
#include <string>
#include <map>

#include <PolyDataStorage.h>
#include <Settings.h>
using namespace std;

class BaseTool
{
public: 
	explicit BaseTool() {}
	
	//更新参数
	virtual void UpdateParameter(int index, double value);
	virtual void UpdateParameter(string key, double value);
	//执行操作
	virtual void ExecuteTool() = 0;
	//还原操作
	virtual void Recover();
	//设置工具描述
	void SetDescription(string input);
	//获取工具描述
	string GetDescription();
	//设置标题
	void SetTitle(string input);
	//获取标题
	string GetTitle();
	//加入工具参数
	void AddParameter(string key, double value);
	//读取工具参数
	vector<pair<string, double>> GetParameterList();

protected:
	PolyDataStorage* polyDataStorage;		//数据管理器

private:
	string title;							//工具标题
	string description;						//工具描述
	vector<pair<string, double>> parameterList;		//工具参数
	
};

