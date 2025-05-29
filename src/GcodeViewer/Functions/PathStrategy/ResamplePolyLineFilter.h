#pragma once
#include "FunctionFilter.h"
#include <vtkCardinalSpline.h>
#include <vtkSplineFilter.h>
#include <vtkLineSource.h>
#include <vtkDoubleArray.h>
#include <vtkTriangleFilter.h>

class ResamplePolyLineFilter :
    public FunctionFilter
{
public:
    ResamplePolyLineFilter();
    //执行等分
    void Filter(vtkPolyData* input);
    //设置细分数量
    void SetNumberOfSubdivision(int num);
    //获得曲线总长度
    double GetTotalLength();
    //执行等分(无属性值)
    void Compute(vtkPolyData* input);
    //执行等分(对属性值也插值)
    void Compute(vtkPolyData* input, vtkDoubleArray* field);
    //获取插值的属性值
    vtkSmartPointer<vtkDoubleArray> GetInterpolateAttrib();
private:
    int numOfSub = -1;                          //细分数量
    double length = 0;                          //曲线总长度
    vtkSmartPointer<vtkDoubleArray> attrib;     //插值属性值
};

