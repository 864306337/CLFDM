#pragma once
#include "FunctionFilter.h"
#include <vtkBandedPolyDataContourFilter.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkFloatArray.h>
#include <vtkDoubleArray.h>
#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkParametricSpline.h>
#include <vtkParametricFunctionSource.h>
#include <vtkKochanekSpline.h>
#include <vtkThreshold.h>
#include <vtkCardinalSpline.h>
#include <vtkSplineFilter.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkUnstructuredGrid.h>
#include <vtkThresholdPoints.h>
#include <vtkSCurveSpline.h>

#include <vector>
#include <set>
#include <list>
#include <Windows.h>
using namespace std;
//根据测地距离场计算等高线(接着GeodeticFieldFilter后使用)

struct Node 
{
public:
    vtkIdType id;
    double scalar;
    double point[3];

public:
    Node(){}
    Node(vtkIdType id, double scalar, double* point)
    {
        this->id = id;
        this->scalar = scalar;
        this->point[0] = point[0];
        this->point[1] = point[1];
        this->point[2] = point[2];
    }
};



class IsoContourFilter :
    public FunctionFilter
{
public:
    IsoContourFilter();
    /*
    * @brief 根据顶点属性值生成等高线，要求输入的polyData中的顶点数据包含标量属性
    * @param input:带有顶点标量属性的polyData输入， field：单独提取的标量属性场
    * @return outputData存储了等高线的各个顶点及等高线值标量属性，contourEdgeOutput存储了等高线顶点、连线以及各顶点的等高线标量属性值
    */
    void Filter(vtkPolyData* input,vtkDoubleArray* field);
    //输出等高线生成的信息都控制台
    void PrintInfomation();
    //获取生成的等值线模型
    vtkPolyData* GetContourEdgePolyData();
    //TODO:尝试自己实现等高线的绘制
    vtkPolyData* DIYFIlter(vtkPolyData* input, vtkDoubleArray* field);
    // 设置等高线之间的间隔，=路径的厚度，=喷头的直径
    void SetDiameter(double t);
    // 获取等高线之间的间隔，=喷头的直径
    double GetDiameter();
    //获取测地距离场值范围
    double* GetRange();
    //获取等值线数量
    vtkIdType GetNumberofContours();
    //获取等值线的值集
    double* GetValues();
    //获取等高线polyData的actor
    vtkActor* GetColorActor();
    //获取等高线顶点连线的actor
    vtkActor* GetEdgeActor();
    //获取输入的polydata
    vtkPolyData* GetPolyData();

protected:
    //TODO:平滑路径
    vtkPolyData* SmoothPath(vtkPolyData* input);

private:
    //包含由各等高线的顶点，顶点属性是等高线的值
    vtkPolyData* contourEdgeOutput;
    //层厚
    double diameter = 0.4; //0.4mm;
    //测地距离场范围
    double *range;

    struct _Edge
    {
        vtkIdType cellId;
        vtkIdType edgePt1;
        vtkIdType edgePt2;
    };

    struct _Point
    {
        double x;
        double y;
        double z;
    public:
        _Point() {}
        _Point(double* p) { this->x = p[0]; this->y = p[1]; this->z = p[2]; }
    };

    //等高线polyData的actor
    vtkActor* colorActor;
    //等高线顶点连线的actor
    vtkActor* edgeActor;

    //输出信息
    //等高线数量
    vtkIdType nContours = 0;
    vtkIdType nLines = 0;
    vtkIdType nPoints = 0;
    double* values;
};

