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

#define oriented_y 0
#define oriented_x 1

//生成面状支撑结构
class SupportStructurePlane :
    public SupportStructure
{
public:
    SupportStructurePlane();
    //生成面状支撑结构(放在最后执行,必须先设置SetLayer)
    void GenerateSupportStructure() override;
    //设置支撑结构间隔(默认3mm)
    void SetInterval(double input);       
    //获取支撑结构间隔
    double GetInterval();                       
    //设置支撑结构厚度(默认1mm)
    void SetThickness(double input);     
    //获取支撑结构厚度
    double GetThickness();         
    //设置曲面与支撑结构的厚度(默认0.4mm)——留空防止曲面打印时喷嘴与支撑结构干涉
    void SetCurveThickness(double input);
    //获取曲面与支撑结构的厚度
    double GetCurveThickness();
    //是否生成边缘支撑(默认是)
    void SetGenerateBoundarySupport(bool flag = true);      
    //是否生成墙壁厚度(默认否):生成厚度才能用于第三方切片软件对支撑结构进行切片
    void SetGenerateSupportThickness(bool flag = false);    
    //设置支撑结构朝向(默认0:沿Y轴方向，1:沿X轴方向)
    void SetSupportOriented(int input = 0);
    //设置参数
    void SetSettings(Settings* input);
   
private:
    bool   isGenerateBoundary = true;   //生成边缘支撑
    bool   isGenerateThickness = false; //生成墙壁厚度
    double interval = 3;                //支撑结构间隔mm
    double thickness = 1;               //支撑面厚度mm
    double curveThickness = 0.4;        //支撑面偏移值
    int oriented = oriented_y;          //支撑结构朝向
};

