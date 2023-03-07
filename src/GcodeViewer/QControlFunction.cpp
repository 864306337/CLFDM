#include "QControlFunction.h"

#include "MainWindow.h"

QControlFunction::QControlFunction(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::QControlFunctionClass())
{
	ui->setupUi(this);
}

QControlFunction::QControlFunction(QWidget* parent, string funcName, MainWindow* winRef)
	: QWidget(parent)
	, ui(new Ui::QControlFunctionClass())
{
	ui->setupUi(this);
	//初始化管理器
	coder = QTextCodec::codecForName("GBK");
	functionManager = FunctionManager::GetInstance();
	mw = winRef;
	//获取功能
	func = functionManager->Get(funcName);
	functionName = funcName;
	//根据功能类型填充
	SetupUI();
}

QControlFunction::~QControlFunction()
{
	delete ui;
}

void QControlFunction::SetRecoverButtonEnable(bool flag)
{
	ui->recoverButton->setEnabled(flag);
}

void QControlFunction::SetExecuteButtonEnable(bool flag)
{
	ui->executeButton->setEnabled(flag);
}

void QControlFunction::InitButtonStatus()
{
	SetRecoverButtonEnable(false);
	SetExecuteButtonEnable(true);
}

void QControlFunction::updataTypeSlot(int index)
{
	func->SetIndex(index);
	paramWidgets->setCurrentIndex(index);
}

void QControlFunction::updataLineEditSlot(const QString& text)
{
	//反射获取发出信号的QObject
	QObject* obj = sender();
	QWidget* s = qobject_cast<QWidget*>(sender());
	QFormLayout* layout = qobject_cast<QFormLayout*>(paramWidgets->currentWidget()->layout());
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
	func->UpdateParameter(row, value);
}

void QControlFunction::updataSpinBoxSlot(double value)
{
	//反射获取发出信号的QObject
	QObject* obj = sender();
	QWidget* s = qobject_cast<QWidget*>(sender());
	QFormLayout* layout = qobject_cast<QFormLayout*>(paramWidgets->currentWidget()->layout());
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
	func->UpdateParameter(row, value);
	cout << "成功更新" << endl;
}

void QControlFunction::updataCheckBoxSlot(int state)
{
	//反射获取发出信号的QObject
	QObject* obj = sender();
	QWidget* s = qobject_cast<QWidget*>(sender());
	QFormLayout* layout = qobject_cast<QFormLayout*>(paramWidgets->currentWidget()->layout());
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
	func->UpdateParameter(row, state);
}

void QControlFunction::updataComboBoxSlot(int index)
{
	func->SetCurrentPattern(index);
	//反射获取发出信号的QObject
	QObject* obj = sender();
	QWidget* s = qobject_cast<QWidget*>(sender());
	QFormLayout* layout = qobject_cast<QFormLayout*>(paramWidgets->currentWidget()->layout());
	//获取参数所在行，确定位置
	int i = layout->indexOf(s);
	if (i == -1)
	{
		return;
	}
	//根据该行号判断是哪个参数需要更新
	int row;
	QFormLayout::ItemRole role;
	layout->getItemPosition(i, &row, &role);
	func->UpdateParameter(row, index);
}

void QControlFunction::executeSlot()
{
	func->Execute();
	mw->Render();
	SetRecoverButtonEnable(true);
	SetExecuteButtonEnable(false);
}

void QControlFunction::recoverSlot()
{
	func->Recover();
	mw->Render();
	SetRecoverButtonEnable(false);
	SetExecuteButtonEnable(true);
}

void QControlFunction::SetupUI()
{
	//类型设置
	SetupTypeWidget();
	//参数窗口设置
	SetupParamWidgets();
	//按键设置
	SetupButtonWidget();
}

void QControlFunction::SetupTypeWidget()
{
	if (func->GetType().size() <= 1)
	{
		ui->typeLabel->setVisible(false);
		ui->comboBox->setVisible(false);
		QGridLayout* layout = qobject_cast<QGridLayout*>(this->layout());
		layout->setRowStretch(0, 0);
	}
	else
	{
		ui->typeLabel->setVisible(true);
		ui->comboBox->setVisible(true);
		QGridLayout* layout = qobject_cast<QGridLayout*>(this->layout());
		layout->setRowStretch(0, 1);
		//更改类型名
		ui->typeLabel->setText(coder->toUnicode(func->GetTypeName().c_str()) + ":");
		//填充类型数量
		auto typeList = func->GetType();
		for (auto iter = typeList.begin(); iter != typeList.end(); iter++)
		{
			ui->comboBox->addItem(coder->toUnicode(iter->first.c_str()));
		}
		//绑定comboBox槽
		QObject::connect(ui->comboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updataTypeSlot(int)));
	}
}

