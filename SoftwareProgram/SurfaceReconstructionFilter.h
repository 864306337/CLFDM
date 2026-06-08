#pragma once
#include "FunctionFilter.h"
#include <vtkConnectivityFilter.h>
#include <vtkTransform.h>
#include <vtkTransformFilter.h>
#include <vtkDelaunay2D.h>
#include <vtkSelectPolyData.h>
#include <vtkDataArray.h>
#include <vtkDoubleArray.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkBoundedPointSource.h>
#include <vtkTriangleFilter.h>
#include <vtkLinearSubdivisionFilter.h>
//通过边界顶点重建整个表面
class SurfaceReconstructionFilter :
    public FunctionFilter
{
public:
    SurfaceReconstructionFilter();
    /*
    * @brief 为XOY平面的轮廓线重建平面
    * @input 轮廓线
    */
    void Filter(vtkPolyData* input);
    //\brief 利用边界点集重建平面
    //\param input：输入边界点集，normalDirection：通过PCA得到的点集的法向
    //\return 重建后被边界点集包围的平面
    void Filter(vtkPolyData* input, double* normalDirection);
    void Filter(vtkAlgorithmOutput* input, double* normalDirection);

    void SetRecontrustionLevel(int level);
    void SetSubdivisionLevel(int level);

private:
    //重建平面时采用多少级别的随机采样点：level * 边界点个数，默认2
    int recontrustionLevel;
    //三角细分的级别，默认1
    int subdivisionLevel;
};

