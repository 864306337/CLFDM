#pragma once

#include <QWidget>
#include <QProgressBar>
#include <QTextEdit>
#include <QHBoxLayout>

class QStatusWidget  : public QWidget
{
	Q_OBJECT

public:
	QStatusWidget(QWidget *parent = nullptr);
	~QStatusWidget();

public:
	//更新进度条
	void UpdateProgressBar();
	//更新信息
	void UpdateStatusText();

private:
	QProgressBar* progressBar;
	QTextEdit* statusText;
};
