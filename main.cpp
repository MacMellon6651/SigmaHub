#include "mainwindow.h"
#include <QApplication>
#include <QIcon>
#include <QCoreApplication>

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Устанавливаем метаданные один раз здесь
    QCoreApplication::setOrganizationName("SigmaDev");
    QCoreApplication::setApplicationName("SigmaHub");

    LoginWindow login;
    if (login.exec() == QDialog::Accepted) {
        MainWindow w;
        w.currentExpiryDate = login.expiryDate;
        w.show();
        return a.exec();
    }
    return 0;
}