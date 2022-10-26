#pragma once

#include <QWidget>
#include <QDialog>
#include "ui_QToolKit.h"

#include <PolyDataStorage.h>
#include <ToolKitManager.h>

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QValidator>
#include <QTextCodec>
#include <QCheckBox>
#include <QTextEdit>

QT_BEGIN_NAMESPACE
namespace Ui { class QToolKitClass; };
QT_END_NAMESPACE

class MainWindow;

class QToolKit : public QDialog
{
	Q_OBJECT

public:
	QToolKit(QWidget *parent = nullptr);
	QToolKit(QWidget *parent, string func);
	~QToolKit();

private slots:
	//更新单个参数到工具中
	void updataParamSlot(const QString& text);
	//执行按钮
	void executeSlot();
	//还原按钮
	void recoverSlot();

private:
	//根据调用的工具填充ui
	void SetupUI();

private:
	Ui::QToolKitClass *ui;

	QTextCodec* coder;
	PolyDataStorage* polyDataStorage;
	ToolKitManager* toolkitManager;

	BaseTool* tool;
	MainWindow* mw;
};
