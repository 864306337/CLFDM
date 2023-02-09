#pragma once
#include "ui_QPrinterSettings.h"

class QPrinterSettings : public QWidget
{
	Q_OBJECT
public:
	QPrinterSettings(QWidget* parents = 0);
	~QPrinterSettings();


	

private:
	void SetupUI();
	void SetupConnection();
	//增加喷嘴参数
	void AddExtruderParam(QWidget* parent = nullptr);
	//更新参数值
	void UpdateParameter();


public slots:
	void ConfirmSlot();
	void ApplySlot();
	void CancelSlot();
	void ChangeExtruderSlot(int i);

private:
	Ui::PrinterSettings *ui;
	std::vector<QWidget*> extruderParam;

	QWidget* scrollWidget;						//喷嘴参数窗口
};