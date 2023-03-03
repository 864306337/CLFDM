#pragma once
#include <QDialog>
#include <QMovie>
#include <QLabel>

class QWaitting : public QDialog
{
	Q_OBJECT

public:
	QWaitting(QWidget* parent = nullptr);
	~QWaitting();

private:
	QMovie* movie;
	QLabel* label;
};