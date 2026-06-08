#pragma once
#include<string>
#include<fstream>
#include<vtkSTLReader.h>
#include<vtkSTLWriter.h>
#include<vtkPolyData.h>
#include<vtkActor.h>
#include <vtkDoubleArray.h>
#include <vtkPolyDataMapper.h>
#include <vtkSmartPointer.h>
#include <vtkProperty.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>

class FileReader {
public:
	FileReader();
	FileReader(std::string fileName);
	~FileReader();
	//输入输入文件名，支持STL文件
	void SetFileName(std::string fileName);
	//设置输出文件名，支持STL文件
	void SetOutputFileName(std::string fileName);
	//执行STL文件读取命令
	bool StlRead();
	//执行STL文件输出命令
	bool StlWrite(vtkPolyData* output);
	//执行STL文件输出命令
	bool StlWrite(std::string outfilename, vtkPolyData* output);
	//执行Gcode文件读取命令，读取顶点坐标和法向量
	bool GcodeRead();

	vtkSTLReader* GetReader();
	vtkPolyData* GetPolyData();
	vtkActor* GetActor();
	//获取XYZ轴坐标值
	vtkPoints* GetGcodePoints();
	//获取AB轴旋转角度值
	vtkDoubleArray* GetGcodeRotates();
	//设置支撑结构的垫高(初始值为0)
	void SetSupportStep(double input);
	//获取支撑结构的垫高
	double GetSupportStep();
protected:
	void GCommands(char* command);

private:
	std::string fileName;
	std::string outputFileName;
	vtkSTLReader* stlReader;
	vtkSTLWriter* stlWriter;
	std::string gcodeWriter;
	vtkPolyData* polyData;
	vtkActor* actor;

	vtkPoints* gcodePoints;
	vtkDoubleArray* gcodeRotates;

	double step = 0; //模型垫高的高度
};