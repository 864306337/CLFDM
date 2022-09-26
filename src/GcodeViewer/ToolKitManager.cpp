#include "ToolKitManager.h"

ToolKitManager::ToolKitManager()
{
	Init();
}

ToolKitManager::~ToolKitManager()
{
}

void ToolKitManager::Add(string func)
{
	
}

bool ToolKitManager::Find(string func)
{
	if (toolkit.count(func))
		return true;
	return false;
}

BaseTool* ToolKitManager::Get(string func)
{
	if (!Find(func))
	{
		return nullptr;
	}
		
	return toolkit[func];
}

void ToolKitManager::Init()
{
	toolkit.emplace("RotateTool", new RotateTool());
	toolkit.emplace("ScaleTool", new ScaleTool());
	toolkit.emplace("TranslateTool", new TranslateTool());
}

