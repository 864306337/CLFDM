#include "QStatusWidget.h"

QStatusWidget::QStatusWidget(QWidget *parent)
	: QWidget(parent)
{
	//进度条
	progressBar = new QProgressBar();
	progressBar->setRange(0, 100);
	progressBar->setValue(100);
	progressBar->setMinimumWidth(600);
	progressBar->setMaximumWidth(800);
	progressBar->setMinimumHeight(30);
	progressBar->setMaximumHeight(35);
	
	//信息栏
	statusText = new QTextEdit();
	statusText->setReadOnly(true);
	statusText->setText("Ready");

	//布局器
	QHBoxLayout* hbox = new QHBoxLayout(this);
	hbox->addWidget(progressBar, 6, Qt::AlignHCenter);
	hbox->addWidget(statusText, 4, Qt::AlignHCenter);
	this->setLayout(hbox);
}

QStatusWidget::~QStatusWidget()
{

}

void QStatusWidget::UpdateProgressBar()
{
}

void QStatusWidget::UpdateStatusText()
{
}
