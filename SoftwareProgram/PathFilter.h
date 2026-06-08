#pragma once
#include "FunctionFilter.h"
#include <vtkActor.h>
#include <vtkDoubleArray.h>
#include <vtkDijkstraGraphGeodesicPath.h>
#include <vtkPointData.h>
#include <vtkContourFilter.h>
#include <vtkLookupTable.h>
#include <vtkPolyDataMapper.h>
#include <vtkTriangleFilter.h>
#include <vtkIdTypeArray.h>
#include <vtkDoubleArray.h>
#include <vtkPolyDataCollection.h>
#include <vtkMath.h>
#include <vtkIdList.h>

//生成单层表面路径(慢方法，弃用)
class PathFilter :
    public FunctionFilter
{
public:
    PathFilter();
    /*
    * @brief 为一层表面生成路径规划
    * @param input：一层表面， zeropoint：生成测地线的参考点
    */
    void Filter(vtkPolyData* input);
    void Filter(vtkAlgorithmOutput* input);
    /*
    * @brief 为一层表面生成一个由逐条等高线组成的等高线集合，等高线中的顶点带有2D属性（高度值，所在线中的顺序）
    * @param polyData：一层表面数据
    * @return contourCollection：逐条等高线集合，使用get方法获取
    */

    void SetZeroPoint(vtkIdType input);
    void SetZeroPointToCenter(vtkPolyData* input);
    void SetSliceModeToPoint();
    void SetSliceModeToXaxis();
    void SetSliceModeToYaxis();
    void SetSliceModeToZaxis();
    void SetSliceMode(int m);
    vtkActor* GeodesicDistanceField();
    vtkContourFilter* GetContour();
    double GetNumberOfContour();
    vtkPolyDataCollection* GetContourCollection();
    
private:
    double scalarRange[2] = { 0,0 };
    //喷嘴半径
    double radius; 
    vtkIdType zeroIdx;
    bool isSetZero;
    int sliceMode;
    double nContour;
    vtkContourFilter* isocontour;
    vtkPolyDataCollection* contourCollection;
};

