#include <QApplication>
#include "gui/MainWindow.hpp"
#include "gui/theme.hpp"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    
    // Применяем глобальную таблицу стилей
    a.setStyleSheet(Theme::styleSheet());
    
    MainWindow w;
    w.show();
    
    return a.exec();
}