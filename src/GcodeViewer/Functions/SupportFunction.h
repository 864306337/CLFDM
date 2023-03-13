#pragma once
#include "BaseFunction.h"
#include "SupportStructurePlane.h"
#include "SupportStructureGrid.h"
#include "PlaneSlicer.h"

#define PlaneSupport 0
#define GridSupport 1
#define NonSupport 2

class SupportFunction : public BaseFunction
{
public:
	SupportFunction();
	~SupportFunction();

	void Execute() override;
	void Recover() override;
	void UpdateParameter(int index, double value) override;

private:
	//墙壁支撑结构
	void ExecutePlane();
	//网格支撑结构
	void ExecuteGrid();
	//无支撑结构
	void ExecuteNone();

private:
	SupportStructurePlane* plane;
	SupportStructureGrid* grid;
	PlaneSlicer* slicer;
};