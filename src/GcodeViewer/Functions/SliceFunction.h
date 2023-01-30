#pragma once
#include "BaseFunction.h"
#include "SliceStrategy/SliceStrategy.h"

#define UniformSlicer 0
#define VariableSlicer 1

class QUniformSlicer;
class QVariableSlicer;

//曲面切片功能卡
class SliceFunction : public BaseFunction
{
public:
	SliceFunction();
	~SliceFunction();

	void Execute() override;
	void Recover() override;
	void UpdateParameter(int index, double value) override;
private:
	//等厚度曲面切片
	void ExecuteUniformSlicer();
	//变厚度曲面切片
	void ExecuteVariableSlicer();

private:
	SliceStrategy* slicer;
};

//等层厚切片器(多线程)
class QUniformSlicer : public QObject
{
	QOBJECT
public:
	QUniformSlicer(QObject* parent = NULL);
	~QUniformSlicer();

public:
	//执行
	void execute();

private:
	SliceStrategy* slicer;
};