#pragma once
#include "SupportStructure.h"
#include "Settings.h"
#include "OffsetFilter.h"

//生成曲面打印路径（包括生成切向打印曲面与平面打印边界支撑两部分）
class SupportStructureCurve :
    public SupportStructure
{
public:
    SupportStructureCurve();
    //生成支撑结构(需要先调用SetLayer)
    void GenerateSupportStructure() override;
    //设置生成支撑面的方法为朝法向量反方向偏移
    void SetSupportCurveToNormalDirection();
    //设置生成支撑面的方法为垂直向下偏移
    void SetSupportCurveToZAxisDirection();
    //设置曲面层厚(底面偏移值)
    void SetThickness(double input);
    //设置边界支撑厚度
    void SetWallThickness(double input);
    //为支撑生成器传入设置
    void SetSettings(Settings* input);
    //获取曲面支撑部分(用于生成切向路径)
    vtkSmartPointer<vtkPolyData> GetCurveSupport();
    //获取平面支撑部分(用于生成平面切片)
    vtkSmartPointer<vtkPolyData> GetBoundarySupport();
    //获取底座支撑部分(用于生成底面支撑)
    vtkSmartPointer<vtkPolyData> GetBrimSupport();
private:
    double thickness = 0.4;                     //曲面层厚(底面偏移值)
    unsigned int method = 0;                    //支撑曲面的生成方法
    double wallThickness = 2;                   //边界支撑厚度

    vtkSmartPointer<vtkPolyData> curve;        //曲面支撑
    vtkSmartPointer<vtkPolyData> boundary;     //边缘支撑
    vtkSmartPointer<vtkPolyData> brim;         //底座支撑
};

