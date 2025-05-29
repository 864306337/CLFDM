#pragma once
#include "BaseFunction.h"
#include "SliceStrategy/SliceStrategy.h"

#define UniformSlicer 0
#define VariableSlicer 1
#define PlaneSourceSlicer 2
#define CustomUniformSlicer 3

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
	//平面切片
	void ExecutePlaneSlicer();
	//执行自定义等厚度曲面切片
	void ExecuteCustomUniformSlicer();

private:
	SliceStrategy* slicer;
};
