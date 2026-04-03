#include "mainwindow.h"
#include <QApplication>
#include <QScreen>
#include <QFileInfo>
#include <QTextStream>
#include <QRegularExpression>
#include <QTimer>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QSettings>
#include <QCoreApplication>
#include <QPropertyAnimation>
#include <QFontDatabase>
#include <QPainter> // Added for drawing the pattern
#include <QPen>     // Added for drawing the pattern
#include <windows.h>
#include <random>
#include <QScreen>
#include <QGuiApplication>
#include <QPainterPath>
#include <QMouseEvent>
#include <QUrl>
#include <QDebug>
#include <QByteArray>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle("Sigma Hub");
    QCoreApplication::setOrganizationName("SigmaDev");
    QCoreApplication::setApplicationName("SigmaHub");
    setMinimumSize(450, 650);
    setAttribute(Qt::WA_TranslucentBackground);

    QRect rec = QGuiApplication::primaryScreen()->geometry();
    screenCenterX = rec.center().x();
    screenCenterY = rec.center().y();

    QString neonBlue = "#0077ff"; 
    
    int fontId = QFontDatabase::addApplicationFont(":/assets/fonts/Inter_18pt-Italic.ttf");
    if (fontId != -1) {
        QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
        QFont interFont(family);
        qApp->setFont(interFont);
    }

    bgLabel = new QLabel(this);
    bgLabel->setScaledContents(true);
    bgLabel->lower();
    QString blurPath = QCoreApplication::applicationDirPath() + "/assets/backgrounds/bg_blue.png";
    blurredBg = QPixmap(blurPath);

    mainContent = new QWidget(this);
    mainLayout = new QVBoxLayout(mainContent);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    mainLayout->setSpacing(12);

    QHBoxLayout* header = new QHBoxLayout();
    QPushButton* settingsBtn = new QPushButton("⚙");
    settingsBtn->setFixedSize(35, 35);
    settingsBtn->setStyleSheet(QString("background: rgba(255,255,255,20); color: %1; border-radius: 8px; font-size: 18px;").arg(neonBlue));
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::toggleSettings);
    header->addWidget(settingsBtn);
    header->addStretch();
    mainLayout->addLayout(header);

    macroProgress = new QProgressBar(this);
    macroProgress->setFixedHeight(4);
    macroProgress->setTextVisible(false);
    macroProgress->setRange(0, 100);
    macroProgress->setValue(0);
    macroProgress->setStyleSheet(
        "QProgressBar { background: rgba(255,255,255,10); border: none; border-radius: 2px; }"
        "QProgressBar::chunk { background: #00FF41; border-radius: 2px; }"
    );
    mainLayout->insertWidget(1, macroProgress);

    // СЛАЙД-ПАНЕЛЬ: Стек модов
    modeStack = new QStackedWidget(this);
    classicModePage = new QWidget();
    recordModePage = new QWidget();

    setupClassicModeUi();
    setupRecordModeUi();

    modeStack->addWidget(classicModePage);
    modeStack->addWidget(recordModePage);
    mainLayout->addWidget(modeStack);

    libraryLabel = new QLabel("LIBRARY:");
    libraryLabel->setStyleSheet(QString("color: %1; font-weight: bold; font-size: 12px; margin-top: 5px;").arg(neonBlue));
    mainLayout->addWidget(libraryLabel);

    scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    librarySectionWidget = new QWidget();
    libraryLayout = new QVBoxLayout(librarySectionWidget);
    libraryLayout->setAlignment(Qt::AlignTop);
    scrollArea->setWidget(librarySectionWidget);
    scrollArea->setStyleSheet("QScrollArea { border: none; background: transparent; } QScrollBar:vertical { width: 4px; background: transparent; } QScrollBar::handle:vertical { background: rgba(255,255,255,50); border-radius: 2px; }");
    mainLayout->addWidget(scrollArea, 1);

    statusLabel = new QLabel("Ready");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("color: rgba(255, 255, 255, 100); font-size: 11px; margin-top: 10px;");
    mainLayout->addWidget(statusLabel);

    overlay = new OverlayWidget();
    QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
    int x = screenGeometry.width() - 250;
    int y = 50;
    overlay->move(x, y);
    overlay->hide();

    settingsPanel = new QWidget(this);
    settingsPanel->setStyleSheet("background: rgba(15, 15, 20, 240); border-left: 1px solid rgba(255, 255, 255, 20);");
    settingsPanel->setFixedWidth(250);
    settingsPanel->move(this->width(), 0);
    
    QVBoxLayout* sLayout = new QVBoxLayout(settingsPanel);
    sLayout->setContentsMargins(20, 40, 20, 20);
    sLayout->setSpacing(15);
    QLabel* setTitle = new QLabel("SETTINGS");
    setTitle->setStyleSheet("color: white; font-weight: bold; font-size: 16px;");
    sLayout->addWidget(setTitle);

    showOverlayCheckBox = new QCheckBox("Show Overlay");
    showOverlayCheckBox->setChecked(true);
    showOverlayCheckBox->setStyleSheet("color: white;");
    connect(showOverlayCheckBox, &QCheckBox::stateChanged, this, [this](int state){
        if (state == Qt::Checked) overlay->show(); else overlay->hide();
        savePreferences();
    });
    sLayout->addWidget(showOverlayCheckBox);

    requireRmbCheckBox = new QCheckBox("Require RMB");
    requireRmbCheckBox->setChecked(true);
    requireRmbCheckBox->setStyleSheet("color: white;");
    connect(requireRmbCheckBox, &QCheckBox::stateChanged, this, [this](int state){ requireRmbHold.store(state == Qt::Checked); savePreferences(); });
    sLayout->addWidget(requireRmbCheckBox);

    humanizationCheckBox = new QCheckBox("Randomize (Humanize)");
    humanizationCheckBox->setStyleSheet("color: white;");
    connect(humanizationCheckBox, &QCheckBox::stateChanged, this, [this](int state){ humanizationEnabled.store(state == Qt::Checked); savePreferences(); });
    sLayout->addWidget(humanizationCheckBox);

    themeComboBox = new QComboBox();
    themeComboBox->addItems({"Classic", "Neo", "AMOLED Onyx"});
    connect(themeComboBox, &QComboBox::currentTextChanged, this, [this](const QString& text){ applyTheme(text); savePreferences(); });
    sLayout->addWidget(new QLabel("Theme:"));
    sLayout->addWidget(themeComboBox);

    languageComboBox = new QComboBox();
    languageComboBox->addItems({"English", "Русский"});
    connect(languageComboBox, &QComboBox::currentTextChanged, this, [this](){ retranslateUi(); savePreferences(); });
    sLayout->addWidget(new QLabel("Language:"));
    sLayout->addWidget(languageComboBox);

    sLayout->addStretch();
    QPushButton* closeSetBtn = new QPushButton("CLOSE");
    closeSetBtn->setStyleSheet("background: rgba(255,255,255,10); color: white; padding: 10px; border-radius: 6px;");
    connect(closeSetBtn, &QPushButton::clicked, this, &MainWindow::toggleSettings);
    sLayout->addWidget(closeSetBtn);

    settingsAnim = new QPropertyAnimation(settingsPanel, "pos", this);
    settingsAnim->setDuration(300);
    settingsAnim->setEasingCurve(QEasingCurve::OutCubic);

    loadLibraryFromIni();
    loadPreferences();
    startGlobalMonitor(); 

    if (showOverlayCheckBox->isChecked()) overlay->show();
    settingsPanel->raise();

    QTimer::singleShot(100, [this](){ 
    updateOverlayStatus("READY", false); 
    });
}

