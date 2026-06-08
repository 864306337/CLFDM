#pragma once
#include "./ToolKit/BaseTool.h"
#include "./ToolKit/RotateTool.h"
#include "./ToolKit/ScaleTool.h"
#include "./ToolKit/TranslateTool.h"

//TODO:通过读取路径下的文件名加载工具

//工具集管理器
class ToolKitManager
{
public:
	static ToolKitManager* GetInstance()
	{
		static ToolKitManager instance;
		return &instance;
	}

private:
	ToolKitManager();
	~ToolKitManager();

public:
	void Add(string func);
	bool Find(string func);
	BaseTool* Get(string func);

private:
	void Init();

private:
	//查询表
	map<string, BaseTool*> toolkit;

};

