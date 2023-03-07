#include "GcodeFunction.h"
#include "QtConcurrent/qtconcurrentrun.h"
#include "Logging.h"

GcodeFunction::GcodeFunction()
{
	gcode = new GcodeWriter;
	setting = Settings::GetInstance();
	SetTypeName("生成Gcode文件");
	SetFirstButtonName("生成Gcode");
	//填充类型，类型数为1时将不会被显示
	AddType("五轴Gcode", 0);

	//初始化参数表
	SetIndex(0);
	AddParameter("喷嘴直径", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("喷嘴温度", 220, CLFDM::spinbox, 50, 600, 1);
	AddParameter("喷嘴风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台温度", 50, CLFDM::spinbox, 20, 150, 1);
	AddParameter("最大转角", 45, CLFDM::spinbox, 0, 60, 1);
	AddParameter("丝材直径", 1.75, CLFDM::spinbox, 1.0, 2.0, 0.01);
	AddParameter("回抽长度", 0, CLFDM::spinbox, 0, 10, 1);
	AddParameter("曲面打印速度", 2400, CLFDM::spinbox, 0, 4800, 10);
	AddParameter("平面打印速度", 900, CLFDM::spinbox, 0, 4800, 10);
	AddParameter("调整因子", 1.1, CLFDM::spinbox, 0.5, 1.5, 0.01);
}

GcodeFunction::~GcodeFunction()
{
	delete gcode;
}

void GcodeFunction::Execute()
{
	ProgressBar(0);
	LOG("Begin Save Gcode File...");
	QString filename = QFileDialog::getSaveFileName(nullptr, QObject::tr("Save Gcode File"), "D:/", QObject::tr("Gcode(*.gcode)"));
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", "Failed to open file");
		return;
	}
	setting->add("Gcode文件路径", filename.toStdString());

	QFuture<bool> res = QtConcurrent::run(this, &GcodeFunction::ExecuteGcodeWriter);
	if (res.result())
	{
		QMessageBox::warning(nullptr, "Success!", "Generate Gcode Done!");
	}
	else
	{
		QMessageBox::warning(nullptr, "Error!", "Generate Gcode failed!");
	}
	setting->GcodeExecuteButtonDependency();
}

void GcodeFunction::Recover()
{
	setting->GcodeRecoverButtonDependency();
}

void GcodeFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

bool GcodeFunction::ExecuteGcodeWriter()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	gcode = new GcodeWriter();
	gcode->SetSettings(setting);
	bool flag = gcode->GenerateGcode(polyDataStorage->GetCurveData(), polyDataStorage->GetPlaneData());

	renderUpdate = true;
	LOG("Generate Gcode File Completed...");
	ProgressBar(100);
	return flag;
}
