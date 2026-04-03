#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QGroupBox>
#include <QVector>
#include <QMap>
#include <QSettings>
#include <QKeyEvent>
#include <QProgressBar> // Added for macroProgress
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QStackedWidget>
#include <atomic>
#include <thread>
#include <windows.h>
#include "QHotkey.h" 
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPainterPath>
#include <QDialog>
#include <QLineEdit>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QDate>
#include <QCheckBox>

struct Stage {
    double downForce;
    double sideForce;
    int delay;
    int shotsCount;
};

struct MacrosParams {
    QVector<Stage> stages;
};

struct RecordPoint {
    int dx;
    int dy;
    int dt;
};

struct MacroItem {
    QString path;
    QString bind;
};

class LoginWindow : public QDialog {
    Q_OBJECT
public:
    explicit LoginWindow(QWidget *parent = nullptr);
    QString expiryDate; // Сюда сохраним дату для показа в оверлее

private slots:
    void onLoginClick();
    void onNetworkResult(QNetworkReply* reply);

protected:
    void mousePressEvent(QMouseEvent *event) override {
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons() & Qt::LeftButton) {
            move(event->globalPosition().toPoint() - m_dragPosition);
            event->accept();
        }
    }
private:
    QPoint m_dragPosition;
    QLineEdit* keyInput;
    QPushButton* btnLogin;
    QNetworkAccessManager* networkManager;
    QCheckBox* rememberMe;
    QString getDecryptedUrl();
};

class OverlayWidget : public QLabel {
    Q_OBJECT
private:
    QPoint m_dragPosition;
public:
    explicit OverlayWidget(QWidget *parent = nullptr) : QLabel(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    
    // Единый стиль для старта
    setStyleSheet(
        "QLabel {"
        "  background-color: rgba(15, 15, 20, 200);"
        "  color: #00FF41;"
        "  border: 2px solid #00FF41;"
        "  border-radius: 8px;"
        "  padding: 10px;"
        "  font-family: 'Segoe UI', Arial, sans-serif;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "}"
    );
    setText("SIGMA HUB: READY\nF5 to Record");
    adjustSize();
}

protected:
    // Позволяет перетаскивать оверлей за любое место
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
            event->accept();
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons() & Qt::LeftButton) {
            move(event->globalPosition().toPoint() - m_dragPosition);
            event->accept();
        }
    }
};

class InteractivePlot : public QLabel {
    Q_OBJECT
public:
    explicit InteractivePlot(QWidget *parent = nullptr) : QLabel(parent) {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_Hover);
        setAttribute(Qt::WA_OpaquePaintEvent); // Говорит системе, что виджет сам рисует фон
        setAttribute(Qt::WA_NoSystemBackground); // Отключает стандартную очистку фона (убирает мерцание)
    }

    QList<RecordPoint>* patternPtr = nullptr;
    int selectedIdx = -1;
    double scale = 1.0;
    double offsetX = 0, offsetY = 0;
    bool isAutoScaled = false;
    bool isPanning = false;
    QPointF lastMousePos;

    // Метод для зума (вызывается и колесиком, и кнопками + / -)
    void applyZoom(double factor, QPointF center) {
        offsetX = center.x() - (center.x() - offsetX) * factor;
        offsetY = center.y() - (center.y() - offsetY) * factor;
        scale *= factor;
        update();
    }

signals:
    void patternChanged();
    void aboutToModify(); // Сигнал для сохранения истории (Undo)

