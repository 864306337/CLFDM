#pragma once
#include <string>
#include <map>
#include <PolyDataStorage.h>
#include <Settings.h>
#include <Windows.h>
using namespace std;

class BaseTool
{
public: 
	explicit BaseTool() {}
	
	//更新参数
	virtual void UpdateParameter(int index, double value);
	virtual void UpdateParameter(string key, double value);
	//执行操作
	virtual bool ExecuteTool() = 0;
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
	//设置执行按钮文本
	void SetExecuteText(string text);
	//获取执行按钮文本
	string GetExecuteText();
	//设置还原按钮文本
	void SetRecoverText(string text);
	//获取还原按钮文本
	string GetRecoverText();
	//加入工具参数
	void AddParameter(string key, double value);
	//读取工具参数
	vector<pair<string, double>> GetParameterList();
	//加入显示的文本
	void AddText(string t);
	//读取文本
	string GetText();

protected:
	//判断模型是否超出打印范围
	bool IsOutOfRange(vtkPolyData* polyData);

protected:
	PolyDataStorage* polyDataStorage;		//数据管理器

private:
	string title;							//工具标题
	string description;						//工具描述
	vector<pair<string, double>> parameterList;		//工具参数
	string executeText = "执行";			//执行按钮文本
	string recoverText = "还原";			//还原按钮文本
	string text;							//文本
};

