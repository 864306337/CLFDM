#pragma once
#include "BaseFunction.h"
#include "SliceFilter.h"
#include "VariableSliceFilter.h"

#define UniformSlicer 0
#define VariableSlicer 1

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
	SliceFilter* slicer;
	VariableSliceFilter* variableSlicer;

};