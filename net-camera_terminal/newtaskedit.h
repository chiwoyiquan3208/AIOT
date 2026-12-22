#pragma once

#include <QDialog>
#include <QTimeEdit>
#include "ui_newtaskedit.h"

class NewTaskEdit : public QDialog
{
	Q_OBJECT

public:
	NewTaskEdit(QWidget *parent = Q_NULLPTR);
	~NewTaskEdit();

private:
	Ui::NewTaskEdit ui;

signals:
	void edit_ok_clicked(int time);
	void edit_cancel_clicked();

private slots:
	void btn_ok_clicked();
	void btn_cancel_clicked();
};
