#include "QAnimationPlayer.h"
#include <QMessageBox>

QAnimationPlayer::QAnimationPlayer(QObject* parent)
{
	anim = new Animation();
	reader = new FileReader();
}

QAnimationPlayer::~QAnimationPlayer()
{
	delete anim;
	delete reader;
}

void QAnimationPlayer::play(QString name)
{
	reader->SetFileName(name.toStdString());
	reader->GcodeRead();
	if (reader->GetGcodePoints()->GetNumberOfPoints() == 0)
	{
		QMessageBox::warning(nullptr, "Warning", QString::fromLocal8Bit("读取的Gcode内容有误,无法生成打印动画"));
		return;
	}
	anim->SetFrameRate(60);
	anim->SetVisualizeNozzleTrack(false);
	anim->SetPoints(reader->GetGcodePoints(), reader->GetGcodeRotates());
	anim->Start();
}