MainWindow::~MainWindow() {
    for (auto& pair : macroActive) pair.second = false;
    for (auto& pair : macroThreads) if (pair.second.joinable()) pair.second.join();
    if (overlay) { overlay->close(); delete overlay; }
}

void MainWindow::setupClassicModeUi() {
    QVBoxLayout* layout = new QVBoxLayout(classicModePage);
    layout->setContentsMargins(0,0,0,0);

    constructBox = new QGroupBox("STEP EDITOR");
    constructBox->setStyleSheet("QGroupBox { border: 1px solid rgba(0, 119, 255, 50); border-radius: 8px; margin-top: 15px; color: white; font-weight: bold; } QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 5px; }");
    QVBoxLayout* cLayout = new QVBoxLayout(constructBox);
    cLayout->setSpacing(10);
    cLayout->setContentsMargins(15, 20, 15, 15);

    QHBoxLayout* coordLayout = new QHBoxLayout();
    doubleSpinDown = new QDoubleSpinBox(); doubleSpinDown->setPrefix("Y-AXIS: "); doubleSpinDown->setRange(-100, 100);
    doubleSpinSide = new QDoubleSpinBox(); doubleSpinSide->setPrefix("X-AXIS: "); doubleSpinSide->setRange(0, 100);
    sideDirectionCheckBox = new QCheckBox("Right"); sideDirectionCheckBox->setChecked(true);
    coordLayout->addWidget(doubleSpinDown); coordLayout->addWidget(doubleSpinSide); coordLayout->addWidget(sideDirectionCheckBox);

    QHBoxLayout* timeLayout = new QHBoxLayout();
    spinShots = new QSpinBox(); spinShots->setPrefix("SHOTS: "); spinShots->setRange(1, 1000);
    spinDelay = new QSpinBox(); spinDelay->setPrefix("DELAY: "); spinDelay->setRange(1, 5000); spinDelay->setSuffix(" ms");
    timeLayout->addWidget(spinShots); timeLayout->addWidget(spinDelay);

    btnAddStep = new QPushButton("ADD STEP");
    btnSave = new QPushButton("SAVE");
    btnResetEditor = new QPushButton("CLEAR");

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addWidget(btnAddStep); btnLayout->addWidget(btnResetEditor); btnLayout->addWidget(btnSave);

    btnImport = new QPushButton("IMPORT MACRO");

    btnToRecord = new QPushButton("RECORD MODE ➔");
    btnToRecord->setStyleSheet("QPushButton { background: rgba(0,255,65,20); color: #00FF41; border: 1px solid #00FF41; padding: 8px; border-radius: 6px; font-weight: bold; }");
    connect(btnToRecord, &QPushButton::clicked, this, &MainWindow::switchMode);

    cLayout->addLayout(coordLayout);
    cLayout->addLayout(timeLayout);
    cLayout->addLayout(btnLayout);
    cLayout->addWidget(btnImport);

    layout->addWidget(constructBox);
    layout->addWidget(btnToRecord);

    QString style = "QDoubleSpinBox, QSpinBox { background: rgba(0,0,0,50); color: white; border: 1px solid rgba(255,255,255,20); border-radius: 4px; padding: 5px; }";
    doubleSpinDown->setStyleSheet(style); doubleSpinSide->setStyleSheet(style);
    spinShots->setStyleSheet(style); spinDelay->setStyleSheet(style);
    sideDirectionCheckBox->setStyleSheet("color: white;");

    QString btnStyle = "QPushButton { background: rgba(255,255,255,10); color: white; border: none; padding: 8px; border-radius: 6px; } QPushButton:hover { background: rgba(255,255,255,20); }";
    btnAddStep->setStyleSheet(btnStyle); btnSave->setStyleSheet(btnStyle); btnResetEditor->setStyleSheet(btnStyle); btnImport->setStyleSheet(btnStyle);

    connect(btnAddStep, &QPushButton::clicked, this, &MainWindow::onAddStepToMacro);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSaveMacroToFile);
    connect(btnImport, &QPushButton::clicked, this, &MainWindow::onAddMacroFromFile);
    connect(btnResetEditor, &QPushButton::clicked, this, [this](){ currentConstruction.clear(); showStatusMessage("Editor Cleared", Qt::white); });
}

