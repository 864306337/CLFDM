#pragma once
#include "FunctionFilter.h"
//基于VTK实现的曲面切片器，能够将切片后的模型补上切面作为空缺面
class ClipFilter :
    public FunctionFilter
{
public:
    ClipFilter();
    ClipFilter(vtkPolyData* originModel);
    //设置原始被切割的模型
    void SetOriginalModel(vtkPolyData* input);
    /*
    * @brief 切片功能(需已设置原始模型)
    * @param input:用于切片的模型
    */
    void Filter(vtkPolyData* input);
    /*
    * @brief 切片功能(需已设置原始模型)
    * @param input:用于切片的Filter接口
    */
    void Filter(vtkAlgorithmOutput* input);
    /*
    * @brief 切片功能(利用隐式函数作为切片器)
    * @param originModel:被切片的原始模型
    * @param slicer:切片器模型
    */
    void Filter(vtkPolyData* originModel, vtkPolyData* slicer);

    void SetTolerance(double input);
    double GetTolerance();
    
    vtkPolyData* GetOutputData();
    vtkPolyData* GetClippedOutputData();

    vtkAlgorithmOutput* GetOutputPort();
    vtkAlgorithmOutput* GetClippedOutputPort();

private:
    double tolerance;

    vtkSmartPointer<vtkPolyData> clippedOutputData;
    vtkSmartPointer<vtkAlgorithmOutput> clippedOutputPort;
};

