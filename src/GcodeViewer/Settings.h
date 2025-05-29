#pragma once
#include <vector>
#include <map>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <string>
#include <json/json.h>
#include <Windows.h>
using namespace std;

namespace {
    typedef std::uint64_t hash_t;
    constexpr hash_t prime = 0x100000001B3ull;
    constexpr hash_t basis = 0xCBF29CE484222325ull;

    hash_t hash_(char const* str)
    {
        hash_t ret{ basis };

        while (*str) {
            ret ^= *str;
            ret *= prime;
            str++;
        }

        return ret;
    }

    constexpr hash_t hash_compile_time(char const* str, hash_t last_value = basis)
    {
        return *str ? hash_compile_time(str + 1, (*str ^ last_value) * prime) : last_value;
    }

    constexpr unsigned long long operator "" _hash(char const* p, size_t)
    {
        return hash_compile_time(p);
    }
}

class Settings
{
public:
    ~Settings() {}
    //单例模式构造函数
    static Settings* GetInstance()
    {
        static Settings instance;
        return &instance;
    }

    /*
    *@brief 添加新设置
    *@param key 参数名称
    *@param value 参数值
    */
    void add(const string& key, const string value);
    /*
    * @brief 获取参数值
    * @param key 参数名称
    * @return value 返回参数值
    */
    template<typename A> A get(const string& key) const;

    void WriteJson();

    void ReadJson();

    //设置Gcode文件保存
    void SetGcodeFilepath(string path);
    //获得Gcode文件保存
    string GetGcodeFilepath();
    //设置参数文件路径
    void SetParamFilepath(string path);
    //获取参数文件路径
    string GetParamFilepath();
    //设置丝材直径(默认1.75mm)
    void SetFilamentDiameter(double diameter);
    //获取丝材直径
    double GetFilamentDiameter();
    //设置喷嘴直径(默认0.4mm)
    void SetNozzleDiameter(double diameter);
    //获取喷嘴直径
    double GetNozzleDiameter();
    //设置挤压规模(默认1.10)
    void SetExtrudeScale(double scale);
    //获取挤压规模
    double GetExtrudeScale();
    //设置回抽长度(默认6.0mm)
    void SetRetractLength(double length);
    //获取回抽长度
    double GetRetractLength();
    //设置喷嘴温度(默认200)
    void SetNozzleTemperature(unsigned int temperature);
    //获取喷嘴温度
    unsigned int GetNozzleTemperature();
    //设置平台温度(默认50)
    void SetPlatformTemperature(unsigned int temperature);
    //获取平台温度
    unsigned int GetPlatformTemperature();
    //设置曲面喷嘴移动速度(默认4800)
    void SetCurveSpeed(double speed);
    //获取曲面喷嘴移动速度
    double GetCurveSpeed();
    //设置平面喷嘴移动速度(默认4000)
    void SetPlaneSpeed(double speed);
    //获取平面喷嘴移动速度
    double GetPlaneSpeed();
    //设置曲面层厚(默认0.4)
    void SetCurveThickness(double thickness);
    //获取曲面层厚
    double GetCurveThickness();
    //设置平面层厚(默认0.4)
    void SetPlaneThickness(double thickness);
    //获取平面层厚
    double GetPlaneThickness();
    //设置最大旋转角度(默认45)
    void SetMaxDegree(double degree);
    //获取最大旋转角度
    double GetMaxDegree();
    //设置喷嘴风扇功率(默认100%)
    void SetNozzleFanSpeed(double input);
    //获取喷嘴风扇功率
    double GetNozzleFanSpeed();
    //设置平台风扇功率(默认100%)
    void SetPlatformFanSpeed(double input);
    //获取平台风扇功率
    double GetPlatformFanSpeed();
    //设置支撑结构垫高高度(默认0mm)
    void SetSupportStep(double input);
    //获取支撑结构垫高高度
    double GetSupportStep();
    //设置曲面切片页面标记
    void SetEnableSlicer(bool flag);
    //获取曲面切片页面标记
    bool GetEnableSlicer();
    //设置路径规划页面标记
    void SetEnablePlanner(bool flag);
    //获取路径规划页面标记
    bool GetEnablePlanner();
    //设置支撑结构页面标记
    void SetEnableSupport(bool flag);
    //获取支撑结构页面标记
    bool GetEnableSupport();
    //设置生成Gcode页面标记
    void SetEnableGcode(bool flag);
    //获取生成Gcode页面标记
    bool GetEnableGcode();
    //设置工具箱标记
    void SetEnableToolkit(bool flag);
    //获取工具箱标记
    bool GetEnableToolkit();
    //设置重新加载标记
    void SetEnableReload(bool flag);
    //获取重新加载标记
    bool GetEnableReload();
    //设置执行按钮标记
    void SetEnableExecute(bool flag);
    //获取执行按钮标记
    bool GetEnableExecute();
    //设置还原按钮标记
    void SetEnableRecover(bool flag);
    //获取还原按钮标记
    bool GetEnableRecover();
    //禁用所有标记
    void SetAllFlagEnable(bool flag);

