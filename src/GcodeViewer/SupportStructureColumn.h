#pragma once
#include "SupportStructure.h"

#include <vector>
#include <set>
#include <vtkFeatureEdges.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkAppendPolyData.h>
#include <vtkTubeFilter.h>
#include <vtkConeSource.h>
#include <vtkTupleInterpolator.h>
#include <vtkKdTreePointLocator.h>
#include <vtkPolyDataCollection.h>

#include "Utility.h"
#include "GeneratePathFilter.h"
#include <Windows.h>
using namespace std;

struct SNode    //柱子起止点坐标
{
    double origin[3];
    double target[3];
};

//生成柱状支撑结构
class SupportStructureColumn :
    public SupportStructure
{
public:
    SupportStructureColumn();
    /*
    * @brief  生成柱状支撑结构(必须先设置SetLayer和SetPath\SetPaths\SetSortPath,SetSortedPath最优)
    * @return 支撑结构vtkPolyData
    */
    void GenerateSupportStructure() override;
    //设置柱子密度(默认4mm)
    void SetDensity(double input);     
    //获取柱子密度
    double GetDensity();      
    //设置削尖圆台高度(默认2mm)
    void SetHeight(double input);      
    //获取削尖圆台高度
    double GetHeight();               
    //设置圆柱上端半径(默认1.2mm)
    void SetTopRadius(double input);  
    //获取圆柱上端半径
    double GetTopRadius();          
    //设置圆柱下端半径(默认1.2mm)
    void SetBottomRadius(double input);
    //获取圆柱下端半径
    double GetBottomRadius(); 
    //设置圆柱边数(默认12)
    void SetColumnSides(int input);   
    //获取圆柱边数
    int GetColumnSides();              
    //设置单层路径集合
    void SetPaths(vtkPolyDataCollection *input); 
    //获取单层路径集合
    vtkPolyDataCollection* GetPaths();                             

    void SetSortedPath(GeneratePathFilter* input);

private:
    Utility* u = Utility::GetInstance();

    vtkPolyDataCollection* paths;

    GeneratePathFilter* pathFilter;

    double density = 4; //柱子密度 mm
    double height = 2; // 柱子高度 mm
    double topRadius = 1.2; //柱子上半径 mm
    double bottomRadius = 1.2; //柱子下半径 mm
    int sides = 12; //柱子的边数 
};

