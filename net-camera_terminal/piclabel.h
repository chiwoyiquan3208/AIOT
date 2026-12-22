#pragma once

#include <QLabel>

class PicLabel : public QLabel
{
	Q_OBJECT

public:
	PicLabel(QWidget *parent);
	~PicLabel();

private:
	void mousePressEvent(QMouseEvent* event);

signals:
	void show_clicked();
};
