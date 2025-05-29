#pragma once
#include "FunctionFilter.h"
#include <vtkSmoothPolyDataFilter.h>
#include <vtkTriangleFilter.h>
#include <vtkPolyDataNormals.h>
#include <vtkDataArray.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkMath.h>
#include <vtkCleanPolyData.h>
#include <vtkPolyDataConnectivityFilter.h>
//#include <vtkIsotropicDiscreteRemeshing.h>
#include <vtkIdFilter.h>
#include <vtkFeatureEdges.h>
#include <vtkWarpVector.h>
#include <vtkQuadricDecimation.h>
#include <vtkFillHolesFilter.h>
#include <vtkMath.h>
#include <vector>

#include "Utility.h"
//曲面偏置功能
class OffsetFilter :
    public FunctionFilter
{
public:
    OffsetFilter();
    /*
    * @brief （支持上表面和下表面通用）将基础表面沿着顶点法向量的反方向偏移一个层厚距离，并输出经过自交修复和翘面修复后的偏置面
    * @param input：用于偏置的基础上表面或者下表面，（偏移层厚默认0.4，可以自定义层厚）
    * @return outputdata:偏置面
    */
    void Filter(vtkPolyData* input);
    /*
    * @brief 将基础上表面沿着顶点法向量的反方向，向下偏移一个层厚距离，输出修复后的偏置面
    * @param base：用于偏置的基础上表面，偏移层厚默认0.4，可以自定义层厚
    * @return offsetBottomData：上表面偏置面
    */
    void OffsetTopSurface(vtkPolyData* base);
    //TODO:向上和向下偏置表面的代码都是几乎复制于Filter，可以修改为复用
    /*
    * @brief 将基础下表面沿着顶点法向量的反方向，向上偏移一个层厚距离，输出修复后的偏置面
    * @param base：用于偏置的基础下表面，偏移层厚默认0.4，可以自定义层厚
    * @return offsetBottomData：下表面偏置面
    */
    void OffsetBottomSurface(vtkPolyData* base); //TODO:底面偏置出现了非流行边的问题，继续寻找解决方法，突出的三角形无法通过自交修复解决
    //设置切层层厚
    void SetThickness(double input);
    double GetThickness();
    //设置偏置前简化操作的次数上限
    void SetDecimationTimes(int times);
    //设置严格的偏移面修复策略，默认false
    void SetStrictRepire(bool flag);
    //设置偏移后是否做Remesh操作，默认false
    //TODO:Remesh功能还要修复测试，主要是偏移面remesh也会出问题
    void SetRemeshOn(bool flag);
    //向上偏置切片
    void OffsetSurfaceUpward(vtkPolyData* base);

    void SetRemeshNumberOfPoints(int input);

    vtkPolyData* GetOffsetTopData();
    vtkPolyData* GetOffsetBottomData();
    vtkPolyData* GetUpwardData();

    void Initialize();
protected:
    //修复翘三角形问题
    vtkPolyData* FixWarpedTriangle(vtkPolyData* input);
    //修复自交三角形问题
    vtkPolyData* FixSelfIntersection(vtkPolyData* input);
    //修复非流行边问题
    vtkPolyData* FixNonManifold(vtkPolyData* input);
    //Remesh操作
    //vtkPolyData* Remesh(vtkPolyData* input);
private:
    double thickness = 0.4;             //切层层厚，即偏移距离
    vtkPolyData* offsetTopData;         //上表面偏置面
    vtkPolyData* offsetBottomData;      //下表面偏置面
    vtkPolyData* upwardData;            //向上偏置切片
    int t = 0;                          //偏置计数器，计算偏置前进行简化的次数
    int times = 2;                      //控制简化操作的次数上限

    bool isStrict = false;              //定义偏移表面后是否采用严格的修复策略

    bool isRemesh = false;              //定义偏移表面后是否进行Remesh操作

    vtkMath* math;
    struct Edge
    {
        vtkIdType cellId;
        vtkIdType edgePt1;
        vtkIdType edgePt2;
    };

    int nps = 0; //Remesh时设置remesh的顶点数
};