void MainWindow::setupRecordModeUi() {
    // 1. Используем переменную класса recordLayout вместо локального layout
    recordLayout = new QVBoxLayout(recordModePage);
    recordLayout->setContentsMargins(0,0,0,0);

    QGroupBox* recBox = new QGroupBox("RECORD MODE");
    recBox->setStyleSheet("QGroupBox { border: 1px solid rgba(0, 255, 65, 50); border-radius: 8px; margin-top: 15px; color: #00FF41; font-weight: bold; } QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 5px; }");
    QVBoxLayout* rLayout = new QVBoxLayout(recBox);
    rLayout->setSpacing(10);
    rLayout->setContentsMargins(15, 20, 15, 15);

    btnRecordHotkey = new QPushButton("REC KEY: F5");
    btnRecordHotkey->setStyleSheet("QPushButton { background: rgba(0,0,0,50); color: white; border: 1px solid rgba(255,255,255,20); padding: 8px; border-radius: 6px; }");
    connect(btnRecordHotkey, &QPushButton::clicked, this, [this]() {
        isWaitingForRecordKey = true;
        btnRecordHotkey->setText("PRESS ANY KEY...");
        grabKeyboard();
    });

    scatterPlotLabel = new InteractivePlot(this);
    scatterPlotLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    scatterPlotLabel->setMinimumHeight(300);
    scatterPlotLabel->setStyleSheet("background: rgba(0,0,0,80); border: 1px dashed rgba(0,255,65,50); border-radius: 6px;");
    scatterPlotLabel->setAlignment(Qt::AlignCenter);
    scatterPlotLabel->setText("WAITING FOR PATTERN...");

    QHBoxLayout* actionsLayout = new QHBoxLayout();
    btnEditRecord = new QPushButton("EDIT");
    btnSaveRecord = new QPushButton("SAVE TO FILE");
    QString actStyle = "QPushButton { background: rgba(0,255,65,20); color: white; border: 1px solid rgba(0,255,65,50); padding: 8px; border-radius: 6px; } QPushButton:hover { background: rgba(0,255,65,40); }";
    btnEditRecord->setStyleSheet(actStyle); btnSaveRecord->setStyleSheet(actStyle);

    connect(qobject_cast<InteractivePlot*>(scatterPlotLabel), &InteractivePlot::patternChanged, this, &MainWindow::drawScatterPattern);
    connect(scatterPlotLabel, &InteractivePlot::aboutToModify, this, &MainWindow::saveToHistory);
    connect(btnEditRecord, &QPushButton::clicked, this, &MainWindow::onEditRecord);
    connect(btnSaveRecord, &QPushButton::clicked, this, &MainWindow::onSaveRecord);
    
    actionsLayout->addWidget(btnEditRecord);
    actionsLayout->addWidget(btnSaveRecord);

    rLayout->addWidget(btnRecordHotkey);
    rLayout->addWidget(scatterPlotLabel, 1);
    rLayout->addLayout(actionsLayout);

    // --- БЛОК REC SENS ---
    QWidget* sensContainer = new QWidget(this);
    QHBoxLayout* sensLayout = new QHBoxLayout(sensContainer);

    QLabel* sensLabel = new QLabel("REC SENS:", this);
    sensLabel->setStyleSheet("color: white; font-weight: bold;");

    // Инициализируем переменные КЛАССА (без QSlider* перед именем)
    sensitivitySlider = new QSlider(Qt::Horizontal, this);
    sensitivitySlider->setRange(1, 200); 
    sensitivitySlider->setValue(100);    
    sensitivitySlider->setStyleSheet("QSlider::handle:horizontal { background: #0077ff; }");

    sensitivityValueLabel = new QLabel("1.00", this);
    sensitivityValueLabel->setStyleSheet("color: #0077ff; min-width: 40px;");

    sensLayout->addWidget(sensLabel);
    sensLayout->addWidget(sensitivitySlider);
    sensLayout->addWidget(sensitivityValueLabel);

    connect(sensitivitySlider, &QSlider::valueChanged, this, [this](int value) {
        recordingSensitivity = value / 100.0;
        sensitivityValueLabel->setText(QString::number(recordingSensitivity, 'f', 2));
    });

    rLayout->addWidget(sensContainer); // Добавляем в rLayout, чтобы было внутри рамки RECORD MODE
    // ----------------------

    btnToClassic = new QPushButton("← CLASSIC MODE");
    btnToClassic->setStyleSheet("QPushButton { background: rgba(0,119,255,20); color: #0077ff; border: 1px solid #0077ff; padding: 8px; border-radius: 6px; font-weight: bold; }");
    connect(btnToClassic, &QPushButton::clicked, this, &MainWindow::switchMode);

    recordLayout->addWidget(recBox);
    recordLayout->addWidget(btnToClassic);
}

void MainWindow::loadMacroForEditing(const QString& filePath) {
    tempPattern.clear();

    // ВАРИАНТ 1: Если это Lua макрос из твоего старого редактора
    if (filePath.endsWith(".lua", Qt::CaseInsensitive)) {
        MacrosParams params = loadParamsFromLuaFile(filePath);
        for (const auto& stage : params.stages) {
            // Превращаем каждый "выстрел" стадии в точку на графике
            for (int i = 0; i < stage.shotsCount; ++i) {
                RecordPoint pt;
                pt.dx = qRound(stage.sideForce);
                pt.dy = qRound(stage.downForce);
                pt.dt = stage.delay;
                tempPattern.append(pt);
            }
        }
    } 
    // ВАРИАНТ 2: Если это текстовый файл (ini, txt, csv)
    else {
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            
            // Регулярное выражение: ищет только целые числа (с минусом или без)
            QRegularExpression re("[-+]?\\d+"); 
            
            while (!in.atEnd()) {
                QString line = in.readLine().trimmed();
                if (line.isEmpty() || line.startsWith("[") || line.startsWith("--")) continue;

                QRegularExpressionMatchIterator i = re.globalMatch(line);
                QList<int> numbers;
                
                // Вытаскиваем все числа из строки в список
                while (i.hasNext()) {
                    numbers.append(i.next().captured(0).toInt());
                }

                // Если нашли хотя бы 2 числа (X и Y)
                if (numbers.size() >= 2) {
                    RecordPoint pt;
                    pt.dx = numbers[0];
                    pt.dy = numbers[1];
                    pt.dt = (numbers.size() > 2) ? numbers[2] : 10; // dt (задержка) по умолчанию 10
                    tempPattern.append(pt);
                }
            }
            file.close();
        }
    }

    // Переключаемся в режим редактора
    if (modeStack->currentIndex() != 1) {
        switchMode(); 
    }

    // Сбрасываем зум и передаем новые точки
    auto* plot = qobject_cast<InteractivePlot*>(scatterPlotLabel);
    if (plot) {
        plot->isAutoScaled = false;
        plot->patternPtr = &tempPattern;
    }
    
    drawScatterPattern();
    showStatusMessage(tr("Macro loaded for editing"), QColor("#00FF41"));
}

