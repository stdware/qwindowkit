/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "mainwindow.h"

#include <QtCore/QFile>
#include <QtGui/QActionGroup>
#include <QtGui/QStyleHints>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QApplication>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStyle>

#include <QWKWidgets/titlebar.h>
#include <QWKWidgets/widgetchrome.h>

#include "clockwidget.h"

using namespace Qt::StringLiterals;

using QWK::WindowChrome;

class SettingsMenu final : public QMenu {
    Q_OBJECT
public:
    SettingsMenu(QWK::WidgetChrome *controller, bool dark,
                 const QList<WindowOption<WindowChrome::Effect>> &effects, QWidget *parent);
    ~SettingsMenu() override;
    void setDarkChecked(bool dark);

Q_SIGNALS:
    void darkThemeRequested(bool dark);

private:
    QAction *darkAction = nullptr;
    void addEffectActions(const QList<WindowOption<WindowChrome::Effect>> &effects);
    template <class Value>
    void addChoices(QMenu *menu, const QList<WindowOption<Value>> &options, Value current,
                    Value defaultValue, void (WindowChrome::*reset)(),
                    void (WindowChrome::*setter)(Value), void (WindowChrome::*changed)(Value)) {
        auto group = new QActionGroup(menu);
        for (const auto &[value, label] : options) {
            auto action = menu->addAction(label);
            group->addAction(action);
            action->setCheckable(true);
            action->setChecked(current == value);
            if (value == defaultValue)
                connect(action, &QAction::triggered, chrome, reset);
            else
                connect(action, &QAction::triggered, chrome,
                        [controller = chrome, setter, choice = value] {
                            (controller->*setter)(choice);
                        });
            connect(chrome, changed, action, [action, choice = value](Value selected) {
                action->setChecked(selected == choice);
            });
        }
    }
    QWK::WidgetChrome *const chrome;
    Q_DISABLE_COPY_MOVE(SettingsMenu)
};
SettingsMenu::~SettingsMenu() = default;
void SettingsMenu::setDarkChecked(bool dark) {
    darkAction->setChecked(dark);
}
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // The window chrome is created first, so that the system title bar never appears.
    chrome = QWK::WidgetChrome::of(this);

    /*
     * An effect is visible only through a translucent window, whose format is fixed when the
     * native window is created. The style sheet paints the background while no effect is active.
     */
    const auto effects = effectOptions();
    // NoEffect is always available.
    if (effects.size() > 1)
        setAttribute(Qt::WA_TranslucentBackground);

    auto titleBar = new QWK::TitleBar(this);
    titleBar->setMenuWidget(createMenuBar(effects));
    setWindowIcon(QIcon(u":/app/example.png"_s));
    titleBar->button(WindowChrome::Minimize)->setIcon(QIcon(u":/window-bar/minimize.svg"_s));
    QIcon maximizeIcon;
    maximizeIcon.addFile(u":/window-bar/maximize.svg"_s, {}, QIcon::Normal, QIcon::Off);
    maximizeIcon.addFile(u":/window-bar/restore.svg"_s, {}, QIcon::Normal, QIcon::On);
    titleBar->button(WindowChrome::Maximize)->setIcon(maximizeIcon);
    titleBar->button(WindowChrome::Close)->setIcon(QIcon(u":/window-bar/close.svg"_s));
    setMenuWidget(titleBar);

    auto clockWidget = new ClockWidget();
    clockWidget->setObjectName(u"clock-widget"_s);
    clockWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCentralWidget(clockWidget);

    loadStyleSheet(currentTheme);
    setWindowTitle(tr("Example MainWindow"));
    resize(800, 600);
}

MainWindow::~MainWindow() = default;

QMenuBar *MainWindow::createMenuBar(const QList<WindowOption<WindowChrome::Effect>> &effects) {
    auto menuBar = new QMenuBar();

    auto file = new QMenu(tr("File(&F)"), menuBar);
    file->addAction(tr("Quit(&Q)"), this, &QWidget::close);

    menuBar->addMenu(file);

    auto settings = new SettingsMenu(chrome, currentTheme == Dark, effects, menuBar);
    connect(settings, &SettingsMenu::darkThemeRequested, this, [this, settings](bool dark) {
        loadStyleSheet(dark ? Dark : Light);
        settings->setDarkChecked(currentTheme == Dark);
    });
    menuBar->addMenu(settings);
    return menuBar;
}

