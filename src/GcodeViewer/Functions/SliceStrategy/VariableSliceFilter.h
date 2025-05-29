#pragma once
#include "FunctionFilter.h"
#include "Utility.h"
#include "Settings.h"
#include "ExtractSurfaceFilter.h"
#include "../PathStrategy/ResamplePolyLineFilter.h"
#include <set>
#include <vtkSphereSource.h>
#include <vtkFeatureEdges.h>
#include <vtkAppendPolyData.h>
#include <vtkReverseSense.h>
#include <vtkPolyDataNormals.h>
#include <vtkTextureMapToPlane.h>
#include <vtkPolyDataCollection.h>
#include <vtkTransformPolyDataFilter.h>

//CGAL
#include <CGAL/Surface_mesh_parameterization/parameterize.h>
#include <CGAL/Polygon_mesh_processing/measure.h>
#include <CGAL/Surface_mesh_parameterization/Square_border_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Mean_value_coordinates_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Discrete_conformal_map_parameterizer_3.h>
namespace SMP = CGAL::Surface_mesh_parameterization;
typedef Mesh::Property_map<vertex_descriptor, Point_2> UV_map;
typedef SMP::Square_border_arc_length_parameterizer_3<Mesh> Border_parameterizer;
typedef SMP::Mean_value_coordinates_parameterizer_3<Mesh, Border_parameterizer> Parameterizer;

//变层厚切片功能
class VariableSliceFilter :
    public FunctionFilter
{
public:
    VariableSliceFilter();
    ~VariableSliceFilter();
    /*
    * @brief 切片总执行函数
    * @param input: 完整输入模型
    * @return 切片结果
    */
    virtual void Filter(vtkPolyData* input);
    //获取原始模型包围盒用于生成贴图
    void SetInput(vtkPolyData* input);
    //设置上表面几何模型
    void SetTopSurface(vtkPolyData* t, double targetLength = 2.0);
    //设置下表面几何模型
    void SetBottomSurface(vtkPolyData* b, double targetLength = 2.0);
    //执行变层厚切片
    void Execute();
    //设置分层算法使用纹理映射
    void SetSliceMethodToTextureMapping();
    //设置分层算法使用曲面参数化
    void SetSliceMethodToMeshParameterization();
    //设置分层层数
    void SetNumberOfLayers(int num);
    //获得顶面映射到底面的顶点集
    vtkSmartPointer<vtkPoints> GetMapPoints();
    //获得生成的中间切片
    vtkSmartPointer<vtkPolyData> GetCentralLayer();
    //获得生成的连接
    vtkSmartPointer<vtkPolyData> GetConnectLine();
    //获得生成的映射顶点
    vtkSmartPointer<vtkPolyData> GetMapPointPolyData();
    //获得未命中的点
    vtkSmartPointer<vtkPolyData> GetMissPoint();
    //获取映射网格
    vtkSmartPointer<vtkPolyData> GetMapMesh();
    //获取多层切片
    vtkSmartPointer<vtkPolyDataCollection> GetMultiLayers();
    //获取结果集(从0开始遍历为从底层到高层)
    virtual vtkPolyDataCollection* GetResultLayers();
    //获取结果单个完整模型(必须在GetResultLayers()函数后再执行)
    virtual vtkPolyData* GetResultLayersData();
    //设置参数
    virtual void SetSettings(Settings* input);
    //获取参考切片集合(存储所有细切曲面,作为生成厚度场的参考曲面)
    vector<vtkPolyData*> GetReferenceLayers();
    //获取厚度场数据(需要在GetResultLayersData函数后执行)
    vector<vtkSmartPointer<vtkDoubleArray>> GetThicknessFields();
    
protected:
    //计算三角形面积
    float Area(double* p1, double* p2, double* p3);
    //纹理映射方法
    void ExcuteByTextureMapping();
    //曲面参数化方法
    void ExcuteByMeshParameterization();
    //创建参数化平面(用于参数化方法)
    vtkSmartPointer<vtkPolyData> CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map);
    //计算参数化的指定边角
    vector<vtkIdType> ComputeCorner(vtkPolyData* polyData);
    /*
    * @brief 曲面顶点映射算法
    * @param bottomSurface 参考面
    * @param bottomTexture 参考贴图(与参考面关联)
    * @param topTexture 目标贴图
    * @return 目标映射顶点集
    */
    vtkSmartPointer<vtkPoints> ProjectSurface(vtkPolyData* bottomSurface, vtkPolyData* bottomTexture, vtkPolyData* topTexture);
    vtkSmartPointer<vtkPoints> ProjectSurface(vtkPolyData* bottomSurface, vtkPolyData* bottomTexture, vtkPoints* topUVs);
    //处理切片操作
    void ComputeSlice();

private:
    int method = 0;                                 //分层算法选择
    int numOfLayers = 4;                            //分层层数
    double thicknessRange[2] = {0.2, 0.6};          //层厚变化范围
    double topTheshold = 20;                        //上表面提取阈值
    double bottomTheshold = 20;                     //下表面提取阈值

    vtkSmartPointer<vtkPolyData> bottom;            //下表面
    vtkSmartPointer<vtkPolyData> top;               //上表面
    Utility* u;                                     //工具集
    vtkSmartPointer<vtkPoints> layerPoints;         //新层顶点(由顶面顶点映射而来)
    vtkSmartPointer<vtkPolyData> layer;             //映射面
    vtkSmartPointer<vtkPoints> missPoints;          //无对应的点集
    vtkSmartPointer<vtkPoints> mapPoints;           //映射点    
    vtkSmartPointer<vtkPolyData> mapMeshPolyData;   //映射网格
    double* bounds;                                 //原始模型包围盒
    vtkSmartPointer<vtkPolyDataCollection> layers;  //切片集合
    vector<vtkPolyData*> reference;                 //参考切片集合
    vector<vtkSmartPointer<vtkDoubleArray>> layerThicknessFields;   //厚度场数据
};

