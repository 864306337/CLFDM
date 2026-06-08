#pragma once
#include <vector>
#include <map>
#include <unordered_map>
#include <iostream>
#include <string>
using namespace std;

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

    //设置Gcode文件保存
    void SetGcodeFilepath(string path);
    //获得Gcode文件保存
    string GetGcodeFilepath();
    //设置丝材直径，默认1.75mm
    void SetFilamentDiameter(double diameter);
    //获取丝材直径
    double GetFilamentDiameter();
    //设置喷嘴直径，默认0.4mm
    void SetNozzleDiameter(double diameter);
    //获取喷嘴直径
    double GetNozzleDiameter();
    //设置挤压规模，默认1.10
    void SetExtrudeScale(double scale);
    //获取挤压规模
    double GetExtrudeScale();
    //设置回抽长度，默认6.0
    void SetRetractLength(double length);
    //获取回抽长度
    double GetRetractLength();
    //设置喷嘴温度，默认215
    void SetNozzleTemperature(unsigned int temperature);
    //获取喷嘴温度
    unsigned int GetNozzleTemperature();
    //设置平台温度，默认120
    void SetPlatformTemperature(unsigned int temperature);
    //获取平台温度
    unsigned int GetPlatformTemperature();
    //设置喷嘴移动速度
    void SetCurveSpeed(double speed);
    //获取喷嘴移动速度
    double GetCurveSpeed();
    //设置平台移动速度
    void SetPlaneSpeed(double speed);
    //获取平台移动速度
    double GetPlaneSpeed();
    //设置层厚
    void SetThickness(double thickness);
    //获取层厚
    double GetThickness();
    //设置最大旋转角度
    void SetMaxDegree(double degree);
    //获取最大旋转角度
    double GetMaxDegree();
    //设置支撑结构的垫高
    void SetSupportStep(double input);
    //获取支撑结构的垫高
    double GetSupportStep();

private:
	//以map形式存储参数的键值对
	unordered_map<string, string> settings;
    //输出Gcode文件路径
    string gcode_filepath = "D://FiveAxisPrintting.gcode";
	//以零散单元存储各个参数
    //丝材直径:mm
    double filament_diameter = 1.75; 
    //喷嘴直径:mm
    double nozzle_diameter = 0.4;
    //挤压规模:x
    double extrude_scale = 1.0;
    //回抽长度
    double retract_length = 6.0;
    //喷嘴温度:degree
    unsigned int nozzle_temperature = 215;
    //平台温度:degree
    unsigned int platform_temperature = 120;
    //喷嘴移动速度:mm/s
    double curve_speed;
    //平台移动速度:mm/s
    double plane_speed;
    //已经挤出的丝材长度:mm
    double filament_length = 0;
    //层厚:mm
    double curve_thickness = 0.4;
    //设备支持打印的最大旋转角度:degree
    double max_degree = 60;
    //支撑结构垫高
    double step = 2;
};

