#ifndef CROSSHAIROVERLAY_H
#define CROSSHAIROVERLAY_H

#include <QWidget>
#include <QPainter>

class CrosshairOverlay : public QWidget {
    Q_OBJECT
public:
    explicit CrosshairOverlay(QWidget *parent = nullptr) : QWidget(parent) {
        // Делаем окно прозрачным, без рамок и поверх всех окон
        setWindowFlags(Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint | Qt::Tool);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents); // Прокликивается насквозь
        
        setFixedSize(100, 100); // Размер области прицела
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        
        // Рисуем красный полупрозрачный прицел
        p.setPen(QPen(QColor(255, 0, 0, 200), 2));
        
        int midX = width() / 2;
        int midY = height() / 2;
        int gap = 5;    // Дыра в центре
        int len = 15;   // Длина линий

        // Линии: лево, право, верх, низ
        p.drawLine(midX - len, midY, midX - gap, midY);
        p.drawLine(midX + gap, midY, midX + len, midY);
        p.drawLine(midX, midY - len, midX, midY - gap);
        p.drawLine(midX, midY + gap, midX, midY + len);
    }
};

#endif // CROSSHAIROVERLAY_H