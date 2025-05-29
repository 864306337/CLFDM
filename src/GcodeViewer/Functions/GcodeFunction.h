#pragma once
#include "BaseFunction.h"
#include "GcodeWriter.h"
#include <QFutureWatcher>
#include <QFileDialog>
#include <QMessageBox>
#include "QWaitting.h"
#include <QString>

#define ABGcode 0
#define ACGcode 1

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
	GcodeWriter* gcode;					//gcodeÉú³ÉÆ÷

	QFuture<bool> future;				
	QFutureWatcher<bool> watcher;
	QWaitting* waitting;
};