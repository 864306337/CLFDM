#pragma once
#include<cmath>
#include <iostream>
#include <fstream>
#include <vector>
#include <set>
#include <exception>

#include <vtkTransform.h>
#include<vtkSTLReader.h>
#include<vtkSTLWriter.h>
#include<vtkPLYWriter.h>
#include<vtkPLYReader.h>
#include<vtkPolyData.h>
#include<vtkAlgorithmOutput.h>
#include<vtkMath.h>
#include<vtkKdTree.h>
#include<vtkPoints.h>
#include<vtkPointData.h>
#include<vtkProperty.h>
#include<vtkIdTypeArray.h>
#include<vtkExtractEdges.h>
#include<vtkCellArray.h>
#include<vtkLine.h>
#include<vtkIdList.h>
#include<vtkIdFilter.h>
#include<vtkDoubleArray.h>
#include<vtkActor.h>
#include<vtkActor2D.h>
#include<vtkGlyph3D.h>
#include<vtkArrowSource.h>
#include<vtkLabeledDataMapper.h>
#include<vtkLineSource.h>
#include<vtkAxesActor.h>
#include<vtkSmartPointer.h>
#include<vtkPolyLine.h>
#include<vtkCellArray.h>
#include<vtkSmartPointer.h>
#include<vtkUnstructuredGrid.h>
#include<vtkDataSetSurfaceFilter.h>
#include<vtkBooleanOperationPolyDataFilter.h>
//#include<vtkIsotropicDiscreteRemeshing.h>
#include <vtkCellLocator.h>
#include <vtkVertex.h>
#include <vtkKdTreePointLocator.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>
#include <vtkFillHolesFilter.h>
//#include "vtkIsotropicRemeshingFilter.h"

#include <CGAL/Exact_predicates_exact_constructions_kernel.h>
#include <CGAL/Surface_mesh.h>
//#include <CGAL/Polygon_mesh_processing/smooth_shape.h>
#include <CGAL/polygon_mesh_processing.h>
//#include <CGAL/Polygon_mesh_processing/smooth_mesh.h>
#include <CGAL/Polygon_mesh_processing/detect_features.h>
#include <CGAL/Polygon_mesh_processing/IO/polygon_mesh_io.h>
#include <CGAL/Polygon_mesh_processing/triangulate_hole.h>
#include <CGAL/Polygon_mesh_processing/border.h>
#include <CGAL/Polygon_mesh_processing/clip.h>
#include <CGAL/Polygon_mesh_processing/stitch_borders.h>
#include <CGAL/HalfedgeDS_default.h>
#include <CGAL/HalfedgeDS_decorator.h>
#include <CGAL/Polygon_mesh_processing/manifoldness.h>
#include <CGAL/Polygon_mesh_processing/repair.h>
#include <CGAL/Polygon_mesh_processing/intersection.h>
//#include <CGAL/subdivision_method_3.h>
#include <CGAL/Heat_method_3/Surface_mesh_geodesic_distances_3.h>

//#include <CGAL/Tetrahedral_remeshing/Remeshing_triangulation_3.h>
//#include <CGAL/tetrahedral_remeshing.h>
#include <CGAL/Timer.h>

#include <boost/lexical_cast.hpp>

#include <vcg/complex/complex.h>
#include <vcg/complex/algorithms/create/platonic.h>
#include<vcg/complex/algorithms/clean.h>
#include<vcg/complex/algorithms/smooth.h>
#include<vcg/complex/algorithms/isotropic_remeshing.h>
#include<vcg/complex/algorithms/point_sampling.h>
#include <vcg/complex/algorithms/geodesic.h>
#include<vcg/complex/algorithms/update/color.h>

#include <wrap/io_trimesh/import.h>
#include<wrap/io_trimesh/import_ply.h>
#include <wrap/io_trimesh/export_off.h>
#include <wrap/io_trimesh/export_stl.h>

using namespace std;
using namespace vcg;

