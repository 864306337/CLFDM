#pragma once
#include "FunctionFilter.h"
#include "Utility.h"

#include <vtkDoubleArray.h>
#include <vtkPolyDataNormals.h>
#include <vtkDataArray.h>
#include <vtkCellData.h>
#include <vtkCellArray.h>
#include <vtkPointSet.h>
#include <vtkIdList.h>
#include <vtkMath.h>
#include <vtkPoints.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkCharArray.h>
#include <vtkPointData.h>
#include <vtkMath.h>
#include <vtkThreshold.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkFillHolesFilter.h>
#include <vtkQuadricDecimation.h>
#include <vtkCleanPolyData.h>
#include <vtkExtractSelection.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>
#include <vtkUnstructuredGrid.h>
#include <vtkIdTypeArray.h>
#include <vtkOBBTree.h>

#include <set>
#include <queue>
#include <cmath>
#include <Windows.h>
using namespace std;

class ExtractSurfaceFilter :
    public FunctionFilter
{
public:
    ExtractSurfaceFilter();
    /*
    * @brief 根据面片夹角进行区域增长法提取模型的上表面
    * @param input:完整的封闭模型
    * @return outputData：模型的上表面 , polyData：完整模型，对通过Cell属性0和1标识是否上表面
    */
    void Filter(vtkPolyData* input);
    /*
    * @brief （过时弃用）根据面片法向量的Z分量是否大于0判断上表面
    * @param input：来自GetOutputPort()的数据
    * @return outputData：模型的上表面
    */
    void FilterOld(vtkPolyData* input);
    /*
    * @brief 区域增长发提取模型上表面，方法效果与Filter一致
    * @param input：完整的封闭模型
    * @return topData：模型的上表面
    */
    void ExtractTopSurface(vtkPolyData* input);
    /*
    * @brief 区域增长法提取模型下表面
    * @param input：完整的封闭模型（输入必须是经过上表面提取后的this->GetPolyData()的数据）
    * @return bottomData：模型的下表面
    */
    void ExtractBottomSurface(vtkPolyData* input);
    /*
    * @brief 提取模型的侧面，通过简单的排除法实现，即提取排除上下表面后的剩余面
    * @param input:完整的封闭模型（输入必须是经过上表面和下表面提取后的this->GetPolyData()的数据）)
    * @return sideData：模型的侧表面
    */
    void ExtractSideSurface(vtkPolyData* input);
    //设置面片夹角阈值
    void SetTheshold(double t);
    double GetTheshold();
    //设置上表面填孔的最大孔洞半径
    void SetHoleSize(double s);
    double GetHoleSize();
    //设置孔洞包围边最大值
    void SetNumHoleEdges(double n);
    int GetNumHoleEdges();
    //设置是否填孔操作的开关
    void SetFillHoleOn(bool value);
    //设置三角形削减比例
    void SetReduction(double r);
    //根据polyData的三角形面片数量来调整削减比例
    //TODO：寻找自适应策略调整模型简化的参数
    void SetReduction(vtkPolyData* source);
    double GetReduction();
    //设置是否网格简化操作的开关
    void SetDecimationOn(bool value);
    //设置最大提取角度
    void SetMaxAngle(double angle);
    //获取最大提取角度
    double GetMaxAngle();
    //设置下表面夹角阈值
    void SetBottomThreshold(double t);
    //获取下表面夹角阈值
    double GetBottomThreshold();
    //设置层厚
    void SetThickness(double t);
    //获取层厚
    double GetThickness();
    //获取标记好上表面Cell的polyData
    vtkPolyData* GetPolyData();
    //获取上表面polyData
    vtkPolyData* GetTopSurface();
    //获取下表面polyData
    vtkPolyData* GetBottomSurface();
    //获取侧面polyData。（警告：必须先执行完提取上表面和下表面后才能取出正确的侧面）
    vtkPolyData* GetSideSurface();

protected:
    bool Condition(vtkIdType cellId, vtkIdType neiCellId);
    bool BottomCondition(vtkIdType cellId, vtkIdType neiCellId);
    bool CellCenter(vtkIdType id, double center[3]);
    //提取除了标记为上下表面以外的面
    vtkPolyData* ExtractSide(vtkPolyData* input);
    //获取提取上下表面的种子点
    void ComputeSeed();
private:
    //薄壳模型的顶面
    vtkPolyData* topData;
    //薄壳模型的底面
    vtkPolyData* bottomData;
    //薄壳模型的侧面
    vtkPolyData* sideData;

    bool isFillHole = true;
    bool isDecimation = true;

    const double z[3] = { 0,0,1 };
    vtkDoubleArray* cellNormals;
    vtkDoubleArray* pointNormals;

    vtkMath* math;
    //面片夹角阈值
    double threshold;
    //上表面填孔尺寸(最大孔洞半径)
    double holeSize;
    //孔洞包围边最大值
    int nHoleEdges;
    //削减三角形的比例，削减比例为0.0到1.0,表示削走多少比例，不是削剩多少比例
    double reduction;
    //最大提取角度(需根据五轴打印机的平台旋转最大角度进行调整)
    double maxAngle;
    //下表面区域增长法夹角阈值
    double bottomThreshold;
    //层厚
    double thickness;

    struct Edge
    {
        vtkIdType cellId;
        vtkIdType edgePt1;
        vtkIdType edgePt2;
    };

    double topSeed[3]; //上表面种子点
    double bottomSeed[3]; //下表面种子点
};

