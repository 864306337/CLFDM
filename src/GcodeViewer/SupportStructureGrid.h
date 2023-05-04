#pragma once
#include "SupportStructure.h"
#include <vtkFeatureEdges.h>
#include <vtkPlane.h>
#include <vtkPlaneSource.h>
#include <vtkBandedPolyDataContourFilter.h>
#include <vtkClipPolyData.h>
#include <vtkCutter.h>
#include <vtkCellArray.h>
#include <vtkThresholdPoints.h>
#include <vtkAppendPolyData.h>
#include <vtkTriangleFilter.h>
#include <vtkLinearExtrusionFilter.h>
#include <vtkPolyDataNormals.h>

#include "Utility.h"
#include "OffsetFilter.h"

class SupportStructureGrid :
    public SupportStructure
{
public:
    SupportStructureGrid();
    //生成网格支撑结构(最后调用，必须先设置layer)
    void GenerateSupportStructure() override;
    //设置网格间隔(默认3mm)
    double SetInterval(double input);
    //获取网格间隔
    double GetInterval(double input);
    //设置曲面厚度(默认0.4mm)
    double SetCurveThickness(double input);
    //获取曲面厚度
    double GetCurveThickness(double input);
    //是否生成边缘(默认是)
    void SetGenerateBoundarySupport(bool flag = true);
    //设置参数
    void SetSettings(Settings* input) override;
protected:
    //在XOY平面上根据标量属性生成等高线
    vtkSmartPointer<vtkPolyData> GenerateContour(vtkPolyData* xoy);
    //根据等高线生成墙壁(oriented:0代表X方向，1代表Y方向)
    vtkSmartPointer<vtkPolyData> GenerateWall(vtkPolyData* contourEdge,int oriented);
private:
    double interval = 3;
    double thickness = 0.4;
    bool isGenerateBoundary = true;
    double height = 0;  //记录模型包围盒高度
};

