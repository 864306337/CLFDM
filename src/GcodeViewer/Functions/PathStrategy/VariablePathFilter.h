#pragma once
#include "FunctionFilter.h"
#include "Utility.h"
#include "PathNode.h"
#include <vtkSmartPointer.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkElevationFilter.h>
#include "Settings.h"
//CGAL
#include <CGAL/Surface_mesh_shortest_path.h>
#include <CGAL/Surface_mesh_parameterization/parameterize.h>
#include <CGAL/Polygon_mesh_processing/measure.h>
#include <CGAL/Surface_mesh_parameterization/Square_border_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Mean_value_coordinates_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Discrete_conformal_map_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/ARAP_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/LSCM_parameterizer_3.h>

typedef CGAL::Surface_mesh_shortest_path_traits<K, Mesh> shortTraits;
typedef CGAL::Surface_mesh_shortest_path<shortTraits> Surface_mesh_shortest_path;
typedef boost::graph_traits<Mesh> Graph_traits;
namespace SMP = CGAL::Surface_mesh_parameterization;
typedef Mesh::Property_map<vertex_descriptor, Point_2> UV_map;
typedef SMP::Circular_border_arc_length_parameterizer_3<Mesh> Circular_parameterizer;
typedef SMP::Square_border_arc_length_parameterizer_3<Mesh> Square_parameterizer;
typedef SMP::Mean_value_coordinates_parameterizer_3<Mesh, Square_parameterizer> Square_Parameterizer;
typedef SMP::Mean_value_coordinates_parameterizer_3<Mesh, Circular_parameterizer> Circular_Parameterizer;

//路径汇集点选取(Top:坐标最高点, Center:距离模型中心最近点, GeodesicTop:测地距离最高点)
enum SourceType {Top, Center, GeodesicTop};
//变宽度路径样式(Boundary:圆周样式， XAxis:X轴向样式, YAxis:Y轴向样式)
//enum VariablePathType {Boundary, XAxis, YAxis};

//可变宽度路径规划功能
class VariablePathFilter :
    public FunctionFilter
{
public:
    VariablePathFilter();
    ~VariablePathFilter();
    //设置单挑路径数量
    void SetNumberOfSubPath(int n);
    //设置喷嘴挤出丝材直径范围
    void SetWidthRange(double range[2]);
    void SetWidthRange(double min, double max);
    //设置路径汇集点类型
    void SetSourceType(SourceType type);
    //设置变宽度路径样式
    void SetPathType(PathType type);
    //计算变宽度路径规划
    void Compute(vtkPolyData* input);
    //获取当前切片的路径规划数据
    Path GetPath();
    void SetGenerateWidthColorMap(bool flag = false);
    void SetResamplePathNode(bool flag = true);
    vtkSmartPointer<vtkPolyData> GetWidthColorMap();
    //设置参数
    virtual void SetSettings(Settings* input);

protected:
    //计算获取源点ID
    vtkIdType GetSourcePointId(SourceType type);
    vtkIdType GetSourcePointIdByTop();
    vtkIdType GetSourcePointIdByCenter();
    vtkIdType GetSourcePointIdByGeodesicTop();
    //计算变宽度路径算法，获得路径点坐标和厚度的散装数据
    bool ComputePath(PathType type);
    bool ComputePathByBoundary();
    bool ComputePathByXAxis();
    bool ComputePathByYAxis();
    bool ComputePathByRound();
    bool ComputePathByParameterBoundary();
    bool ComputePathByParameterRound();
    bool ComputePathByParameterAxis();
    //顶点排序（pts为边界点坐标，ids为边界点对应的原模型id）
    vtkIdList* SortBoundaryPoints(vtkPoints* pts, vtkDataArray* ids);
    //统计输出宽度信息
    void PrintWidthMessage(vector<vtkPoints*> resample);
    //处理路径点数据(计算法向量，处理路径顶点法向量、坐标和厚度的插值)
    bool ProcessPathPoints(PathType type);
    bool ProcessPathPointsForBoundary();
    bool ProcessPathPointsForXAxis();
    bool ProcessPathPointsForYAxis();
    bool ProcessPathPointsForParameterPattern();
    //为切片加入参考点, pids为返回的参考点集
    bool AddReferencePoints(PathType type, vtkIdList* pids);
    //生成轴向样式的参考点的参考面
    bool AddReferencePointsByAxis(PathType type, vtkIdList* pids);
    //生成轴向Round样式的参考点的参考面
    bool AddReferencePointsByRound(vtkIdList* pids);
    //生成轴向样式的曲线参考点
    bool AddReferencePointsByAxisCurve(PathType type, vtkIdList* pids);
    //计算线段长度
    double GetLength(vtkSmartPointer<vtkPolyData> data);
    void ExtractCenterOfLine(vtkPolyData* line, double center[3]);
    //创建参数化平面(用于参数化方法)
    vtkSmartPointer<vtkPolyData> CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map);
    //计算参数化的指定边角
    vector<vtkIdType> ComputeCorner(vtkPolyData* polyData);
    vector<vtkIdType> ComputeAxisCorner(vtkPolyData* polyData);
    //计算面片面积
    float Area(double* p1, double* p2, double* p3);
    /* @brief 映射函数, 将路径点从参数平面映射到空间切片中
    @param texture: 参数化平面
    @param append: 参数化路径
    @return 空间打印路径模型*/
    vtkSmartPointer<vtkPolyData> Projection(vtkSmartPointer<vtkPolyData> texture, vector<vtkSmartPointer<vtkPolyData>> lines);
    /*@brief 对最短路径连接线等分后形成打印路径
    * @param paths 最短路径连接线集合
    * @return 打印路径整体数据*/
    vector<vtkSmartPointer<vtkPolyData>> ResampleShortestLine(vector<vector<Point_3>> paths);
    /*@brief 对顶点集合重采样
    *@param texture: 参数化模型
    *@param paths:最短路径顶点集合
    *@returen 重采样后在原始曲面的最短路径顶点集合 
    */
    bool ComputwNumberOfSubPath(vtkSmartPointer<vtkPolyData> texture, vector<vector<Point_3>> paths);
    //计算路径顶点宽度图
    void ComputeWidthColorMap(vector<vtkSmartPointer<vtkPoints>>coords, vector<vector<double>> widthFields);
    //计算子路径数量
    int ComputeNumberOfSubPaths(vtkSmartPointer<vtkPolyData> layer);
private:
    Utility* u;
    int numOfSub = 50;                                              //单条路径数量
    vtkIdType source = -1;                                          //源点ID 
    SourceType sourceType = Top;
    PathType pathType = Boundary;
    double range[2] = { 0.2, 0.6 };                                 //支持的路径宽度范围
    //vtkDataArray* normals;                                        //切片顶点法向量
    vector<double> widths;                                          //路径点宽度参照
    vector<vtkSmartPointer<vtkPoints>> pointNormals;                //路径点法向量
    vector<vector<double>> pointWidths;                             //路径点宽度
    vector<vtkSmartPointer<vtkPoints>> pointCoords;                 //路径点坐标
    Path path;                                                      //当前切片路径数据
    bool isColorMap = false;                                        //是否生成颜色图
    bool isResamplePathNode = true;                                 //是否对生成路径点做重采样处理(默认true)
    vtkSmartPointer<vtkPolyData> colorData;                         //宽度颜色点云数据
};