protected:
    void resizeEvent(QResizeEvent *event) override {
        QLabel::resizeEvent(event);
        isAutoScaled = false;
    }

    void paintEvent(QPaintEvent *event) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor(15, 15, 20));

        if (!patternPtr || patternPtr->isEmpty()) {
            painter.setPen(Qt::gray);
            painter.drawText(rect(), Qt::AlignCenter, "READY TO RECORD");
            return;
        }

        // Сетка
        painter.setPen(QPen(QColor(255, 255, 255, 10), 1));
        double gridStep = 50 * scale;
        for(double i = fmod(offsetX, gridStep); i < width(); i += gridStep) painter.drawLine(i, 0, i, height());
        for(double i = fmod(offsetY, gridStep); i < height(); i += gridStep) painter.drawLine(0, i, width(), i);

        // Расчет и отрисовка траектории
        QVector<QPointF> p;
        double curX = 0, curY = 0;
        p.append(QPointF(offsetX, offsetY));
        for (const auto& pt : *patternPtr) {
            curX += pt.dx; curY += pt.dy;
            p.append(QPointF(curX * scale + offsetX, curY * scale + offsetY));
        }

        painter.setPen(QPen(QColor("#00FF41"), 2));
        painter.setOpacity(0.6);
        for (int i = 0; i < p.size() - 1; ++i) painter.drawLine(p[i], p[i+1]);

        painter.setOpacity(1.0);
        for (int i = 0; i < p.size(); ++i) {
            bool isSelected = (selectedIdx == i - 1);
            painter.setBrush(isSelected ? QColor("#FF0055") : (i==0 ? Qt::white : QColor("#00FF41")));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(p[i], isSelected ? 6 : 3, isSelected ? 6 : 3);
        }
    }

    void wheelEvent(QWheelEvent *event) override {
        applyZoom((event->angleDelta().y() > 0) ? 1.1 : 0.9, event->position());
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (!patternPtr) return;

        // ЛОГИКА ПКМ (Удаление / Создание)
        if (event->button() == Qt::RightButton) {
            emit aboutToModify(); // Сохраняем историю перед правкой!
            
            double curX = 0, curY = 0;
            int targetIdx = -1;
            for (int i = 0; i < patternPtr->size(); ++i) {
                curX += (*patternPtr)[i].dx; curY += (*patternPtr)[i].dy;
                QPointF nodePos(curX * scale + offsetX, curY * scale + offsetY);
                if (QLineF(event->position(), nodePos).length() < 15) {
                    targetIdx = i; break;
                }
            }

            if (targetIdx != -1) {
                if (targetIdx + 1 < patternPtr->size()) {
                    (*patternPtr)[targetIdx + 1].dx += (*patternPtr)[targetIdx].dx;
                    (*patternPtr)[targetIdx + 1].dy += (*patternPtr)[targetIdx].dy;
                }
                patternPtr->removeAt(targetIdx);
            } else {
                double clickX = (event->position().x() - offsetX) / scale;
                double clickY = (event->position().y() - offsetY) / scale;
                int insertIdx = 0;
                double minDist = 1e9, tempX = 0, tempY = 0;

                for (int i = 0; i < patternPtr->size(); ++i) {
                    double d = QLineF(clickX, clickY, tempX, tempY).length();
                    if (d < minDist) { minDist = d; insertIdx = i; }
                    tempX += (*patternPtr)[i].dx; tempY += (*patternPtr)[i].dy;
                }
                if (QLineF(clickX, clickY, tempX, tempY).length() < minDist) insertIdx = patternPtr->size();

                double prevX = 0, prevY = 0;
                for(int i = 0; i < insertIdx; ++i) { prevX += (*patternPtr)[i].dx; prevY += (*patternPtr)[i].dy; }

                RecordPoint newPt;
                newPt.dx = qRound(clickX - prevX); newPt.dy = qRound(clickY - prevY); newPt.dt = 10;

                if (insertIdx < patternPtr->size()) {
                    (*patternPtr)[insertIdx].dx -= newPt.dx;
                    (*patternPtr)[insertIdx].dy -= newPt.dy;
                }
                patternPtr->insert(insertIdx, newPt);
            }
            emit patternChanged();
            update();
            return;
        }

        // ЛОГИКА ЛКМ (Перетаскивание)
        if (event->button() == Qt::LeftButton) {
            selectedIdx = -1;
            double curX = 0, curY = 0;
            for (int i = 0; i < patternPtr->size(); ++i) {
                curX += (*patternPtr)[i].dx; curY += (*patternPtr)[i].dy;
                if (QLineF(event->position(), QPointF(curX * scale + offsetX, curY * scale + offsetY)).length() < 15) {
                    emit aboutToModify(); // Перед началом перетаскивания сохраняем историю
                    selectedIdx = i;
                    setCursor(Qt::ClosedHandCursor);
                    update();
                    return;
                }
            }
            isPanning = true;
            lastMousePos = event->position();
            setCursor(Qt::SizeAllCursor);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (selectedIdx != -1) {
            double prevX = 0, prevY = 0;
            for(int i = 0; i < selectedIdx; ++i) { prevX += (*patternPtr)[i].dx; prevY += (*patternPtr)[i].dy; }
            (*patternPtr)[selectedIdx].dx = qRound((event->position().x() - offsetX) / scale - prevX);
            (*patternPtr)[selectedIdx].dy = qRound((event->position().y() - offsetY) / scale - prevY);
            emit patternChanged();
        } else if (isPanning) {
            QPointF delta = event->position() - lastMousePos;
            offsetX += delta.x(); offsetY += delta.y();
            lastMousePos = event->position();
        }
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        selectedIdx = -1; isPanning = false;
        setCursor(Qt::ArrowCursor);
        update();
    }
};

