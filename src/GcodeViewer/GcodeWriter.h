#pragma once
#include <string>
#include <fstream>

#include <vtkPolyData.h>
#include <vtkAlgorithmOutput.h>
#include <vtkPolyDataCollection.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkIdTypeArray.h>
#include <vtkDoubleArray.h>
#include <vtkFloatArray.h>
#include <vtkMath.h>
#include <vtkTransform.h>

#include "Utility.h"
#include "PathStrategy/PathPlanningFilter.h"
#include "PlaneSlicer.h"
#include "Settings.h"

#include <Windows.h>
using namespace std;

typedef vector<vector<pathNode>> Paths;
typedef vector<pathNode> Path;
typedef vector<vector<vector<PlaneNode>>> PlanePath;

struct Gnode
{
    vtkIdType id;       //顶点id
    double* p;          //输出点
    double a;           //A轴
    double b;           //B轴
    int speed;          //打印速度
    double length;      //进材量
    double* q;          //原始坐标
};

//Gcode文件生成器
class GcodeWriter
{
public:
    GcodeWriter();
    /*
    * @brief 根据各切片层的路径信息，输出相应的Gcode文件
    * @param layers:曲面层集合，每层中的路径信息以点集形式表达，顶点包含法向量以及代表拓扑顺序的标量属性
    * @return 是否成果生成Gcode文件
    */
    //bool GenerateGcode(vector<vtkPolyDataCollection*> layers);

    /*
    * @brief 根据顺序路径顶点信息生成Gcode文件
    * @param intput:需要来自PathPlanner的路径信息
    * @return 是否完成输出
    */
    bool GenerateGcode(Paths input);
    /*
    * @brief 根据曲面切片的路径信息和支撑结构平面切片路径信息生成Gcode文件
    * @param input:需要来自PathPlanner的路径信息
    * @param support:输入支撑结构
    * @return 是否完成输出
    */
    bool GenerateGcode(Paths curve, PlanePath plane);
    //输入setting管理器，同步参数设置
    void SetSettings(Settings* setting);

    /*
    * @brief 生成AC转台Gcode
    * @param curve 曲面切片路径内容
    * @param plane 平面切片路径内容
    */
    bool GenerateACGcode(Paths curve, PlanePath plane);

    //------------------------------自定义参数设置-----------------------------
    //设置Gcode文件保存
    void SetFilepath(string path);
    //设置丝材直径，默认1.75mm
    void SetFilamentDiameter(float diameter);
    //设置喷嘴直径，默认0.4mm
    void SetNozzleDiameter(float diameter);
    //设置挤压调整因子(仅作用于曲面路径)，默认1.10
    void SetExtrudeScale(float scale);
    //设置回抽长度，默认6.0
    void SetRetractLength(float length);
    //设置喷嘴温度，默认215
    void SetNozzleTemperature(unsigned int temperature);
    //设置平台温度，默认120
    void SetPlatformTemperature(unsigned int temperature);
    //设置曲面打印喷嘴移动速度
    void SetCurveSpeed(float speed);
    //设置平面打印喷嘴移动速度
    void SetPlaneSpeed(float speed);
    //设置曲面切层层厚(默认0.4mm)
    void SetThickness(float thickness);
    //设置曲面路径宽度(默认0.4mm)
    void SetPathWidth(float width);
    //设置支撑结构平面层层厚(默认0.2mm)
    void SetPlaneThicknee(float thickness);
    //设置曲面打印速度是否变化(默认:false)
    void SetVariableSpeedContorl(bool flag);
    //设置喷嘴风扇(默认功率255)
    void SetNozzleFanSpeed(float value);
    //设置平台风扇(默认功率255)
    void SetPlatformFanSpeed(float value);
    //设置平台最大转角(默认45度)
    void SetPlatformMaxDegree(float degree);
    //设置支持结构垫高(默认0mm)——影响曲面Gcode的输出高度
    void SetSupportStep(double step);
    //设置X轴偏移量
    void SetXOffset(double offset);
    //设置Y轴偏移量
    void SetYOffset(double offset);
    //设置Z轴偏移量
    void SetZOffset(double offset);
    //设置A轴偏移量
    void SetAOffset(double offset);
    //设置B轴偏移量
    void SetBOffset(double offset);
    //设置是否平滑
    void SetSmooth(bool flag);
    //设置路径算法类型
    void SetPathAlgorithm(int index);
    //设置切片算法类型
    void SetSliceAlgorithm(int index);
protected:
    //------------------------------生成Gcode各部分信息-----------------------------
    //生成Gcode文件的头部信息
    bool GenerateHeadOfGcode(ofstream &gcoder);
    //生成Gcode文件的预打印信息
    bool GeneratePreProcess(ofstream& gcoder);
    //生成Gcode文件的尾部信息
    bool GenerateTailOfGcode(ofstream &gcoder);
    //生成有序完整路径的Gcode信息
    bool GeneratePrintPathGcode(ofstream& gcoder, Path path);
    //生成平面切片的Gcode息
    bool GeneratePlanePathGcode(ofstream& gcoder, vector<vector<PlaneNode>> path);
    //计算路径点之间的E值，输入（层高*距离）
    float delta_filament_length(float area);
    //计算路径点之间的E值，输入两个路径点
    double delta_filament_length(pathNode a, pathNode b);
    //计算路径点之间的E值，输入两个平面路径点
    double delta_filament_length(PlaneNode a, PlaneNode b);