class MyEdge;
class MyFace;
class MyVertex;
struct MyUsedTypes : public UsedTypes<	Use<MyVertex>   ::AsVertexType,
	Use<MyEdge>     ::AsEdgeType,
	Use<MyFace>     ::AsFaceType> {};

class MyVertex : public Vertex<MyUsedTypes, vertex::Coord3f, vertex::Normal3f, vertex::VFAdj, vertex::Qualityf, vertex::BitFlags, vertex::Mark> {};
class MyFace : public Face< MyUsedTypes, face::Mark, face::VertexRef, face::VFAdj, face::FFAdj, face::Normal3f, face::BitFlags > {};
class MyEdge : public Edge<MyUsedTypes> {};
class MyMesh : public tri::TriMesh< vector<MyVertex>, vector<MyFace>, vector<MyEdge>  > {};


#define CGAL_PMP_USE_CERES_SOLVER

struct Traits { typedef int Point_2; };
typedef CGAL::HalfedgeDS_default<Traits> HDS;
typedef CGAL::HalfedgeDS_decorator<HDS>  Decorator;
typedef HDS::Halfedge_iterator           Iterator;

typedef CGAL::Exact_predicates_inexact_constructions_kernel K;
typedef K::Point_3 Point_3;
typedef K::Vector_3 Vector_3;
typedef K::Segment_3 Segment_3;
typedef K::Plane_3 Plane_3;


typedef CGAL::Surface_mesh<Point_3> Mesh;
//typedef CGAL::Tetrahedral_remeshing::Remeshing_triangulation_3<K> Remeshing_triangulation;
typedef boost::property_traits<boost::property_map<Mesh, CGAL::vertex_point_t>::type>::value_type Point;
typedef boost::graph_traits<Mesh>::edge_descriptor              edge_descriptor;

typedef boost::graph_traits<Mesh>::vertex_descriptor        vertex_descriptor;
typedef boost::graph_traits<Mesh>::halfedge_descriptor      halfedge_descriptor;
typedef boost::graph_traits<Mesh>::face_descriptor          face_descriptor;

typedef Mesh::Property_map<vertex_descriptor, double> Vertex_distance_map;
typedef CGAL::Heat_method_3::Surface_mesh_geodesic_distances_3<Mesh> Heat_method;

namespace PMP = CGAL::Polygon_mesh_processing;
namespace params = PMP::parameters;
namespace NP = CGAL::parameters;


struct vtkEdge
{
	vtkIdType cellId;
	vtkIdType point1;
	vtkIdType point2;
};


