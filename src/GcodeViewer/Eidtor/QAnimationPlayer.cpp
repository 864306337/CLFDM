#include "QAnimationPlayer.h"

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

	anim->SetFrameRate(60);
	anim->SetVisualizeNozzleTrack(false);
	anim->SetPoints(reader->GetGcodePoints(), reader->GetGcodeRotates());
	anim->Start();
}