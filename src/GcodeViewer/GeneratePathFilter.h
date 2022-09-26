#pragma once
#include "FunctionFilter.h"
#include "IsoContourFilter.h"
#include "Actor.h"
#include "Utility.h"

#include <vtkThresholdPoints.h>
#include <vtkPolyDataNormals.h>
#include <vtkDataArray.h>
#include <vtkArrowSource.h>
#include <vtkGlyph3D.h>
#include <vtkLabeledDataMapper.h>
#include <vtkActor2D.h>
#include <vtkPolyDataCollection.h>
#include <vtkIdTypeArray.h>
#include <vtkThreshold.h>
#include <vtkFeatureEdges.h>
#include <vtkKdTreePointLocator.h>
#include <vtkCellLocator.h>
#include <vtkParametricSpline.h>
#include <vtkParametricFunctionSource.h>
#include <vtkKochanekSpline.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkPlaneSource.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkTriangleFilter.h>
#include <vtkCutter.h>
#include <list>
#include <vtkOBBTree.h>



//路径顶点结构体
struct pathNode
{
    vtkIdType id;
    double corrdinate[3];
    double normal[3];
    double scalar;

    pathNode(){}

    pathNode(vtkIdType i, double* p, double* n, double s)
    {
        id = i;

        corrdinate[0] = p[0];
        corrdinate[1] = p[1];
        corrdinate[2] = p[2];

        normal[0] = n[0];
        normal[1] = n[1];
        normal[2] = n[2];

        scalar = s;
    }

   
};

//根据等高线信息提取路径(接着IsoContourFilter后使用)
class GeneratePathFilter :
    public FunctionFilter
{
public:
    GeneratePathFilter();
    /*
    * @brief 根据等高线信息提取出路径规划信息，包括每条路径的顶点顺序，路径上的顶点坐标和法向量
    * @param input:表面等高线信息
    * @return 表面上每一条路径的顶点顺序和顶点法向量(每条路径之间尚未相连接起来)
    */
    void Filter(IsoContourFilter input);
    /*
    * @brief 根据等高线信息生成以双链表形式连接的路径
    * @param input:表面等高线信息
    * @param mode:路径模式，0代表边界模式，1代表X或Y轴模式
    * @return 一条完整的连接路径polydata
    */
    vtkPolyData* GenerateLinkedPath(IsoContourFilter input, int mode);
    /*
    * @brief 将修改过的linkedPath连接成完整路径的polydata
    * @param input:修改过的linkedPath数据（组合例如组合路径）
    * @param mode:路径模式，0代表边界模式，1代表X或Y轴模式
    * @return 可以用于可视化的路径polydata，同时printpath保持打印路径信息
    */
    vtkPolyData* GeneratePolyFromLinkedPath(list<list<pathNode>> input, int mode);
    //取出打印机喷嘴直径
    double GetDiameter();
    //获取提取出的等高线集合
    vtkPolyDataCollection* GetPaths();
    //输出双链表路径的信息
    void PrintLinkedPath();
    //输出双链表路径的信息,指定输出多少行
    void PrintLinkedPath(int lines);
    //获取用双链表链接起来的单切片层路径(list<list<pathNode>>)
    list<list<pathNode>> GetLinkedPaths();
    //获取用vector连接起来的打印路径(vector<pathNode>)
    vector<pathNode> GetPrintPath();
    //是否将路径连接成线后输出polydata用于可视化(很耗时,默认false)
    void isVisualizeThePath(bool flag);
    //获取等值线的范围
    double* GetContourRange();
    //获取打印路径连接好的polyData
    vtkPolyData* GetPrintPathPolyData();
protected:
    /// <summary>
    /// 获取当前顶点的邻接point和邻接cell
    /// </summary>
    /// <param name="pid">当前point id</param>
    /// <param name="cid">当前cell id</param>
    /// <param name="data">当前polydata</param>
    /// <returns>修改后的pid和cid，已经邻居cell的数量</returns>
    int GetNeibourPointId(vtkIdType &pid, vtkIdType &cid, vtkPolyData *data);

    //使用vtkKochanekSpline样条连接和平滑路径线段
    vtkPolyData* SmoothLinkedPath();
    //将linkedPath各条路径处理连接成一整条打印路径
    vtkPolyData* ConnectPath(int mode);
    //将路径按顺序排序，主要用于X轴和Y轴路径模式
    void SortLinkedPath();
    //计算两条路径之间的最短距离
    double DistanceBetweenPath(vector<pathNode> base, vector<pathNode> object);
    //根据单条路径的信息来计算路径点法向量(需要输入linkedPaths并修改其法向量属性)
    void ComputePathNormals();
    //对路径重采样,使得顶点分布均匀（需要寻找合适的路径点间距）
    void ResampleLinkedPaths();

private:
    IsoContourFilter contour;
    vtkActor* actor;
    vtkActor2D* labelActor;
    //存放路径集合，从等高线低到高顺序存放，每条等高线内顶点有序，顶点索引都从0开始，每个顶点都有相应的法向量属性值
    vtkPolyDataCollection* pathCollection;

    bool isPathVisualize = false;  //是否将路径连接成一条线用于可视化

    list<list<pathNode>> linkedPaths; //完整路径链表

    vector<pathNode> printpath;
    
    vtkPolyData* printpathPolyData;

    double diameter = 0.0;
};

