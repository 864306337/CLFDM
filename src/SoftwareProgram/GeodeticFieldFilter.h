#pragma once
#include "FunctionFilter.h"
#include <vtkDataArray.h>
#include <vtkDoubleArray.h>
#include <vtkIdList.h>
#include <vtkDijkstraGraphGeodesicPath.h>
#include <vtkSmartPointer.h>
#include <vtkMath.h>
#include <vtkPointData.h>
#include <vtkPolyDataNormals.h>
#include <vtkCleanPolyData.h>
#include <set>
#include <exception>
#include <vtkSmoothPolyDataFilter.h>
#include "Utility.h"
#include "vtkFastMarchingGeodesicDistance.h"

class GeodeticFieldFilter :
    public FunctionFilter
{
public:
    GeodeticFieldFilter();
    //多源点测地距离场
    void Filter(vtkPolyData* input, vtkPoints* points);
    void Filter(vtkPolyData* input, vtkPolyData* boundry);
    //提取最高点作为源点
    void Filter(vtkPolyData* input);
    //获取测地距离场属性值
    vtkDoubleArray* getGeodeticField();
    //设置测地距离场计算模式(1:利用vtk快速匹配法,2:利用cgal更准确的方法)
    void SetComputeMode(int mode);
    //设置测地距离场计算模式为VTK快速匹配法
    void SetComputeModeToVTK();
    //设置测地距离场计算模式为CGAL更准确方法
    void SetComputeModeToCGAL();
    
private:
    vtkDataArray* field;
    vtkIdList* idList;
    int computeMode = 1; //1:vtk  2:cgal
};

