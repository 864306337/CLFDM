#pragma once
#include "FunctionFilter.h"
#include "VariablePathFilter.h"

//变宽度路径规划器，负责对所有变层厚切片执行变宽度算法处理
class VariablePathPlanningFilter :
    public FunctionFilter
{
public:
    VariablePathPlanningFilter();
    ~VariablePathPlanningFilter();
    //保存设置
    virtual void SetSettings(Settings* input);
    /*
    * @brief 路径规划总执行函数
    * @param input: 各层切片集合
    */
    virtual void Filter(vtkPolyDataCollection* input) override;
    //对切片执行Remesh
    void SetRemeshOn(bool flag);
    //获取所有层的打印路径，层次:层——路径——路径点
    vector<vector<pathNode>> GetPrintPaths();
    //所有层的路径polyData集合（每层polydata都是用线连接起来的路径）
    vector<vtkPolyData*> GetPathsPolyData();
    //设置路径规划模式
    void SetPathPatternMode(int mode);
    //获取路径规划单个vtkPolyData结果
    vtkPolyData* GetOutputData() override;

private:
    //设置Remesh的目标边长
    void SetRemeshParameter(double param);
    /*
    * @brief 处理交替样式
    * @param layer: 单个层片
    * @param index: 层片编号
    * @return 是否成功
    */
    bool ComputeCombinePattern(vtkPolyData* layer, int index);
    /*
    * @brief 处理边界样式
    * @param layer: 单个层片
    * @param index: 层片编号
    * @return 是否成功
    */
    bool ComputeBoundaryPattern(vtkPolyData* layer, int index);
    /*
    * @brief 处理轴向样式
    * @param layer: 单个层片
    * @param index: 层片编号
    * @return 是否成功
    */
    bool ComputeAxisPattern(vtkPolyData* layer, int index);

private:
    Settings* settings;             //私有设置的暂存件
    
    vtkPolyDataCollection* layers;   //各层切片

    Utility* u = Utility::GetInstance();

    bool isRemeshOn = true;

    vector<vector<pathNode>> printPaths;                //所有层的打印路径，层次:层——路径——路径点

    vector<vtkPolyData*> pathsPolyData;                 //所有层的路径polyData集合

    int patternMode = 0;	                            //路径规划模式

    double remeshParameter = 1.0;                       //Remesh目标边长
};

