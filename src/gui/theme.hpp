#pragma once
#include <QString>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>

namespace Theme {

// Возвращает строку стилей QSS в тёмной теме с зелёными акцентами.
inline QString styleSheet() {
    return R"(
        /*  Общее: тёмная тема */
        QWidget {
            background-color: #1e1e1e;
            color: #cccccc;
            font-family: "Segoe UI", "Ubuntu", sans-serif;
            font-size: 13px;
        }
        QMainWindow { background-color: #1e1e1e; }

        /*  Сайдбар  */
        QListWidget#sidebar {
            background-color: #252526;
            border: none;
            outline: none;
            padding-top: 8px;
        }
        QListWidget#sidebar::item {
            padding: 10px 16px;
            border: none;
            border-left: 3px solid transparent;
            color: #b0b0b0;
        }
        QListWidget#sidebar::item:hover {
            background-color: #2a2d2e;
            color: #ffffff;
        }
        QListWidget#sidebar::item:selected {
            background-color: #37373d;
            color: #ffffff;
            border-left: 3px solid #22c55e;
        }
        QListWidget#sidebar::item:disabled {
            color: #5a5a5a;
        }

        /*  Заголовок  */
        QLabel#appTitle {
            color: #86efac;
            font-size: 14px;
            font-weight: bold;
            padding: 14px 16px;
            background-color: #252526;
            border-bottom: 1px solid #1e1e1e;
            letter-spacing: 1px;
        }

        /*  Кнопки: зелёный градиент, сильное скругление  */
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #15803d, stop:1 #22c55e);
            color: #ffffff;
            border: 1px solid #16a34a;
            padding: 8px 18px;
            border-radius: 8px;
            min-height: 22px;
            font-weight: 500;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #16a34a, stop:1 #4ade80);
            border: 1px solid #4ade80;
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #0f5c2c, stop:1 #15803d);
        }
        QPushButton:disabled {
            background: #2a2a2a;
            color: #6b6b6b;
            border: 1px solid #3a3a3a;
        }

        /* Вторичные кнопки: тёмные, но с зелёной рамкой */
        QPushButton#secondary {
            background-color: #3c3c3c;
            color: #cccccc;
            border: 1px solid #22c55e;
        }
        QPushButton#secondary:hover {
            background-color: #4a4a4a;
            border: 1px solid #4ade80;
        }
        QPushButton#secondary:checked {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #15803d, stop:1 #22c55e);
            color: #ffffff;
            border: 1px solid #4ade80;
        }

        /* Поля ввода и QComboBox: тёмные, зелёная рамка */
        QLineEdit, QTextEdit, QComboBox {
            background-color: #2d2d2d;
            color: #cccccc;
            border: 1px solid #3c3c3c;
            border-radius: 8px;
            padding: 7px 12px;
            selection-background-color: #15803d;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QTextEdit:focus, QComboBox:focus {
            border: 2px solid #22c55e;
            background-color: #2a2a2a;
            padding: 6px 11px;
        }
        QLineEdit:read-only, QTextEdit:read-only {
            background-color: #252526;
            color: #8a8a8a;
        }

        /* QComboBox — раскрывающийся список */
        QComboBox::drop-down {
            border: none;
            width: 22px;
        }
        QComboBox QAbstractItemView {
            background-color: #2d2d2d;
            color: #cccccc;
            border: 1px solid #22c55e;
            border-radius: 6px;
            selection-background-color: #15803d;
            selection-color: #ffffff;
            outline: none;
        }

        /* Метки */
        QLabel { color: #cccccc; }

        /* Группы */
        QGroupBox {
            border: 1px solid #3c3c3c;
            border-radius: 10px;
            margin-top: 14px;
            padding-top: 14px;
            font-weight: bold;
            color: #4ade80;
            background-color: #202020;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 6px;
            background-color: #1e1e1e;
        }

        /* Лог */
        QTextEdit#log {
            background-color: #1a1a1a;
            border-top: 1px solid #3c3c3c;
            border-radius: 0;
            font-family: "Consolas", "Monospace";
            font-size: 12px;
            color: #86efac;
        }

        /* Скроллбары */
        QScrollBar:vertical {
            background: #1e1e1e;
            width: 12px;
            border: none;
        }
        QScrollBar::handle:vertical {
            background: #424242;
            border-radius: 6px;
            min-height: 20px;
        }
        QScrollBar::handle:vertical:hover { background: #4f4f4f; }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical { height: 0; }

        QScrollBar:horizontal {
            background: #1e1e1e;
            height: 12px;
            border: none;
        }
        QScrollBar::handle:horizontal {
            background: #424242;
            border-radius: 6px;
            min-width: 20px;
        }
        QScrollBar::add-line:horizontal,
        QScrollBar::sub-line:horizontal { width: 0; }
    )";
}

// Типы иконок для элементов навигации в сайдбаре.
enum class Icon { Shield, Lock, Hash, Pen, Key };

// Генерирует иконку 32x32 программно через QPainter.
// По умолчанию используется мятный цвет (#86efac) на прозрачном фоне.
inline QIcon makeIcon(Icon type, const QColor& color = QColor(0x86, 0xef, 0xac)) {
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent); // Прозрачный фон холста
    
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing); // Включаем сглаживание линий
    
    QPen pen(color, 2.2); // Цвет и толщина линий (2.2 пикселя)
    p.setPen(pen);

    switch (type) {
    case Icon::Shield: {
        // Щит с галочкой внутри (2FA)
        QPainterPath path;
        path.moveTo(16, 3); path.lineTo(27, 8); path.lineTo(27, 17);
        path.quadTo(27, 26, 16, 29); path.quadTo(5, 26, 5, 17);
        path.lineTo(5, 8); path.closeSubpath();
        p.drawPath(path);
        p.drawLine(11, 15, 15, 19);
        p.drawLine(15, 19, 22, 11);
        break;
    }
    case Icon::Lock: {
        // Замок с дужкой и скважиной (Шифрование)
        p.drawRoundedRect(7, 14, 18, 14, 2, 2);
        QPainterPath arc;
        arc.moveTo(11, 14); arc.lineTo(11, 10);
        arc.quadTo(11, 5, 16, 5); arc.quadTo(21, 5, 21, 10);
        arc.lineTo(21, 14);
        p.drawPath(arc);
        p.drawEllipse(QPointF(16, 20), 1.5, 1.5);
        p.drawLine(16, 21, 16, 24);
        break;
    }
    case Icon::Hash: {
        // Решётка из двух вертикальных и двух горизонтальных линий (Хеширование)
        p.drawLine(11, 6, 8, 26);
        p.drawLine(21, 6, 18, 26);
        p.drawLine(5, 12, 27, 12);
        p.drawLine(4, 20, 26, 20);
        break;
    }
    case Icon::Pen: {
        // Стилизованное перо с наконечником (ЭЦП)
        QPainterPath path;
        path.moveTo(6, 26); path.lineTo(9, 17); path.lineTo(23, 3);
        path.lineTo(29, 9); path.lineTo(15, 23); path.closeSubpath();
        p.drawPath(path);
        p.drawLine(9, 17, 15, 23);
        break;
    }
    case Icon::Key: {
        // Ключ с круглой головкой и двумя зубцами (Ключи)
        p.drawEllipse(QPointF(11, 11), 6, 6);
        p.drawLine(15, 15, 27, 27);
        p.drawLine(22, 22, 26, 18);
        p.drawLine(26, 26, 29, 23);
        break;
    }
    }
    p.end();
    return QIcon(pm);
}

} // namespace Theme