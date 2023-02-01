#pragma once
#include "BaseFunction.h"
#include "GcodeWriter.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QString>

class GcodeFunction : public BaseFunction
{
public:
	GcodeFunction();
	~GcodeFunction();

	void Execute() override;
	void Recover() override;
	void UpdateParameter(int index, double value) override;

private:
	bool ExecuteGcodeWriter();

private:
	GcodeWriter* gcode;
};