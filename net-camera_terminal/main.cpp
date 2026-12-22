/*
 * author: wudding@hotmail.com
 */

#include "netcamera.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    NetCamera w;
    w.show();
    return a.exec();
}