void MainWindow::onSaveRecord() {
    if (tempPattern.isEmpty()) {
        showStatusMessage("Record pattern is empty!", Qt::red);
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "Save Recorded Macro", "", "Lua Files (*.lua)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "return {\n";
        for (const auto& pt : tempPattern) {
            out << QString("    { down = %1, side = %2, delay = %3, shots = 1 },\n")
                   .arg(pt.dy).arg(pt.dx).arg(qMax(1, pt.dt));
        }
        out << "}\n";
        file.close();
        
        MacroItem newItem{fileName, ""};
       // macroLibrary.append(newItem);
        //updateLibraryUI();
        //saveLibraryToIni();
       // showStatusMessage("Record saved to library!", QColor(0,255,65));
    }
}

void MainWindow::switchMode() {
    int currentIndex = modeStack->currentIndex();
    int nextIndex = (currentIndex == 0) ? 1 : 0;
    
    // Определяем, входим ли мы в режим записи (1) или возвращаемся в классику (0)
    bool isEnteringRecord = (nextIndex == 1);

    // Управляем видимостью элементов интерфейса
    if (isEnteringRecord) {
        libraryLabel->hide();
        scrollArea->hide();
        statusLabel->hide();
    } else {
        libraryLabel->show();
        scrollArea->show();
        statusLabel->show();
    }

    // --- Дальше идет твоя стандартная анимация свайпа ---
    QWidget *currentWidget = modeStack->widget(currentIndex);
    QWidget *nextWidget = modeStack->widget(nextIndex);

    int width = this->width();
    int offset = (currentIndex == 0) ? -width : width;

    nextWidget->setGeometry(offset, 0, currentWidget->width(), currentWidget->height());
    nextWidget->show();
    nextWidget->raise();

    QPropertyAnimation *animOut = new QPropertyAnimation(currentWidget, "pos");
    animOut->setDuration(350);
    animOut->setEasingCurve(QEasingCurve::InOutQuad);
    animOut->setEndValue(QPoint(-offset, 0));

    QPropertyAnimation *animIn = new QPropertyAnimation(nextWidget, "pos");
    animIn->setDuration(350);
    animIn->setEasingCurve(QEasingCurve::InOutQuad);
    animIn->setEndValue(QPoint(0, 0));

    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    group->addAnimation(animOut);
    group->addAnimation(animIn);
    connect(group, &QParallelAnimationGroup::finished, [this, nextIndex]() {
        modeStack->setCurrentIndex(nextIndex);
        drawScatterPattern(); // Перерисовываем с новым размером
    });
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::startGlobalMonitor() {
    std::thread([this]() {
        while (true) {
            if (modeStack && modeStack->currentIndex() == 1 && !isRecording && !isWaitingForLMB && !isWaitingForRecordKey) {
                if (GetAsyncKeyState(recordHotkey) & 0x8000) {
                    QMetaObject::invokeMethod(this, "startRecordingSession", Qt::QueuedConnection);
                    std::this_thread::sleep_for(std::chrono::milliseconds(500)); 
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }).detach();
}

void MainWindow::startRecordingSession() {
    if (isRecording || isWaitingForLMB) return;

    // Сброс состояния перед началом
    isWaitingForLMB = true;
    isFirstRecordTick = true; 
    tempPattern.clear();
    
    // Обновляем график (очистка)
    QMetaObject::invokeMethod(this, "drawScatterPattern", Qt::QueuedConnection);

    QString hint = requireRmbHold.load() ? "LMB + RMB" : "LMB";
    updateOverlayStatus("RECORD: PRESS " + hint, true);

    // Запуск потока мониторинга и записи
    std::thread([this]() {
        // 1. Ожидание активации (нажатия нужных кнопок)
        while (isWaitingForLMB) {
            // Если пользователь переключил вкладку — отменяем
            if (modeStack->currentIndex() != 1) { 
                isWaitingForLMB = false;
                QMetaObject::invokeMethod(this, [this]{ updateOverlayStatus("READY", false); }, Qt::QueuedConnection);
                return;
            }

            bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000);
            bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000);
            bool ready = requireRmbHold.load() ? (lmb && rmb) : lmb;

            if (ready) {
                isWaitingForLMB = false;
                isRecording = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        // Переходим в режим записи
        QMetaObject::invokeMethod(this, [this]{ updateOverlayStatus("● RECORDING...", true); }, Qt::QueuedConnection);
        
        auto startTime = std::chrono::steady_clock::now();

        // 2. Цикл активной записи перемещений
        while (isRecording) {
            // Условие остановки: отпустили ЛКМ или вышли из режима
            if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000) || modeStack->currentIndex() != 1) {
                isRecording = false;
                break;
            }

            POINT curPos;
            if (GetCursorPos(&curPos)) {
                if (isFirstRecordTick) {
                    // Игнорируем положение мыши в момент клика, просто центрируем
                    SetCursorPos(screenCenterX, screenCenterY);
                    isFirstRecordTick = false;
                } else {
                    // Считаем смещение относительно центра
                    int dx = curPos.x - screenCenterX;
                    int dy = curPos.y - screenCenterY;

                    if (dx != 0 || dy != 0) {
                        auto now = std::chrono::steady_clock::now();
                        int dt = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();
                        
                        // ПРИМЕНЯЕМ ЧУВСТВИТЕЛЬНОСТЬ (Recording Sensitivity)
                        int finalDx = static_cast<int>(dx * recordingSensitivity);
                        int finalDy = static_cast<int>(dy * recordingSensitivity);

                        // Записываем только если после масштабирования остались данные
                        if (finalDx != 0 || finalDy != 0) {
                            tempPattern.append({finalDx, finalDy, dt});
                            
                            // Возвращаем мышь в центр для следующего замера
                            SetCursorPos(screenCenterX, screenCenterY);
                            
                            startTime = now;
                            // Обновляем визуальный график
                            QMetaObject::invokeMethod(this, "drawScatterPattern", Qt::QueuedConnection);
                        }
                    }
                }
            }
            // Частота опроса ~500Hz (оптимально для макросов)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }

        // Финализация
        QMetaObject::invokeMethod(this, [this]{ 
            updateOverlayStatus("READY", false); 
        }, Qt::QueuedConnection);

    }).detach();
}

void MainWindow::drawScatterPattern() {
    auto* plot = qobject_cast<InteractivePlot*>(scatterPlotLabel);
    if (!plot) return;

    plot->patternPtr = &tempPattern;

    // Авто-центрирование только один раз при записи нового макроса
    if (!tempPattern.isEmpty() && !plot->isAutoScaled) {
        double minX = 0, maxX = 0, minY = 0, maxY = 0, cx = 0, cy = 0;
        for (const auto& pt : tempPattern) {
            cx += pt.dx; cy += pt.dy;
            minX = qMin(minX, cx); maxX = qMax(maxX, cx);
            minY = qMin(minY, cy); maxY = qMax(maxY, cy);
        }
        double pW = maxX - minX, pH = maxY - minY;
        plot->scale = qMin((plot->width()-80.0)/(pW?pW:1), (plot->height()-80.0)/(pH?pH:1));
        if (plot->scale > 3.0) plot->scale = 3.0;
        plot->offsetX = (plot->width() - pW * plot->scale) / 2.0 - minX * plot->scale;
        plot->offsetY = (plot->height() - pH * plot->scale) / 2.0 - minY * plot->scale;
        plot->isAutoScaled = true;
    }

    plot->update();
}
void MainWindow::onEditRecord() {
    if (tempPattern.isEmpty()) {
        showStatusMessage("Record pattern is empty!", Qt::red);
        return;
    }
    
    double totalDx = 0, totalDy = 0;
    int totalDt = 0;
    for (const auto& pt : tempPattern) {
        totalDx += pt.dx; totalDy += pt.dy; totalDt += pt.dt;
    }
    
    int shots = qMax(1, static_cast<int>(tempPattern.size() / 5)); 
    int avgDelay = totalDt / qMax(1, shots);
    
    doubleSpinDown->setValue(totalDy / shots);
    doubleSpinSide->setValue(std::abs(totalDx) / shots);
    sideDirectionCheckBox->setChecked(totalDx >= 0);
    spinShots->setValue(shots);
    spinDelay->setValue(avgDelay);
    
    switchMode(); 
    showStatusMessage("Pattern loaded to editor!", QColor(0,255,65));
}

void MainWindow::toggleSettings() {
    int openedX = this->width() - settingsPanel->width();
    int closedX = this->width();
    settingsAnim->stop();
    settingsAnim->setStartValue(settingsPanel->pos());
    if (settingsPanel->x() < closedX) {
        settingsAnim->setEndValue(QPoint(closedX, 0));
    } else {
        settingsAnim->setEndValue(QPoint(openedX, 0));
    }
    settingsAnim->start();
    
}

void MainWindow::onAddStepToMacro() {
    Stage s;
    s.downForce = doubleSpinDown->value();
    double multiplier = sideDirectionCheckBox->isChecked() ? 1.0 : -1.0;
    s.sideForce = doubleSpinSide->value() * multiplier;
    s.delay = spinDelay->value();
    s.shotsCount = spinShots->value();
    currentConstruction.append(s);
    showStatusMessage(QString("Step Added. Total: %1").arg(currentConstruction.size()), QColor("#0077ff"));
}

void MainWindow::onSaveMacroToFile() {
    if (currentConstruction.isEmpty()) return;
    QString path = QFileDialog::getSaveFileName(this, "Save", "", "Lua (*.lua)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&f);
        out << "return {\n";
        for (const auto& s : currentConstruction) {
            out << QString("  { down = %1, side = %2, delay = %3, shots = %4 },\n")
                   .arg(s.downForce).arg(s.sideForce).arg(s.delay).arg(s.shotsCount);
        }
        out << "}\n";
        f.close();
        bool exists = false;
        for(auto& m : macroLibrary) if(m.path == path) exists = true;
        if(!exists) macroLibrary.append({path, ""});
        saveLibraryToIni(); 
        updateLibraryUI();
        showStatusMessage("Saved Successfully", QColor("#00ff77"));
    }
}

void MainWindow::loadParamsIntoEditor(const MacrosParams& p) {
    currentConstruction.clear(); 
    currentConstruction = p.stages;
    if (!currentConstruction.isEmpty()) {
        const Stage& s = currentConstruction.first();
        doubleSpinDown->setValue(s.downForce);
        if (s.sideForce >= 0) {
            doubleSpinSide->setValue(s.sideForce);
            sideDirectionCheckBox->setChecked(true);
        } else {
            doubleSpinSide->setValue(qAbs(s.sideForce));
            sideDirectionCheckBox->setChecked(false);
        }
        spinShots->setValue(s.shotsCount);
        spinDelay->setValue(s.delay);
    }
    showStatusMessage(QString("Loaded %1 steps").arg(currentConstruction.size()), QColor("#00ff77"));
}

void MainWindow::startMacro(int macroIndex) {
    for (auto const& [idx, active] : macroActive) if (idx != macroIndex && active) stopMacro(idx);
    if (macroActive[macroIndex]) return;
    MacrosParams p = loadParamsFromLuaFile(macroLibrary[macroIndex].path);
    if (p.stages.isEmpty()) return;
    QString macroName = QFileInfo(macroLibrary[macroIndex].path).baseName();
    updateOverlayStatus(macroName, true);
    loadParamsIntoEditor(p);
    macroActive[macroIndex] = true;
    macroThreads[macroIndex] = std::thread([this, macroIndex, p]() {
        std::default_random_engine gen(std::chrono::system_clock::now().time_since_epoch().count());
        double remainderX = 0.0; double remainderY = 0.0;
        while (macroActive[macroIndex]) {
            bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000);
            bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000);
            bool run = requireRmbHold.load() ? (lmb && rmb) : lmb;
            if (run) {
                for (const auto& stage : p.stages) {
                    for (int i = 0; i < stage.shotsCount; ++i) {
                        const int stepMs = 8;
                        int elapsed = 0;
                        while (elapsed < stage.delay) {
                            if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000) || !macroActive[macroIndex]) {
                                goto end_macro_loop;
                            }
                            double frame = (double)stepMs / stage.delay;
                            double curX = stage.sideForce * frame;
                            double curY = stage.downForce * frame;
                            if (humanizationEnabled.load()) {
                                std::uniform_real_distribution<double> d(-0.06, 0.06);
                                curX += d(gen); curY += d(gen);
                            }
                            remainderX += curX; remainderY += curY;
                            int mX = (int)remainderX; int mY = (int)remainderY;
                            if (mX != 0 || mY != 0) {
                                INPUT in = {0}; in.type = INPUT_MOUSE; in.mi.dwFlags = MOUSEEVENTF_MOVE;
                                in.mi.dx = mX; in.mi.dy = mY;
                                SendInput(1, &in, sizeof(INPUT));
                                remainderX -= mX; remainderY -= mY;
                            }
                            std::this_thread::sleep_for(std::chrono::milliseconds(stepMs));
                            elapsed += stepMs;
                        }
                    }
                }
            }
            end_macro_loop:
            remainderX = 0; remainderY = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    });
    showStatusMessage("Running", QColor("#0077ff"));
}


void MainWindow::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    bgLabel->setGeometry(0, 0, width(), height());
    mainContent->setGeometry(0, 0, width(), height());
    if (settingsAnim->state() == QAbstractAnimation::Stopped) {
        if (settingsPanel->x() >= this->width() - 50) {
            settingsPanel->move(this->width(), 0);
        } else {
            settingsPanel->move(this->width() - settingsPanel->width(), 0);
        }
    }
    settingsPanel->setFixedHeight(this->height());
    if (!blurredBg.isNull()) bgLabel->setPixmap(blurredBg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
}

void MainWindow::stopMacro(int macroIndex) {
    macroActive[macroIndex] = false;
    if (macroThreads.count(macroIndex) && macroThreads[macroIndex].joinable()) {
        macroThreads[macroIndex].join();
        macroThreads.erase(macroIndex);
    }
    updateOverlayStatus("", false);
    showStatusMessage("Stopped", Qt::red);
}

MacrosParams MainWindow::loadParamsFromLuaFile(const QString& filePath) {
    MacrosParams p;
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString content = file.readAll();
        QRegularExpression re("down\\s*=\\s*([\\d.-]+),\\s*side\\s*=\\s*([\\d.-]+),\\s*delay\\s*=\\s*(\\d+),\\s*shots\\s*=\\s*(\\d+)");
        QRegularExpressionMatchIterator it = re.globalMatch(content);
        while (it.hasNext()) {
            QRegularExpressionMatch m = it.next();
            Stage s;
            s.downForce = m.captured(1).toDouble();
            s.sideForce = m.captured(2).toDouble();
            s.delay = m.captured(3).toInt();
            s.shotsCount = m.captured(4).toInt();
            p.stages.append(s);
        }
    }
    return p;
}

