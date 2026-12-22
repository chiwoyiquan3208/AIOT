#pragma once

#include <QWidget>
#include "ui_task.h"

class Task : public QWidget
{
	Q_OBJECT

public:
	Task(QWidget *parent = Q_NULLPTR, int time = 0);
	~Task();

private:
	Ui::Task ui;
	int snaptime;

signals:
	void btn_del_clicked(int time);
private slots:
	void tsk_btn_del_clicked();
};
