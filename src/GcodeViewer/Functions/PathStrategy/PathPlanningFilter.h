#pragma once
#include "FunctionFilter.h"
#include "GeodeticFieldFilter.h"
#include "IsoContourFilter.h"
#include "GeneratePathFilter.h"
//#include <vtkIsotropicDiscreteRemeshing.h>
#include <vtkPolyDataCollection.h>
#include <vtkFeatureEdges.h>
#include <vtkActorCollection.h>
#include <vtkPlane.h>
#include <vtkCutter.h>
#include <vtkLoopSubdivisionFilter.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkButterflySubdivisionFilter.h>
#include "Settings.h"

#define REMESH_BEFORE_PLANNER

constexpr int MIX_PATTERN = 0;
constexpr int BOUNDARY_PATTERN = 1;
constexpr int AXIES_PATTERN = 2;

class PathPlanningFilter : public FunctionFilter
{
public:
    PathPlanningFilter();
    /*
    * @brief 根据各层切片进行路径规划
    * @param input:各层切片集合
    */
    void Filter(vtkPolyDataCollection* input);
    //获取各层路径规划的可视化结果对象
    vtkActorCollection* GetPaths();
    //对切片执行Smooth(默认开启，在Remesh前执行)
    void SetSmoothOn(bool flag);
    //计算测地距离场前Remesh（默认开启）
    void SetRemeshOn(bool flag);
    //路径规划前细化（默认关闭，在Remesh操作后执行）
    void SetSubdivision(bool flag);
    //设置路径相连,默认false
    void isVisualizeThePath(bool flag);
    //设置路径宽度(默认0.4mm)——与喷嘴直径一致
    void SetPathWidth(double width);
    //获取所有层的打印路径，层次:层——路径——路径点
    virtual vector<vector<pathNode>> GetPrintPaths() override;
    //所有层的路径polyData集合（每层polydata都是用线连接起来的路径）
    virtual vector<vtkPolyData*> GetPathsPolyData() override;
    //设置路径规划模式
    void SetPathPatternMode(int mode);
    //设置使用CGAL测地距离生成器(默认使用VTK)
    void SetCGALMode(bool flag);
    //获取路径规划单个vtkPolyData结果
    vtkPolyData* GetOutputData() override;
    //输入设置
    void SetSettings(Settings* input);
    /*
  * @brief 根据路径样式生成用于测地距离场计算的源点
  * @param layer:单层切片模型，执行后会修改模型
  * @param type:路径规划样式
  * @return 用于测地距离场计算的顶点集合
  */
    vtkPoints* GetGeodesicSourcePoints(vtkPolyData* layer, PathType type = PathType::Boundary);


protected:
    /*
    * @brief 设置路径规划模式为边界
    * @param layer:当前层
    * @return 用于生成测地距离场的参考边界
    */
    vtkPolyData* SetPathModeToBoundary(vtkPolyData* layer);
    /*
    * @brief 设置路径规划模式为X轴(穿过AABB的中间)
    * @param layer:当前层
    * @return 用于生成测地距离场的参考边界
    */
    vtkPolyData* SetPathModeToXaxis(vtkPolyData* layer);
    /*
    * @brief 设置路径规划模式为Y轴(穿过AABB的中间)
    * @param layer:当前层
    * @return 用于生成测地距离场的参考边界
    */
    vtkPolyData* SetPathModeToYaxis(vtkPolyData* layer);
    /*
    * @brief 检查切片合法性
    * @param vtkPolyData 切片数据
    * @return 合法性
    */
    bool Verify(vtkPolyData* layer);
    //设置Remesh的目标边长
    void SetRemeshParameter(double param);

private:
    //边界样式源点提取
    vtkPoints* GetBoundarySourcePoints(vtkPolyData* layer);
    //X轴向样式源点提取
    vtkPoints* GetXAxisSourcePoints(vtkPolyData* layer);
    //Y轴向样式源点提取
    vtkPoints* GetYAxieSourcePoints(vtkPolyData* layer);
    
    
private:
    vtkPolyDataCollection* layers; //各层切片

    vtkActorCollection* paths; //各层路径规划Actor

    Utility* u = Utility::GetInstance();

    bool isSmoothOn = true;

    bool isRemeshOn = true;

    bool isSubdivision = false;

    bool isPathVisualize = false;

    vector<vector<pathNode>> printPaths;                //所有层的打印路径，层次:层——路径——路径点
    
    vector<list<list<pathNode>>> linkedPaths;           //所有层的链接路径，层次:层——路径集合——单条路径——路径点

    vector<vtkPolyData*> pathsPolyData;                 //所有层的路径polyData集合

    double pathWidth = 0.4;

    int patternMode = 0;	                            //路径规划模式

    double remeshParameter = 1.0;                       //Remesh目标边长

    bool cgalMode = false;                              //CGAL增强测地距离计算模式
};

