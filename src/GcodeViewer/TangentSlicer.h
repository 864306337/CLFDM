#pragma once
#include "FunctionFilter.h"
#include "PlaneSlicer.h"
#include "GeneratePathFilter.h"
#include "GeodeticFieldFilter.h"
#include "IsoContourFilter.h"
#include "PathStrategy/VariablePathFilter.h"
#include "Utility.h"

class TangentSlicer :
    public FunctionFilter
{
public:
    TangentSlicer();
    //执行切向路径规划算法(包括边界支撑平面切片以及曲面支撑切向路径生成)
    void Start(vtkSmartPointer<vtkPolyData> brim, vtkSmartPointer<vtkPolyData> boundary, vtkSmartPointer<vtkPolyData> curve);
    //获取有序规划的平面切片路径点(结构：层集->路径集->路径点集->顶点坐标信息)
    vector<vector<vector<PlaneNode>>> GetPlanPaths();
    //获取曲面打印路径点
    Paths GetCurvePaths();
private:
    vtkPoints* GetBoundarySourcePoints(vtkPolyData* layer);

private:
    vector<vector<vector<PlaneNode>>> planePaths;        //平面路径数据结构(结构：层集->路径集->路径点集->顶点坐标信息)
    Paths curvePaths;                                    //切向曲面路径数据结构
};


