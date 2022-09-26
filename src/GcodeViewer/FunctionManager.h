#pragma once
#include "./Functions/BaseFunction.h"
#include "./Functions/SliceFunction.h"
#include "./Functions/PathFunction.h"
#include "./Functions/SupportFunction.h"
#include "./Functions/GcodeFunction.h"

//功能卡管理器
class FunctionManager
{
public:
	static FunctionManager* GetInstance()
	{
		static FunctionManager instance;
		return &instance;
	}

private:
	FunctionManager();
	~FunctionManager();

public:
	void Add(string func);
	bool Find(string func);
	BaseFunction* Get(string func);

private:
	void Init();

private:
	//查询表
	map<string, BaseFunction*> functions;
};


