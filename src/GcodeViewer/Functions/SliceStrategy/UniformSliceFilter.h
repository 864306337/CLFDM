#pragma once
#include "Utility.h"
#include "FunctionFilter.h"
#include <vtkPolyDataCollection.h>
#include <vector>
typedef Mesh::Property_map<vertex_descriptor, Point_2> UV_map;

class UniformSliceFilter :
    public FunctionFilter
{
public:
    UniformSliceFilter();

    //设置切片模式
    void SetSliceMode(int m);
    void SetSliceModeToUpward();
    void SetSliceModeToDownward();
    void SetSliceModeToTwoDirection();

    //设置层厚
    void SetThickness(double t);

    //设置Remesh
    void SetRemesh(bool flag, double length = 1.0f);

    //设置提取上下表面的角度阈值
    void SetFeatureAngle(double top = 20.0f, double bottom = 20.0f);

    //设置待切片模型
    void SetInput(vtkPolyData* data);

    //执行切片处理
    void Excute();

    //执行
    void Filter(vtkPolyData* input) override;

    //获取切片结果
    vtkPolyDataCollection* GetLayers();

    //获取结果数据集合
    vtkPolyDataCollection* GetResultLayers();

    //获取结果模型数据
    vtkPolyData* GetResultLayersData();

    //设置参数
    void SetSettings(Settings* input) override;

private:
    std::vector<vtkPolyData*> ExcuteUpwardSlicer();
    std::vector<vtkPolyData*> ExcuteDownwardSlicer();
    std::vector<vtkPolyData*> ExcuteTwoDirectionSlicer();

    vtkPolyData* ExtractTopSurface(vtkPolyData* data);
    vtkPolyData* ExtractBottomSurface(vtkPolyData* data);
    vtkPolyData* GenerateMapSurface(vtkPolyData* sourceSurface, vtkPolyData* targetSurface);

    vtkPolyData* Clip(vtkPolyData* origin, vtkPolyData* clipper);
    vtkPolyData* Split(vtkPolyData* origin, vtkPolyData* splitter);
    vtkPolyData* Difference(vtkPolyData* origin, vtkPolyData* minus);

    std::vector<vtkIdType> ComputeCorner(vtkPolyData* polyData);
    vtkSmartPointer<vtkPolyData> CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map);
    float Area(double* p1, double* p2, double* p3);

private:
    int mode = 0;   //0:从底向上切片 1:从顶向下切片 2:从两边向内切

    double thickness = 0.4;

    bool isRemesh = false;
    double remeshTargetLenth = 1.0f;
    double topAngle = 20.0f;
    double bottomAngle = 20.0f;
    vtkIdType topSeedId = -1;       //顶面提取的种子id
    vtkIdType bottomSeedId = -1;    //底面提取的种子id

    vtkSmartPointer<vtkPolyData> topSurface;
    vtkSmartPointer<vtkPolyData> bottomSurface;
    vtkSmartPointer<vtkPolyData> mapSurface;

    vtkSmartPointer<vtkPolyDataCollection> layers;
};