    //输出G1代码(坐标+旋转角+给丝量+速度)
    void G1(ofstream &gcoder, double* location, double rotate, double yaw, double length, double speed = 900);
    //输出G1代码(坐标+给丝量+速度)
    void G1(ofstream& gcoder, double* location, double length, double speed = 900);
    //输出G1代码(给丝量+速度)
    void G1(ofstream& gcoder, double length, double speed = 900);
    //输出G1代码(坐标+旋转角+速度)
    void G1(ofstream& gcoder, double speed, double* location, double rotate, double yaw);
    //输出G1代码(坐标+速度)
    void G1(ofstream& gcoder, double speed, double* location);
    //输出G1代码(坐标+旋转角+给丝量+速度+实际空间距离)
    void G1(ofstream& gcoder, double* location, double rotate, double yaw, double length, double speed, double distance);

    //输出注释
    void Command(ofstream& gcoder,string command);
    //通过路径段三个点之间的夹角来减速(速度没有渐变过程)
    void SpeedProcessByAngle(vector<Gnode>& gnodes);
    //通过路径段变化总量来缩放速度(存在速度极差较大的问题)
    void SpeedProcessByDelta(vector<Gnode>& gnodes);

private:
    //------------------------------Gcode文件信息-----------------------------
    //输出Gcode文件路径
    string filepath = "D://FiveAxisPrintting.gcode";

    //------------------------------打印设备参数------------------------------
    //丝材直径,mm
    float filament_diameter = 1.75;
    //喷嘴直径,mm
    float nozzle_diameter = 0.4;
    //挤压规模
    float extrude_scale = 1.05;
    //回抽长度,mm
    float retract_length = 6.0;
    //喷嘴温度,摄氏度
    unsigned int nozzle_temperature = 200;
    //平台温度，摄氏度
    unsigned int platform_temperature = 50;
    //曲面打印喷嘴移动速度,mm/min
    float curve_speed = 4800;
    //平面打印喷嘴移动速度,mm/min
    float plane_speed = 4000;
    //已经挤出的丝材长度,mm
    float filament_length = 0;
    //层厚,mm
    float layer_height = 0.4;
    //路径宽度,mm
    float path_width = 0.4;
    //支撑结构平面层厚,mm
    float plane_height = 0.2;
    //喷嘴风扇速度
    float nozzle_fan_speed = 255;
    //平台风扇速度
    float platform_fan_speed = 255;
    //平台最大转角
    float platform_max_degree = 30;
    //支持结构垫高
    double support_step = 0;
    //X轴偏移量
    double x_offset = 0.0f;
    //Y轴偏移量
    double y_offset = 0.0f;
    //Z轴偏移量
    double z_offset = 0.0f;
    //A轴偏移量
    double a_offset = 0.0f;
    //B轴偏移量
    double b_offset = 0.0f;
    //切片算法类型: 0-等厚度切片，1-变厚度切片，2-平面切片
    int slice_algorithm = 0;
    //路径算法类型: 0-等宽度路径，1-变宽度路径
    int path_algorithm = 0;
    //------------------------------打印模型参数------------------------------
    //层数
    int nLayers;
    //存储顺序路径顶点得到path
    Paths paths;
    //声明工具类
    vtkMath* math;
    Utility *u = Utility::GetInstance();
    PlanePath planPaths;		//有序规划路径点
    //设置曲面打印速度变化
    bool isVariableSpeed = true;
    bool isSmooth = true;
};

