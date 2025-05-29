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
#include "pathNode.h"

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
    bool GenerateConnectedPath(vtkPolyData* path, vtkPolyData* layer, PathType type = Boundary);
    /*
    * @brief 弃用算法:根据等高线信息生成以双链表形式连接的路径
    * @param input:表面等高线信息
    * @param mode:路径模式，0代表边界模式，1代表X或Y轴模式
    * @return 一条完整的连接路径polydata
    */
    vtkPolyData* GenerateLinkedPath(IsoContourFilter input, int mode);
    //设置原始层片模型数据(以获得厚度数据
    void SetOrigin(vtkSmartPointer<vtkPolyData> input);
    //设置打印机喷嘴直径
    void SetDiameter(double input);
    //取出打印机喷嘴直径
    double GetDiameter();
    //设置当前层的路径样式
    void SetPathType(PathType type);
    //获取当前层的路径样式
    PathType GetPathType();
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
private:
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

private:    //用于新算法
/*
* @brief 将修改过的linkedPath连接成完整路径的polydata
* @param input:修改过的linkedPath数据（组合例如组合路径）
* @param mode:路径模式，0代表边界模式，1代表X或Y轴模式
* @return 可以用于可视化的路径polydata，同时printpath保持打印路径信息
*/
    vtkPolyData* GeneratePolyFromLinkedPath(list<list<pathNode>> input, int mode);
    //将所有路径按照其测地距离值存入到originPathData哈希表中
    bool ExtractSubPath();
    //处理边界路径样式
    bool ProcessBoundaryPathType();
    //处理X轴路径样式
    bool ProcessXAxisPathType();
    //处理Y轴路径样式
    bool ProcessYAxisPathType();
    //合并同侧路径
    vtkSmartPointer<vtkPolyData> CombinePathData(vtkSmartPointer<vtkPolyData> source1, vtkSmartPointer<vtkPolyData> source2);
    //对有序路径数据集进行连接
    void ConnectPathData(int index = 0);
    //取出路径端点的顶点id
    bool ExtractPathEndPoint(vtkSmartPointer<vtkPolyData> path, vtkIdType& pid1, vtkIdType& pid2);
    //子路径连接
    vtkSmartPointer<vtkPoints> ConnectSubPathData(vtkSmartPointer<vtkPolyData> cur, vtkIdType pid);
    //处理打印路径，将路径顶点包装成路径信息数据结构(对pathPoints的数据按打印路径顺序进行数据结构组织)
    bool ProcessPrintPathData();
    //对路径点的法向量插值
    void InterpolateNormal();

private:
    IsoContourFilter contour;
    vtkActor* actor;
    vtkActor2D* labelActor;
    //存放路径集合，从等高线低到高顺序存放，每条等高线内顶点有序，顶点索引都从0开始，每个顶点都有相应的法向量属性值
    vtkPolyDataCollection* pathCollection;

    bool isPathVisualize = false;  //是否将路径连接成一条线用于可视化

    list<list<pathNode>> linkedPaths; //完整路径链表
    
    vtkPolyData* printpathPolyData;

    double diameter = 0.4;
    vtkSmartPointer<vtkPolyData> origin;                                    //原始层片模型数据
    vtkPolyData* pathData;                                                  //路径模型数据
    vtkPolyData* layerData;                                                 //切片模型数据
    vtkDataArray* normals;                                                  //切片顶点法向量数据
    vtkDataArray* cell_normals;                                             //切片三角面法向量数据
    PathType currentType;                                                   //记录当前路径样式
    unordered_map<double, vtkSmartPointer<vtkPolyData>> originPathData;     //原始路径数据(键:测地距离值, 值:对应路径模型)
    vector<vtkSmartPointer<vtkPolyData>> sortedPathData;                    //排序路径数据(从低到高或者沿轴方向)
    double* range;                                                          //测地距离范围
    vtkDataArray* geodesicField;                                            //测地距离场
    vector<vector<pathNode>> pathNodes;                                     //路径信息集合
    vector<vtkSmartPointer<vtkPoints>> pathPoints;                          //路径顶点集合

    vector<pathNode> printpath;                                             //打印路径点顺序集
    vtkSmartPointer<vtkPoints> printPoints;                                 //路径点坐标集
};