//单例模式--工具类，完成基础辅助功能
class Utility
{
public:
	~Utility(){}
	static Utility* GetInstance()
	{
		static Utility instance;
		return &instance;
	}
	//成员函数
	/*
	* @brief 将输入的点集按照最近邻方法对索引排序
	* @param input:点集
	* @return 已经按照点集顺序排列的点索引数组
	*/
	vtkIdTypeArray* SortPointsByCloestNeighbor(vtkPoints* input);
	/*
	* @brief （尚无实现）通过顶点的连通关系对顶点索引排序
	*/
	//vtkIdTypeArray* SortPointsByConnectivity(vtkPolyData* input);
	/*
	* @brief （自己实现，待完善）为表面生成一条等高线对应的顶点集
	* @param input：表面网格， field：标量场， value：目标等高线值
	* @return 单条等高线对应的顶点集，乱序
 	*/
	vtkPoints* GenerateContour(vtkPolyData* input, vtkDoubleArray* field, double value);
	/*
	* @brief 生成用于表示顶点法向量的箭头actor
	* @param polyData:带有顶点法向量的几何数据
	* @return 用于加入到渲染器中的法向量箭头actor
	*/
	vtkPolyData* GenerateNormalsArrow(vtkPolyData* polyData);
	/*
	* @brief 生成点集索引的标签actor
	* @param 几何数据
	* @return 用于加入到渲染器中的点集索引标签actor
	*/
	vtkActor2D* GeneratePointsIndexLabelActor(vtkPolyData* polyData);
	//在场景中加入世界坐标轴
	vtkAxesActor* GenerateGlobalAxis();
	//修正模型的坐标位置，将模型的包围盒最小点对齐到坐标原点
	void CorrectModelPosition(vtkPolyData* polyData);
	//向量归一化
	double* Normalize(double p[3]);
	double* Normalize(double a, double b, double c);
	/*@brief 生成两个条路径的连接线Actor
	* @param cur:当前路径, pre:上一条路径, mode:连接模式，首首相连为true，尾尾相连为false
	* @return 连接线Actor:用于在场景种可视化
	*/
	vtkPolyData* GenerateConnectPath(vtkPolyData* cur, vtkPolyData* pre, bool mode);
	//将UnstructuredGrid转化为PolyData
	vtkPolyData* UnstructuredGridToPolyData(vtkUnstructuredGrid* ug);
	/*
	* @brief 将vtk中的PolyData数据，转化为CGAL中的Surface Mesh数据
	* @param polyData vtk中的三角形网格数据
	* @param mesh CGAL中的mesh数据
	* @return 是否转化成功
	*/
	bool vtkPolyDataToSurfaceMesh(vtkPointSet* polyData, Mesh& mesh);
	/*
	* @brief 将CGAL中的Mesh数据转化为vtk中的UnstructuredGrid数据
	* @param 输入CGAL中的Mesh数据
	* @return vtk中的UnstructuredGrid数据
	*/
	vtkUnstructuredGrid* SurfaceMeshToUnstructuredGrid(const Mesh& mesh);
	/*
	* @brief 将CGAL的Mesh数据转化为vtk中的PolyData数据
	* @param mesh：CGAL的Mesh数据
	* @return vtk的PolyData数据
	*/
	vtkPolyData* SurfaceMeshToPolyData(const Mesh& mesh);
	/*
	* @brief CGAL框架实现填孔功能
	* @param mesh 输入需要填孔的Mesh网格体
	* @param maxHoleDiam 填孔最大空洞半径
	* @param maxNumHoleEdges 包围孔的最大边数
	* @return 是否成功
	*/
	bool FillHole(Mesh& mesh, double maxHoleDiam, int maxNumHoleEdges);
	/*
	* @brief CGAL框架实现Smooth功能
	* @param mesh 输入需要Smooth的Mesh网格体
	*/
	//bool SmoothMesh(Mesh& mesh);
	/*
	* @brief VCG实现Laplacian Smooth功能
	* @param input:输入需要smooth的vtkPolyData
	* @param step:smooth操作的循环次数
	* @return smooth处理后的vtkPolyData数据
	*/
	vtkPolyData* SmoothMeshByVCG(vtkPolyData* input , int step = 3);
	/*
	* @brief 判断自交，并收集自交面所在半边的顶点
	* @param mesh 输入判断自交的网格
	* @return 自交点集，点数为半边数的两倍，两两组成一条边，分别表示半边的起点和终点
	*/
	vtkPoints* SelfIntersection(Mesh& mesh);
	/*
	* @brief 检查并收集网格中的非流行顶点
	* @param mesh：网格
	* @return points：收集的非流行顶点集合
	*/
	vtkPoints* NonManifoldPoints(Mesh& mesh);
	/*
	* @brief 使用clipper切割mesh
	* @param mesh:被切割的模型
	* @param clipper:用于切割的模型
	* @return true表示输出模型是流行的，false则没有发生切割
	*/
	bool Clip(Mesh& mesh, Mesh& clipper);
	/*
	* @brief 使用VTK的切割功能实现曲面切片
	* @param input:被切割的原始模型
	* @param clipper:用于切片的模型
	* @return 被切割后的模型
	*/
	vtkPolyData* ClipByUsingVTK(vtkPolyData* input, vtkPolyData* clipper);
	/*
	* @brief 直接修复自交和非流行边的问题
	* @param mesh:CGAL中待修复的模型
	* @return 返回修复后的模型的可用性（模型已修复，无需进一步处理）
	*/
	bool RepairSelfIntersectionAndNomManifold(Mesh& mesh);
	/*
	* @brief 直接修复非流行边问题
	* @param mesh:CGAL中待修复的模型
	* @return 返回修复后的模型的可用性（模型已修复，无需进一步处理）
	*/
	bool RepairNonManifold(Mesh& mesh);
	/*
	* @brief 检测两个物体是否有相交
	* @param poly1:用于检测的第一个polyData
	* @param poly2:用于检测的第二个polyData
	* @return True表示相交
	*/
	bool SurfaceIntersection(vtkPolyData* poly1, vtkPolyData* poly2);
	/*
	* @brief 应用CGAL中的CatmullClark网格细分功能
	* @param mesh:原始网格
	* @param num_of_iterations:细分处理递归次数
	*/
	//void Subdivision(Mesh& mesh, int num_of_iterations);
	/*
	* @brief: 使用IsotropicDiscreteRemeshing方法进行Remesh操作
	* @param layer:被Remesh的表面模型
	* @param nps:Remesh的目标顶点数
	* @return 结果Remesh操作的表面模型，包括强制边流行和保护边界的功能
	*/
	//vtkPolyData* Remesh(vtkPolyData* layer, int nps);
	/*
	* @brief (TODO:需要继续实现，计算后无法获得正确的测地距离属性值)采用vcglib中的remesh方法，是项目中健壮性最高的remesh方法
	* @param layer:输入需要remesh的模型
	* @param targetLength:Remesh目标边长
	* @return remesh结果模型
	*/
	vtkPolyData* RemeshByVCG(vtkPolyData* layer, double targetLength = 1.0);
	/*
	* @brief 添加新顶点到模型中
	* @param input:源模型
	* @param ref:顶点来源模型
	* @return 带有新顶点的模型
	*/
	vtkPolyData* AddVertices(vtkPolyData* input, vtkPolyData* ref);
	/*
	* @brief 根据ref的顶点修改原模型的顶点位置(专用于轴路径模式)
	* @param input:源模型
	* @param ref:参考模型
	* @return 修改后的模型
	*/
	vtkPolyData* ModifyVertices(vtkPolyData* input, vtkPolyData* ref);
	/*
	* @brief 使用CGAL的测地距离计算--零参考点来自自定义输入
	* @param input:源模型
	* @param source:零参考点
	* @return 测地距离场
	*/
	vtkDoubleArray* ComputeGeodesicDistanceWithCGAL(vtkPolyData* input, vtkPoints* source);

