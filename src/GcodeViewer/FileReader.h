#pragma once
#include<string>
#include<fstream>
#include<vtkSTLReader.h>
#include<vtkSTLWriter.h>
#include<vtkOBJReader.h>
#include<vtkOBJWriter.h>
#include<vtkPLYReader.h>
#include<vtkPLYWriter.h>
#include<vtkPolyData.h>
#include<vtkActor.h>
#include <vtkDoubleArray.h>
#include <vtkPolyDataMapper.h>
#include <vtkSmartPointer.h>
#include <vtkProperty.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>

#include <Logging.h>

class FileReader {
public:
	FileReader();
	FileReader(std::string fileName);
	~FileReader();
	//输入输入文件名，支持STL文件
	void SetFileName(std::string fileName);
	//设置输出文件名，支持STL文件
	void SetOutputFileName(std::string fileName);
	//执行Gcode文件读取命令，读取顶点坐标和法向量
	bool GcodeRead();

	// 执行读取文件
	virtual bool read();
	// 执行输出文件
	virtual bool write();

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

protected:
	std::string fileName;
	std::string outputFileName;
	vtkPolyData* polyData;

private:
	std::string gcodeWriter;
	
	vtkActor* actor;

	vtkPoints* gcodePoints;
	vtkDoubleArray* gcodeRotates;

	double step = 0; //模型垫高的高度
};

class STLReader : public FileReader
{
public:
	STLReader();
	STLReader(std::string fileName);
	virtual bool read();

private:
	vtkSTLReader* stlReader;
	vtkSTLWriter* stlWriter;
};

class OBJReader : public FileReader
{
public:
	OBJReader();
	OBJReader(std::string fileName);
	virtual bool read();

private:
	vtkOBJReader* objReader;
	vtkOBJWriter* objWriter;
};

class PLYReader : public FileReader
{
public:
	PLYReader();
	PLYReader(std::string fileName);
	virtual bool read();

private:
	vtkPLYReader* plyReader;
	vtkPLYWriter* plyWriter;
};