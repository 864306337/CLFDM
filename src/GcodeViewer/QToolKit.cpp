#include "QToolKit.h"
#include "MainWindow.h"

QToolKit::QToolKit(QWidget* parent)
	: QDialog(parent)
	, ui(new Ui::QToolKitClass())
{
	ui->setupUi(this);
}

QToolKit::QToolKit(QWidget* parent, string func)
	: QDialog(parent)
	, ui(new Ui::QToolKitClass())
{
	setAttribute(Qt::WA_DeleteOnClose); //关闭时删除该组件
	ui->setupUi(this);

	//初始化管理器
	coder = QTextCodec::codecForName("GBK");
	toolkitManager = ToolKitManager::GetInstance();
	mw = qobject_cast<MainWindow*>(parentWidget());
	//获取工具
	this->tool = toolkitManager->Get(func);
	//根据工具填充
	SetupUI();
	
}


QToolKit::~QToolKit()
{
	delete ui;
}

void QToolKit::updataParamSlot(const QString& text)
{
	//反射获取发出信号的QObject
	QObject* obj = sender();
	QWidget* s = qobject_cast<QWidget*>(sender());
	//获取布局
	QFormLayout* layout = qobject_cast<QFormLayout*>(ui->paramScrollWidget->layout());
	//获取参数所在行，确定位置
	int index = layout->indexOf(s);
	if (index == -1)
	{
		return;
	}
	//根据该行号判断是哪个参数需要更新
	int row;	
	QFormLayout::ItemRole role;
	layout->getItemPosition(index, &row, &role);
	//将text转成double，更新工具的参数
	double value = text.toDouble();
	tool->UpdateParameter(row, value);
}

void QToolKit::executeSlot()
{
	bool valid = tool->ExecuteTool();
	mw->Render();
	if (valid == false)
	{
		QMessageBox::warning(this, "Warning", coder->toUnicode("模型超出可打印范围，请调整模型"));
	}
}

void QToolKit::recoverSlot()
{
	tool->Recover();
	mw->Render();
}

void QToolKit::SetupUI()
{
	setMinimumSize(250, 300);
	setMaximumSize(300, 360);
	setBaseSize(250, 300);
	//更改标题
	setWindowTitle(coder->toUnicode(tool->GetTitle().c_str()));
	//添加描述
	QString description = coder->toUnicode(tool->GetDescription().c_str());
	ui->discribleLabel->setText(description);
	//添加参数
	auto paramList = tool->GetParameterList();
	//参数列表中参数数量>0则填充参数
	if (paramList.size() > 0)		
	{
		QFormLayout* layout = new QFormLayout();
		for (auto iter = paramList.begin(); iter != paramList.end(); iter++)
		{
			QLabel* paramLabel = new QLabel();
			paramLabel->setText(QString::fromStdString(iter->first) + ":");

			QLineEdit* paramEdit = new QLineEdit();
			paramEdit->setText(QString::number(iter->second, 'f', 2));

			QObject::connect(paramEdit, SIGNAL(textChanged(const QString&)), this, SLOT(updataParamSlot(const QString&)));

			layout->addRow(paramLabel, paramEdit);
		}
		layout->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
		layout->setHorizontalSpacing(2);
		layout->setFormAlignment(Qt::AlignTop);
		layout->setLabelAlignment(Qt::AlignCenter);
		ui->paramScrollWidget->setLayout(layout);
	}
	//参数列表中参数量=0则提取文本信息
	else
	{
		QGridLayout* layout = new QGridLayout();
		QTextEdit* textEdit = new QTextEdit();
		textEdit->setText(coder->toUnicode(tool->GetText().c_str()));
		layout->addWidget(textEdit);
		ui->paramScrollWidget->setLayout(layout);
	}
	//设置按钮本文
	ui->executeButton->setText(coder->toUnicode(tool->GetExecuteText().c_str()));
	ui->recoverButton->setText(coder->toUnicode(tool->GetRecoverText().c_str()));
	//绑定按钮的信号与槽
	QObject::connect(ui->executeButton, SIGNAL(clicked()), this, SLOT(executeSlot()));
	QObject::connect(ui->recoverButton, SIGNAL(clicked()), this, SLOT(recoverSlot()));
}