void MainWindow::updateLibraryUI() {
    QLayoutItem* it;
    while ((it = libraryLayout->takeAt(0))) { 
        if(it->widget()) it->widget()->deleteLater(); 
        delete it; 
    }

    for (int i = 0; i < macroLibrary.size(); ++i) {
        QWidget* w = new QWidget(); 
        QHBoxLayout* l = new QHBoxLayout(w);
        l->setContentsMargins(5, 2, 5, 2);

        QLabel* name = new QLabel(QFileInfo(macroLibrary[i].path).baseName());
        name->setStyleSheet("color: #ccc; font-weight: bold;");
        l->addWidget(name, 1);

        QPushButton* b = new QPushButton(macroLibrary[i].bind.isEmpty() ? "BIND" : macroLibrary[i].bind);
        b->setFixedWidth(70);
        b->setStyleSheet("background: rgba(255,255,255,5); border: 1px solid #444; color: #888;");
        connect(b, &QPushButton::clicked, this, [this, i](){ waitingBindIndex = i; grabKeyboard(); });
        l->addWidget(b);

        // --- ИСПРАВЛЕННАЯ КНОПКА EDIT ---
        QPushButton* btnEdit = new QPushButton("✎", w);
        btnEdit->setFixedSize(25, 25);
        btnEdit->setStyleSheet("QPushButton { background: transparent; color: #00ff41; border: 1px solid #00ff41; border-radius: 4px; }"
                               "QPushButton:hover { background: rgba(0,255,65,40); }");
        // Передаем this и индекс i в лямбду, чтобы правильно получить путь
        connect(btnEdit, &QPushButton::clicked, this, [this, i]() {
            loadMacroForEditing(macroLibrary[i].path);
        });
        l->addWidget(btnEdit);
        // --------------------------------

        QPushButton* d = new QPushButton("✕");
        d->setFixedSize(25, 25);
        d->setStyleSheet("color: #555; background: transparent; border: 1px solid #444; border-radius: 4px;");
        connect(d, &QPushButton::clicked, this, [this, i](){ 
            stopMacro(i); 
            macroLibrary.removeAt(i); 
            saveLibraryToIni(); 
            updateLibraryUI(); 

            updateOverlayStatus("", true);
        });
        l->addWidget(d);

        libraryLayout->addWidget(w);
    }
    updateHotkeys();
}

