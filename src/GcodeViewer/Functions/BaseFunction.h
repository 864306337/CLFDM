#pragma once
#include <string>
#include <map>
#include <vector>

#include "PolyDataStorage.h"
#include "Settings.h"
#include "Logging.h"
#include <Windows.h>
using namespace std;

namespace CLFDM 
{
	enum paramType { lineedit, spinbox, checkbox, combobox };
}
using namespace CLFDM;

//参数数据结构
struct ParamNode
{
	string name;			//参数名称
	double value;			//参数值
	double range[2];		//参数范围
	double step;			//参数步长
	paramType type;			//参数类型
};

//功能选项卡的基类，需要在子类构造函数中初始化功能的参数
class BaseFunction
{
public:
	explicit BaseFunction();
	virtual ~BaseFunction();
	//设置功能卡信息
	void SetTabMessage(string description);
	string GetTabMessage();
	//设置类型文本
	void SetTypeName(string name);
	string GetTypeName();
	//设置当前功能类型
	void SetIndex(int i);
	int GetIndex();
	//操作功能类型
	void AddType(string key, double value);
	vector<pair<string, double>> GetType();
	//参数模式设置
	void AddPatern(string key, double value);
	vector<pair<string, double>> GetPattern();
	void SetCurrentPattern(int i);
	int GetCurrentPattern();
	//操作参数
	void AddParameter(string key, double value , paramType type, double minv = 0, double maxv = 0, double step = 0);
	//更新函数，必须在子类中重写，实现数据同步到参数管理器中的功能
	virtual void UpdateParameter(int row, double value);
	virtual void UpdateParameter(string key, double value);
	virtual string GetParameterName(int row);
	//读取工具参数
	vector<ParamNode> GetParameterList();
	//执行操作,必须重写
	virtual void Execute() = 0;
	//还原操作
	virtual void Recover();
	//修改按键名称
	void SetFirstButtonName(string name);
	string GetFirstButtonName();
	void SetSecondButtonName(string name);
	string GetSecondButtonName();

protected:
	PolyDataStorage* polyDataStorage;			//数据管理器
	Settings* setting;							//设置管理器

private:
	string typeName;							//类型名
	string message;								//功能卡信息
	vector<vector<ParamNode>> paramList;		//功能参数
	int nGroups = 0;							//类型个数
	vector<vector<pair<string, double>>> patternList;	//参数模式
	vector<pair<string, double>> typeList;		//功能类型
	int index = 0;								//当前类型
	int currentPattern = 0;						//当前模式
	string buttonName1 = "执行";				//按键1名称
	string buttonName2 = "还原";				//按键2名称
};

