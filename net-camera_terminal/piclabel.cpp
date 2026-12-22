#include <QMouseEvent>
#include "piclabel.h"

PicLabel::PicLabel(QWidget *parent)
	: QLabel(parent)
{
}

PicLabel::~PicLabel()
{
}

void PicLabel::mousePressEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton) {
		emit show_clicked();
	}
	else if (event->button() == Qt::RightButton) {
	}
}