class MainWindow : public QWidget {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    QString currentExpiryDate;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override; // Added declaration
    void showEvent(QShowEvent* event) override;     // Added declaration


private slots:
    void switchMode(); 
    void onSaveRecord(); 
    void onEditRecord(); 
    
    void updateOverlayStatus(const QString& name, bool active);
    void drawScatterPattern(); 
    void startRecordingSession(); 

    void onAddMacroFromFile();
    void onAddStepToMacro();
    void onSaveMacroToFile();
    void toggleSettings();
    void startMacro(int index);
    void stopMacro(int index);
    void savePreferences();
    void loadPreferences();
    void applyTheme(const QString& name);
    void loadParamsIntoEditor(const MacrosParams& p);
    void retranslateUi();

private:
    QStackedWidget* modeStack;
    QWidget* classicModePage;
    QWidget* recordModePage;

    InteractivePlot* scatterPlotLabel;
    QPushButton* btnToRecord;
    QPushButton* btnToClassic;
    QPushButton* btnRecordHotkey;
    QPushButton* btnSaveRecord;
    QPushButton* btnEditRecord;
    QSlider* sensitivitySlider = nullptr;
    QLabel* sensitivityValueLabel = nullptr;
    QVBoxLayout* recordLayout = nullptr;

    QCheckBox* showOverlayCheckBox;
    OverlayWidget* overlay;
    QLabel* bgLabel;
    QPixmap blurredBg;
    QWidget* mainContent;
    QVBoxLayout* mainLayout;
    QWidget* librarySectionWidget;
    QVBoxLayout* libraryLayout;
    QLabel* statusLabel;
    QWidget* settingsPanel;
    QScrollArea* scrollArea;
    QPropertyAnimation* settingsAnim = nullptr;
    QProgressBar* macroProgress;
    QVector<QList<RecordPoint>> historyStack; 
    QGroupBox* constructBox;
    QLabel* libraryLabel;
    QPushButton* btnAddStep;
    QPushButton* btnSave;
    QPushButton* btnImport;
    QPushButton* btnResetEditor;

    QDoubleSpinBox* doubleSpinDown;
    QDoubleSpinBox* doubleSpinSide;
    QCheckBox* sideDirectionCheckBox;
    QSpinBox* spinShots;
    QSpinBox* spinDelay;

    QCheckBox* requireRmbCheckBox;
    QCheckBox* humanizationCheckBox;
    QComboBox* themeComboBox;
    QComboBox* languageComboBox;

    QVector<MacroItem> macroLibrary;
    QVector<Stage> currentConstruction;
    QList<RecordPoint> tempPattern;
    
    double recordingSensitivity = 1.0;
    bool isFirstRecordTick = true;
    int screenCenterX; 
    int screenCenterY; 
    int waitingBindIndex = -1;
    int selectedPointIndex = -1;
    int recordHotkey = VK_F5; 
    std::atomic<bool> isRecording{false};
    std::atomic<bool> isWaitingForLMB{false};
    bool isWaitingForRecordKey = false;

    std::map<int, std::atomic<bool>> macroActive;
    std::map<int, std::thread> macroThreads;
    QMap<int, QHotkey*> hotkeys;

    std::atomic<bool> requireRmbHold{true};
    std::atomic<bool> humanizationEnabled{false};

    void setupClassicModeUi();
    void setupRecordModeUi();
    void startGlobalMonitor();

    void updateLibraryUI();
    void updateHotkeys();
    void saveLibraryToIni();
    void loadLibraryFromIni();
    void showStatusMessage(const QString& message, const QColor& color);
    MacrosParams loadParamsFromLuaFile(const QString& filePath);
    QPointF pixelToPattern(const QPoint& pos);
    void loadMacroForEditing(const QString& filePath);
    void saveEditedMacro();
    void saveToHistory(); 
    void undoLastAction();               
    
    
};

#endif // MAINWINDOW_H