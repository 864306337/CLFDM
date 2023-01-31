#pragma once
#include "BaseFunction.h"
#include "SliceStrategy/SliceStrategy.h"

#define UniformSlicer 0
#define VariableSlicer 1

//曲面切片功能卡
class SliceFunction : public BaseFunction
{
public:
	SliceFunction();
	~SliceFunction();

	void Execute() override;
	void Recover() override;
	void UpdateParameter(int index, double value) override;
private:
	//等厚度曲面切片
	void ExecuteUniformSlicer();
	//变厚度曲面切片
	void ExecuteVariableSlicer();

private:
	SliceStrategy* slicer;
};