void MainWindow::saveEditedMacro() {
    if (tempPattern.isEmpty()) return;

    QString savePath = QFileDialog::getSaveFileName(this, tr("Save Macro"), "", "Macro Files (*.txt *.ini)");
    if (savePath.isEmpty()) return;

    QFile file(savePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        for (const auto& pt : tempPattern) {
            // Сохраняем в том же формате, который умеем читать
            out << pt.dx << "," << pt.dy << "," << pt.dt << "\n";
        }
        file.close();
        showStatusMessage(tr("Saved successfully"), QColor("#00FF41"));
    }
}

void MainWindow::keyPressEvent(QKeyEvent* e) {
    // 1. ЛОГИКА БИНДОВ (твоя старая)
    if (waitingBindIndex != -1 || isWaitingForRecordKey) {
        if (e->key() == Qt::Key_Control || e->key() == Qt::Key_Shift || 
            e->key() == Qt::Key_Alt || e->key() == Qt::Key_Meta) return;

        QKeySequence seq(e->modifiers() | e->key());
        QString bindStr = seq.toString();

        if (waitingBindIndex != -1) {
            macroLibrary[waitingBindIndex].bind = bindStr;
            showStatusMessage("BIND SAVED: " + bindStr, QColor(0, 255, 65));
            waitingBindIndex = -1;
        } else if (isWaitingForRecordKey) {
            recordHotkey = e->nativeVirtualKey();
            btnRecordHotkey->setText("REC KEY: " + bindStr);
            isWaitingForRecordKey = false;
        }

        releaseKeyboard();
        setFocus(); 
        updateLibraryUI();
        updateHotkeys();
        saveLibraryToIni();
        return;
    }

    // 2. ЛОГИКА CTRL + Z (ОТМЕНА)
    if (e->modifiers() == Qt::ControlModifier && e->key() == Qt::Key_Z) {
        if (!historyStack.isEmpty()) {
            tempPattern = historyStack.takeLast(); // Берем последнее состояние
            drawScatterPattern(); // Перерисовываем
            showStatusMessage("UNDO SUCCESSFUL", QColor("#00FF41"));
        }
        return;
    }

    // 3. ЛОГИКА ЗУМА (+ / -)
    auto* plot = qobject_cast<InteractivePlot*>(scatterPlotLabel);
    if (plot) {
        if (e->key() == Qt::Key_Plus || e->key() == Qt::Key_Equal) {
            // Зум к центру виджета (или можно к курсору, если нужно)
            plot->applyZoom(1.2, plot->rect().center()); 
            return;
        } 
        else if (e->key() == Qt::Key_Minus) {
            plot->applyZoom(0.8, plot->rect().center());
            return;
        }
    }

    QWidget::keyPressEvent(e);
}
void MainWindow::updateHotkeys() {
    for (auto hk : hotkeys) { hk->setRegistered(false); hk->deleteLater(); }
    hotkeys.clear();
    for (int i = 0; i < macroLibrary.size(); ++i) {
        if (!macroLibrary[i].bind.isEmpty()) {
            QHotkey* hk = new QHotkey(QKeySequence(macroLibrary[i].bind), true, this);
            connect(hk, &QHotkey::activated, this, [this, i]() { if (macroActive[i]) stopMacro(i); else startMacro(i); });
            hotkeys[i] = hk;
        }
    }
}

void MainWindow::onAddMacroFromFile() {
    QString p = QFileDialog::getOpenFileName(this, "Open", "", "*.lua");
    if (!p.isEmpty()) { macroLibrary.append({p, ""}); saveLibraryToIni(); updateLibraryUI(); }
}