SettingsMenu::SettingsMenu(QWK::WidgetChrome *controller, bool dark,
                           const QList<WindowOption<WindowChrome::Effect>> &effects,
                           QWidget *parent)
    : QMenu(tr("Settings(&S)"), parent), chrome(controller) {
    darkAction = addAction(tr("Enable dark theme"));
    darkAction->setCheckable(true);

    darkAction->setChecked(dark);
    connect(darkAction, &QAction::triggered, this, &SettingsMenu::darkThemeRequested);

    auto stayOnTopAction = addAction(tr("Stay on top"));
    stayOnTopAction->setCheckable(true);
    connect(stayOnTopAction, &QAction::triggered, this, [this](bool checked) {
        if (chrome->widget()->windowFlags().testFlag(Qt::WindowStaysOnTopHint) != checked)
            chrome->performDefaultButtonAction(WindowChrome::StayOnTop);
    });

    if (WindowChrome::isFeatureSupported(WindowChrome::NativeButtons)) {
        auto nativeButtons = addAction(tr("Show native window buttons"));
        nativeButtons->setCheckable(true);
        nativeButtons->setChecked(chrome->isNativeButtonsVisible());
        connect(nativeButtons, &QAction::triggered, chrome, &WindowChrome::setNativeButtonsVisible);
    }

    if (WindowChrome::isFeatureSupported(WindowChrome::BorderColor)) {
        addAction(tr("Border color..."), this, [this] {
            const QColor color = QColorDialog::getColor(Qt::black, this, tr("Border color"));
            if (color.isValid())
                chrome->setBorderColor(color);
        });
    }

    if (WindowChrome::isFeatureSupported(WindowChrome::WindowCornerPreference)) {
        addChoices(addMenu(tr("Window corners")), cornerOptions(), chrome->windowCornerPreference(),
                   WindowChrome::DefaultCorners, &WindowChrome::resetWindowCornerPreference,
                   &WindowChrome::setWindowCornerPreference,
                   &WindowChrome::windowCornerPreferenceChanged);
    }

    addEffectActions(effects);
}
void SettingsMenu::addEffectActions(const QList<WindowOption<WindowChrome::Effect>> &effects) {
    addSeparator();
    addChoices(this, effects, chrome->effect(), WindowChrome::NoEffect, &WindowChrome::resetEffect,
               &WindowChrome::setEffect, &WindowChrome::effectChanged);

    connect(chrome, &WindowChrome::activeEffectChanged, this, [this](WindowChrome::Effect active) {
        auto window = chrome->widget();
        window->setProperty("custom-style", active != WindowChrome::NoEffect);
        window->style()->unpolish(window);
        window->style()->polish(window);
        window->update();
    });

    // The corner radius and the tint apply to Liquid Glass on macOS.
    if (WindowChrome::isEffectSupported(WindowChrome::LiquidGlass)) {
        auto rounded = addAction(tr("Rounded glass corners"));
        rounded->setCheckable(true);
        connect(rounded, &QAction::triggered, this, [this](bool checked) {
            if (checked)
                chrome->setEffectCornerRadius(24);
            else
                chrome->resetEffectCornerRadius();
        });
        auto tinted = addAction(tr("Tinted glass"));
        tinted->setCheckable(true);
        connect(tinted, &QAction::triggered, this, [this](bool checked) {
            if (checked)
                chrome->setEffectTint(QColor(0, 0, 0, 46));
            else
                chrome->resetEffectTint();
        });
    }
}

void MainWindow::loadStyleSheet(Theme theme) {
    if (!styleSheet().isEmpty() && theme == currentTheme)
        return;
    QByteArray sheet;
    for (const auto &path : {u":/common-style.qss"_s,
                             theme == Dark ? u":/dark-style.qss"_s : u":/light-style.qss"_s}) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning() << "Cannot open style sheet" << path << file.errorString();
            return;
        }
        sheet += file.readAll();
        if (file.error() != QFileDevice::NoError) {
            qWarning() << "Cannot read style sheet" << path << file.errorString();
            return;
        }
    }
    currentTheme = theme;
    // The color scheme also selects the dark frame of Windows and the blur appearance of macOS.
    QGuiApplication::styleHints()->setColorScheme(theme == Dark ? Qt::ColorScheme::Dark
                                                                : Qt::ColorScheme::Light);
    setStyleSheet(QString::fromUtf8(sheet));
}

#include "mainwindow.moc"
