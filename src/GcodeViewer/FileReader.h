#pragma once
#include<string>
#include<fstream>
#include <Logging.h>
#include<vtkActor.h>
#include<vtkPolyData.h>
#include<vtkSTLReader.h>
#include<vtkSTLWriter.h>
#include<vtkOBJReader.h>
#include<vtkOBJWriter.h>
#include<vtkPLYReader.h>
#include<vtkPLYWriter.h>
#include <vtkProperty.h>
#include <vtkTransform.h>
#include <vtkLineSource.h>
#include <vtkDoubleArray.h>
#include <vtkSmartPointer.h>
#include <vtkPolyDataMapper.h>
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
	//执行Gcode文件读取命令，读取顶点坐标和法向量
	bool GcodeRead();
	//根据读取的Gcode数据生成模型(在GcodeRead后执行)
	vtkSmartPointer<vtkPolyData> GcodeToModel();
	// 执行读取文件
	virtual bool read();
	// 执行输出文件
	virtual bool write(vtkPolyData* poly);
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
	vtkSmartPointer<vtkPolyData> RotateModel(vtkPolyData* poly, double* axis1, double angle1, double* axis2, double angle2, bool isInverse = false);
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
	virtual bool read() override;
	virtual bool write(vtkPolyData* poly) override;
private:
	vtkSTLReader* stlReader;
	vtkSTLWriter* stlWriter;
};

class OBJReader : public FileReader
{
public:
	OBJReader();
	OBJReader(std::string fileName);
	virtual bool read() override;
	virtual bool write(vtkPolyData* poly) override;
private:
	vtkOBJReader* objReader;
	vtkOBJWriter* objWriter;
};

class PLYReader : public FileReader
{
public:
	PLYReader();
	PLYReader(std::string fileName);
	virtual bool read() override;
	virtual bool write(vtkPolyData* poly) override;
private:
	vtkPLYReader* plyReader;
	vtkPLYWriter* plyWriter;
};