void MainWindow::saveLibraryToIni() {
    QSettings s("Project_Sigma", "Library");
    s.beginWriteArray("macros");
    for (int i = 0; i < macroLibrary.size(); ++i) {
        s.setArrayIndex(i); s.setValue("path", macroLibrary[i].path); s.setValue("bind", macroLibrary[i].bind);
    }
    s.endArray();
}

void MainWindow::loadLibraryFromIni() {
    QSettings s("Project_Sigma", "Library");
    int sz = s.beginReadArray("macros");
    for (int i = 0; i < sz; ++i) {
        s.setArrayIndex(i); macroLibrary.append({s.value("path").toString(), s.value("bind").toString()});
    }
    s.endArray(); updateLibraryUI();
}

void MainWindow::savePreferences() {
    QSettings s(QCoreApplication::applicationDirPath() + "/config.ini", QSettings::IniFormat);
    
    s.beginGroup("Settings");
    s.setValue("showOverlay", showOverlayCheckBox->isChecked());
    s.setValue("rmb", requireRmbCheckBox->isChecked());
    s.setValue("hum", humanizationCheckBox->isChecked());
    s.setValue("theme", themeComboBox->currentText());
    s.setValue("lang", languageComboBox->currentText());
    s.endGroup();

    requireRmbHold = requireRmbCheckBox->isChecked();
    humanizationEnabled = humanizationCheckBox->isChecked();
    applyTheme(themeComboBox->currentText());
}

void MainWindow::loadPreferences() {
    QSettings s(QCoreApplication::applicationDirPath() + "/config.ini", QSettings::IniFormat);
    
    s.beginGroup("Settings");
    bool showOverlay = s.value("showOverlay", true).toBool();
    requireRmbHold = s.value("rmb", true).toBool();
    humanizationEnabled = s.value("hum", false).toBool();
    QString theme = s.value("theme", "Classic").toString();
    QString lang = s.value("lang", "English").toString();
    s.endGroup();

    requireRmbCheckBox->setChecked(requireRmbHold);
    humanizationCheckBox->setChecked(humanizationEnabled);
    themeComboBox->setCurrentText(theme);
    languageComboBox->setCurrentText(lang);
    showOverlayCheckBox->setChecked(showOverlay);

    if (overlay) {
        if (showOverlay) overlay->show();
        else overlay->hide();
    }

    applyTheme(theme);
    retranslateUi(); 
}

void MainWindow::applyTheme(const QString& n) {
    QString accentColor;
    QString bgFileName;
    QString settingsBg;

    if (n == "Neo") {
        accentColor = "#00FF41"; 
        bgFileName = "bg_green.png";
        settingsBg = "rgba(0, 15, 5, 245)";
    } else if (n == "AMOLED Onyx") {
        accentColor = "#FFFFFF"; 
        bgFileName = "bg_gray.png";
        settingsBg = "rgba(0, 0, 0, 250)";
    } else { 
        accentColor = "#0077ff";
        bgFileName = "bg_blue.png";
        settingsBg = "rgba(10, 15, 25, 240)";
    }

    QString bgPath = QCoreApplication::applicationDirPath() + "/assets/backgrounds/" + bgFileName;
    QPixmap newBg(bgPath);
    if (!newBg.isNull()) {
        blurredBg = newBg;
        bgLabel->setPixmap(blurredBg.scaled(this->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    }

    this->setStyleSheet(QString(
        "QWidget { background: transparent; color: #E0E0E0; font-family: 'Inter', sans-serif; font-size: 13px; } "
    ));

    QString textBtnStyle = QString(
        "QPushButton { "
        "  background: rgba(255, 255, 255, 8); "
        "  border: 1px solid rgba(255, 255, 255, 12); "
        "  border-radius: 6px; "
        "  color: #FFFFFF; "
        "  font-size: 10px; "
        "  font-weight: 800; "
        "  text-transform: uppercase; "
        "  letter-spacing: 2px; "
        "  padding: 8px 16px; "
        "} "
        "QPushButton:hover { background: %1; color: #000000; border: 1px solid %1; } "
    ).arg(accentColor);

    btnSave->setStyleSheet(textBtnStyle);
    btnImport->setStyleSheet(textBtnStyle);
    btnResetEditor->setStyleSheet(textBtnStyle);

    btnAddStep->setStyleSheet(QString(
        "QPushButton { "
        "  background: %1; "
        "  border-radius: 8px; "
        "  color: #000000; "
        "  font-weight: 900; "
        "  font-size: 11px; "
        "  text-transform: uppercase; "
        "  letter-spacing: 1.5px; "
        "  padding: 12px; "
        "} "
    ).arg(accentColor));

    settingsPanel->setStyleSheet(QString(
        "QWidget { background: %1; border-left: 1px solid rgba(255, 255, 255, 15); } "
        "QLabel { color: rgba(255,255,255,40); text-transform: uppercase; font-size: 9px; font-weight: 800; }"
    ).arg(settingsBg));

    QString cardStyle = QString(
        "QGroupBox, QScrollArea { "
        "  background: rgba(10, 12, 18, 160); "
        "  border: 1px solid rgba(255, 255, 255, 10); "
        "  border-radius: 12px; "
        "  padding-top: 30px; "
        "}"
        "QGroupBox::title { color: %1; left: 20px; top: 10px; text-transform: uppercase; font-weight: 900; }"
    ).arg(accentColor);

    constructBox->setStyleSheet(cardStyle);
    scrollArea->setStyleSheet(cardStyle);
}

void MainWindow::retranslateUi() {
    bool isRu = (languageComboBox->currentText() == "Русский");
    constructBox->setTitle(isRu ? "РЕДАКТОР ПАРАМЕТРОВ" : "STEP EDITOR");
    
    doubleSpinDown->setPrefix(isRu ? "ВЕРТ: " : "Y-AXIS: ");
    doubleSpinSide->setPrefix(isRu ? "ГОР: " : "X-AXIS: ");
    spinShots->setPrefix(isRu ? "ВЫСТР: " : "SHOTS: ");
    spinDelay->setPrefix(isRu ? "ПАУЗА: " : "DELAY: ");
    spinDelay->setSuffix(" ms");

    sideDirectionCheckBox->setText(isRu ? "Вправо" : "Right");
    btnAddStep->setText(isRu ? "ДОБАВИТЬ ШАГ" : "ADD STEP");
    btnResetEditor->setText(isRu ? "НАЗАД" : "BACK");
    libraryLabel->setText(isRu ? "БИБЛИОТЕКА:" : "LIBRARY:");
    btnSave->setText(isRu ? "СОХРАНИТЬ" : "SAVE");
    btnImport->setText(isRu ? "ИМПОРТ" : "IMPORT");
    requireRmbCheckBox->setText(isRu ? "Требовать ПКМ" : "Require RMB");
    humanizationCheckBox->setText(isRu ? "Разброс" : "Randomize");
}

void MainWindow::showStatusMessage(const QString& m, const QColor& c) {
    statusLabel->setText(m);
    statusLabel->setStyleSheet(QString("color: %1; font-weight: bold;").arg(c.name()));
}

void MainWindow::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    settingsPanel->setFixedHeight(this->height());
    settingsPanel->move(this->width(), 0);
    QPropertyAnimation* fade = new QPropertyAnimation(this, "windowOpacity");
    fade->setDuration(500);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}
void MainWindow::updateOverlayStatus(const QString& status, bool isActive) {
    if (!overlay) return;

    // 1. Цветовая схема
    QString color = (isActive || status.isEmpty() || status.contains("READY")) ? "#00FF41" : "#FF0055";
    
    // 2. Расчет дней
    QDate expDate = QDate::fromString(currentExpiryDate, "yyyy-MM-dd");
    qint64 daysLeft = QDate::currentDate().daysTo(expDate);
    
    QString subStatus;
    if (daysLeft < 0) subStatus = "EXPIRED";
    else if (daysLeft == 0) subStatus = "LAST DAY";
    else subStatus = QString::number(daysLeft) + " DAYS LEFT";

    // 3. Формирование текста в стиле Hub
    QString infoText = "SIGMA HUB \n";
    infoText += "STATUS: " + (status.isEmpty() ? "READY" : status.toUpper()) + "\n";
    infoText += "LICENSE: " + subStatus;

    overlay->setStyleSheet(QString(
        "QLabel {"
        "  background-color: rgba(10, 10, 15, 230);"
        "  color: %1;"
        "  border: 1px solid %1;"
        "  border-radius: 5px;"
        "  padding: 12px;"
        "  font-family: 'Consolas', sans-serif;"
        "  font-size: 13px;"
        "}"
    ).arg(color));

    overlay->setText(infoText);
    overlay->adjustSize();
}

void MainWindow::saveToHistory() {
    historyStack.push_back(tempPattern);
    if (historyStack.size() > 30) historyStack.pop_front();
}

// Добавь обработку клавиш в метод keyPressEvent или в фильтр событий
void MainWindow::undoLastAction() {
    if (!historyStack.isEmpty()) {
        tempPattern = historyStack.takeLast();
        drawScatterPattern();
        showStatusMessage("Undo successful", QColor("#00FF41"));
    }
}

LoginWindow::LoginWindow(QWidget *parent) : QDialog(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setFixedSize(350, 250); // Чуть больше места
    setStyleSheet("background-color: #0f0f14; border: 2px solid #00FF41; border-radius: 10px;");

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // ... (код верхней панели и заголовка оставляем как был) ...

    keyInput = new QLineEdit(this);
    keyInput->setPlaceholderText("ENTER YOUR KEY...");
    keyInput->setStyleSheet("background: #1a1a1f; color: white; padding: 10px; border: 1px solid #333;");
    mainLayout->addWidget(keyInput);

    rememberMe = new QCheckBox("Remember Me", this);
    rememberMe->setStyleSheet("QCheckBox { color: #00FF41; border: none; }");
    mainLayout->addWidget(rememberMe);

    btnLogin = new QPushButton("AUTHENTICATE", this);
    btnLogin->setStyleSheet("QPushButton { background: #00FF41; color: black; font-weight: bold; padding: 12px; }");
    mainLayout->addWidget(btnLogin);

    // --- ЛОГИКА ЗАПОМИНАНИЯ ---
    QSettings settings; // Теперь она сама знает про SigmaDev/SigmaHub
    if (settings.value("remember", false).toBool()) {
        QString savedKey = settings.value("license_key", "").toString();
        if (!savedKey.isEmpty()) {
            keyInput->setText(savedKey);
            rememberMe->setChecked(true);
            // Авто-вход через полсекунды, чтобы юзер успел понять, что происходит
            QTimer::singleShot(500, this, [this](){ onLoginClick(); });
        }
    }

    // ВНИМАНИЕ: это должно быть ВНЕ всяких условий if, в конце конструктора
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished, this, &LoginWindow::onNetworkResult);
    connect(btnLogin, &QPushButton::clicked, this, &LoginWindow::onLoginClick);

    
}