    //*************按键依赖逻辑**************
    //打开文件按键依赖
    void OpenFileButtonDependency();
    //清空平台按键依赖
    void ClearPlatformDependency();
    //重新加载模型按键依赖
    void ReloadButtonDependency();
    //曲面切片功能开始切片按键依赖
    void SliceExecutuButtonDependency();
    //曲面切片功能还原按钮依赖
    void SliceRecoverButtonDependency();
    //路径规划功能规划按钮依赖
    void PathExecuteButtonDependency();
    //路径规划功能还原按钮依赖
    void PathRecoverButtonDependency();
    //支撑结构功能生成按钮依赖
    void SupportExecuteButtonDependency();
    //支撑结构功能还原按钮依赖
    void SupportRecoverButtonDependency();
    //Gcode功能生成按钮依赖
    void GcodeExecuteButtonDependency();
    //Gcode功能还原按钮依赖
    void GcodeRecoverButtonDependency();
    
private:
    //以map形式存储参数的键值对
    unordered_map<string, string> settings;
    //输出Gcode文件路径
    string gcode_filepath = "D://FiveAxisPrintting.gcode";
    //参数Json文件路径
    string param_filepath = "D://param.json";
    //以零散单元存储各个参数
    //丝材直径:mm
    double filament_diameter = 1.75;
    //喷嘴直径:mm
    double nozzle_diameter = 0.4;
    //挤压规模:x
    double extrude_scale = 1.05;
    //回抽长度
    double retract_length = 6.0;
    //喷嘴温度:degree
    unsigned int nozzle_temperature = 200;
    //平台温度:degree
    unsigned int platform_temperature = 50;
    //曲面喷嘴移动速度:mm/s
    double curve_speed = 4800;
    //平面喷嘴移动速度:mm/s
    double plane_speed = 4000;
    //已经挤出的丝材长度:mm
    double filament_length = 0;
    //曲面层厚:mm
    double curve_thickness = 0.4;
    //平面层厚
    double plane_thickness = 0.4;
    //设备支持打印的最大旋转角度:degree
    double max_degree = 45;
    //喷嘴风扇功率
    double nozzle_fanspeed = 255;
    //平台风扇功率
    double platform_fanspeed = 255;
    //支撑结构垫高高度
    double support_step = 0;
    //功能页面使能标记
    bool enableSlicer = false;
    bool enablePlanner = false;
    bool enableSupport = false;
    bool enableGcode = false;
    //工具控件使能标记
    bool enableToolkit = false;
    //重新加载模型是能标记
    bool enableReload = false;
    //执行与还原按钮
    bool enableExecute = true;
    bool enableRecover = false;
};

