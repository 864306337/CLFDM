#pragma once
#include<string>
#include<fstream>
#include <Logging.h>
#include<vtkActor.h>
#include<vtkCommand.h>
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

//错误捕捉器
class ErrorObserver : public vtkCommand
{
public:
	ErrorObserver()
		: Error(false), Warning(false), ErrorMessage(""), WarningMessage("")
	{
	}
	static ErrorObserver* New()
	{
		return new ErrorObserver;
	}
	bool GetError() const
	{
		return this->Error;
	}
	bool GetWarning() const
	{
		return this->Warning;
	}
	void Clear()
	{
		this->Error = false;
		this->Warning = false;
		this->ErrorMessage = "";
		this->WarningMessage = "";
	}
	virtual void Execute(vtkObject* vtkNotUsed(caller), unsigned long event,
		void* calldata)
	{
		switch (event)
		{
		case vtkCommand::ErrorEvent:
			ErrorMessage = static_cast<char*>(calldata);
			this->Error = true;
			break;
		case vtkCommand::WarningEvent:
			WarningMessage = static_cast<char*>(calldata);
			this->Warning = true;
			break;
		}
	}
	std::string GetErrorMessage()
	{
		return ErrorMessage;
	}
	std::string GetWarningMessage()
	{
		return WarningMessage;
	}

private:
	bool Error;
	bool Warning;
	std::string ErrorMessage;
	std::string WarningMessage;
};

//文件存取器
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