QString LoginWindow::getDecryptedUrl() {

    return "https://docs.google.com/spreadsheets/d/e/2PACX-1vTBRWAVxZS7_UKaK-VokUxwYcpqLZfLdmT05paFTO4uMGLwyekreMVrJ0gUHRcRWUrdFdhKM1ZMLLOH/pub?output=csv";
}

void LoginWindow::onLoginClick() {
    QString key = keyInput->text().trimmed();
    if (key.isEmpty()) return;

    QString finalUrl = getDecryptedUrl();

    // Если вдруг в URL нет https, добавим его (защита от дурака)
    if (!finalUrl.startsWith("http")) {
        QMessageBox::critical(this, "Fatal Error", "Decryption failed! URL is corrupted.");
        return;
    }

    btnLogin->setEnabled(false);
    btnLogin->setText("CONNECTING...");

    QNetworkRequest request;
    request.setUrl(QUrl(finalUrl)); 
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    
    networkManager->get(request);
}

void LoginWindow::onNetworkResult(QNetworkReply* reply) {
    btnLogin->setEnabled(true);
    btnLogin->setText("AUTHENTICATE");

    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::critical(this, "Connection Error", "Check your internet: " + reply->errorString());
        reply->deleteLater();
        return;
    }

    QString data = QString::fromUtf8(reply->readAll());
    QString inputKey = keyInput->text().trimmed();
    bool found = false;

    // Парсим CSV от Google
    QStringList lines = data.split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        QStringList columns = line.split(",");
        if (columns.size() >= 2) {
            QString keyFromTable = columns[0].trimmed().remove("\"");
            QString dateFromTable = columns[1].trimmed().remove("\"");

            if (keyFromTable == inputKey) {
                QDate expDate = QDate::fromString(dateFromTable, "yyyy-MM-dd");
                if (expDate.isValid() && expDate >= QDate::currentDate()) {
                    this->expiryDate = dateFromTable;
                    found = true;
                    break;
                }
            }
        }
    }
    if (found) {
        QSettings settings;
        settings.setValue("remember", rememberMe->isChecked());
        if (rememberMe->isChecked()) {
            settings.setValue("license_key", keyInput->text().trimmed());
        } else {
            settings.remove("license_key");
        }
        settings.sync(); // Сбрасываем данные на диск немедленно
        accept();
    }
    else {
        QMessageBox::warning(this, "Sigma Hub", "Invalid key or subscription expired!");
    }
    reply->deleteLater();
}