	/*
	* @brief 使用CGAL的测地距离计算--根据路径规划模式自动填充零参考点
	* @param input:源模型
	* @param mode:路径规划模式--0代表边界模式,1代表X轴模式,2代表Y轴模式
	* @return 测地距离场
	*/
	vtkDoubleArray* ComputeGeodesicDistanceWithCGAL(vtkPolyData* input, int mode = 0);
	//创建一个polydata能够可视化一个向量(需要将结果搭配GenerateNormalsArrow函数一起使用才能可视化)
	vtkPolyData* CreateSingleVectorArrowData(double* origin, double* direction,double length = 20);
	//旋转AB轴使得该单独点的法向量对齐Z轴并变换该点位置(要求input只有单个点并且具有法向量)
	vtkPolyData* RotateVectorAlignZaxis(vtkPolyData* input);
	/*
	* @brief 使用VCG的测地距离计算--根据路径规划模式自动填充零参考点
	* @param input:源模型
	* @param source:零参考点
	* @return 测地距离场
	*/
	vtkDoubleArray* ComputeGeodesicDistanceWithVCG(vtkPolyData* input, vtkPoints* source);

protected:
	bool is_small_hole(halfedge_descriptor h, Mesh& mesh,double max_hole_diam, int max_num_hole_edges);
	
private:
	vtkPolyData* polyData;
	vtkMath* math;

	double range[2] = { 0.0,20.0 };
};

