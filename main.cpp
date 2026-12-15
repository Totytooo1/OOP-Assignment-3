#include "mainwindow.h"
#include "Theme.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setStyle("Fusion");              // ستايل ثابت على كل الأجهزة
    a.setStyleSheet(appStyleSheet());  // الثيم بتاعنا

    MainWindow w;
    w.showMaximized();                 // ملء الشاشة
    return QApplication::exec();
}