void QControlFunction::SetupParamWidgets()
{
	//参数窗口设置
	paramWidgets = new QStackedWidget();
	QGridLayout* paramLayout = qobject_cast<QGridLayout*>(ui->paramFram->layout());
	paramLayout->addWidget(paramWidgets);
	for (int index = 0; index < func->GetType().size(); index++)
	{
		//初始化子窗体
		QWidget* frame = new QWidget();
		QScrollArea* scrollArea = new QScrollArea;
		scrollArea->setWidget(frame);
		paramWidgets->addWidget(frame);
		//填充子窗体
		//设置当前索引（控制类型号和参数列表）
		func->SetIndex(index);
		//取出参数列表
		QFormLayout* layout = new QFormLayout();
		auto paramList = func->GetParameterList();
		for (auto iter = paramList.begin(); iter != paramList.end(); iter++)
		{
			//处理参数编辑控件
			switch (iter->type)
			{
			case CLFDM::spinbox:
			{
				QDoubleSpinBox* spinBox = new QDoubleSpinBox();
				spinBox->setParent(frame);
				spinBox->setValue(iter->value);
				spinBox->setMinimum(iter->range[0]);
				spinBox->setMaximum(iter->range[1]);
				spinBox->setSingleStep(iter->step);
				spinBox->setMaximumWidth(200);
				spinBox->setMinimumWidth(150);
				spinBox->setBaseSize(150, 20);
				layout->addRow(coder->toUnicode(iter->name.c_str()), spinBox);
				QObject::connect(spinBox, SIGNAL(valueChanged(double)), this, SLOT(updataSpinBoxSlot(double)));
				break;
			}
			case CLFDM::checkbox:
			{
				QCheckBox* checkBox = new QCheckBox();
				checkBox->setChecked(iter->value);
				layout->addRow(coder->toUnicode(iter->name.c_str()), checkBox);
				QObject::connect(checkBox, SIGNAL(stateChanged(int)), this, SLOT(updataCheckBoxSlot(int)));
				break;
			}
			case CLFDM::combobox:
			{
				QComboBox* comboBox = new QComboBox();
				auto patternList = func->GetPattern();
				for (auto j = patternList.begin(); j != patternList.end(); j++)
				{
					comboBox->addItem(coder->toUnicode(j->first.c_str()));
				}
				comboBox->setMaximumWidth(200);
				comboBox->setMinimumWidth(150);
				comboBox->setBaseSize(150, 20);
				layout->addRow(coder->toUnicode(iter->name.c_str()), comboBox);
				QObject::connect(comboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updataComboBoxSlot(int)));
				break;
			}
			case CLFDM::lineedit:
			{
				QDoubleValidator* validator = new QDoubleValidator();
				validator->setRange(0, iter->range[0], iter->range[1]);
				QLineEdit* lineEdit = new QLineEdit();
				lineEdit->setValidator(validator);
				lineEdit->setText(QString::number(iter->value, 'f', 2));
				layout->addRow(coder->toUnicode(iter->name.c_str()), lineEdit);
				QObject::connect(lineEdit, SIGNAL(textChanged(const QString&)), this, SLOT(updataLineEditSlot(const QString&)));
				break;
			}
			default:
				break;
			}
		}
		layout->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
		frame->setLayout(layout);
	}
	func->SetIndex(0);
}

void QControlFunction::SetupButtonWidget()
{
	ui->executeButton->setText(coder->toUnicode(func->GetFirstButtonName().c_str()));
	ui->recoverButton->setText(coder->toUnicode(func->GetSecondButtonName().c_str()));
	SetRecoverButtonEnable(false);
	SetExecuteButtonEnable(true);
	QObject::connect(ui->executeButton, SIGNAL(clicked()), this, SLOT(executeSlot()));
	QObject::connect(ui->recoverButton, SIGNAL(clicked()), this, SLOT(recoverSlot()));
}

void QControlFunction::SyncParameter()
{
	//获取参数集
	Settings* setting = Settings::GetInstance();
	//获取layout并遍历所有widget
	QFormLayout* layout = qobject_cast<QFormLayout*>(paramWidgets->currentWidget()->layout());
	int num = layout->count();
	for (int i = 0; i < num; i++)
	{
		auto item = layout->itemAt(i);
		//判断是否控件
		if (item && item->widget())
		{
			//判断标签则跳过
			string widgetType = item->widget()->metaObject()->className();
			if (widgetType == "QLabel")
			{
				continue;
			}
			//获取参数名称
			
			int row;
			QFormLayout::ItemRole role;
			layout->getItemPosition(i, &row, &role);
			string name = func->GetParameterName(row);
			//同步参数显示数值
			if (widgetType == "QDoubleSpinBox")
			{
				QDoubleSpinBox* w = qobject_cast<QDoubleSpinBox*>(item->widget());
				w->setValue(setting->get<double>(name));
			}
			else if (widgetType == "QComboBox")
			{
				QComboBox* w = qobject_cast<QComboBox*>(item->widget());
				w->setCurrentIndex(int(setting->get<double>(name)));
			}
			else if (widgetType == "QLineEdit")
			{
				QLineEdit* w = qobject_cast<QLineEdit*>(item->widget());
				w->setText(QString::fromStdString(setting->get<string>(name)));
			}
			else if (widgetType == "QCheckBox")
			{
				QCheckBox* w = qobject_cast<QCheckBox*>(item->widget());
				w->setChecked(setting->get<bool>(name));
			}
		}
	}
}

void QControlFunction::paintEvent(QPaintEvent* event)
{
	SyncParameter();
	setting = Settings::GetInstance();
	if (setting->GetRenderTag())
	{
		mw->Render();
		setting->SetRenderTag(false);
	}
}


