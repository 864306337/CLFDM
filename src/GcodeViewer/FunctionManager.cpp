#include "FunctionManager.h"

FunctionManager::FunctionManager()
{
    Init();
}

FunctionManager::~FunctionManager()
{
}

void FunctionManager::Add(string func)
{
}

bool FunctionManager::Find(string func)
{
    if (functions.count(func))
        return true;
    return false;
}

BaseFunction* FunctionManager::Get(string func)
{
    if (!Find(func))
    {
        return nullptr;
    }
    
    return functions[func];
}

void FunctionManager::Init()
{
    functions.emplace("SliceFunction", new SliceFunction());
    functions.emplace("PathFunction", new PathFunction());
    functions.emplace("SupportFunction", new SupportFunction());
    functions.emplace("GcodeFunction", new GcodeFunction());
}
