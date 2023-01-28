#pragma once
#include "FileReader.h"
#include "Animation.h"

#include <QWidget>

//打印路径可视化工具(多线程)
class QAnimationPlayer : public QObject
{
	Q_OBJECT
public:
	QAnimationPlayer(QObject* parent = NULL);
	~QAnimationPlayer();

public slots:
	void play(QString name);

private:
	Animation* anim;
	FileReader* reader;
};