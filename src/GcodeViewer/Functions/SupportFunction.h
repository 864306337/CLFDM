#pragma once
#include "BaseFunction.h"
#include "SupportStructurePlane.h"
#include "SupportStructureGrid.h"
#include "SupportStructureCurve.h"
#include "PlaneSlicer.h"
#include "TangentSlicer.h"

#define PlaneSupport 0
#define GridSupport 1
#define TangentSupport 2
#define NonSupport 3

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
	//切向曲面支撑结构
	void ExecuteTangent();
	//无支撑结构
	void ExecuteNone();

private:
	SupportStructurePlane* plane;
	SupportStructureGrid* grid;
	SupportStructureCurve* tangent;
	PlaneSlicer* slicer;
	TangentSlicer* tangentSlicer;
};