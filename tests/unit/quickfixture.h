/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <QWKQuick/quickchrome.h>
#include <QWKQuick/qwkquickglobal.h>

#include <memory>

#include "../shared/fakebackend.h"
#include "../shared/offscreenwarnings.h"

using namespace Qt::StringLiterals;

using QWK::QuickChrome;
using QWK::WindowChrome;

class QuickFixture : public QObject {
    Q_OBJECT
public:
    QuickFixture() = default;
    ~QuickFixture() override;

protected:
    QQmlEngine *engine = nullptr;
    std::unique_ptr<QObject> root;

    /** @brief Creates the object of a QML document that imports QtQuick and QWindowKit. */
    template <class T>
    std::unique_ptr<T> createObject(const QByteArray &body) {
        QQmlComponent component(engine);
        component.setData("import QtQuick\nimport QWindowKit\n" + body, QUrl());
        std::unique_ptr<QObject> object(component.create());
        if (!object)
            qWarning().noquote() << component.errorString();
        if (!qobject_cast<T *>(object.get()))
            return {};
        return std::unique_ptr<T>(static_cast<T *>(object.release()));
    }

    QObject *create(const QByteArray &body);

    QQuickWindow *createWindow(const QByteArray &content, const QByteArray &windowProperties = {});

    QQuickWindow *createCaptionWindow();

    template <class T = QQuickItem>
    [[nodiscard]] T *child(QAnyStringView name) const {
        return root->findChild<T *>(name);
    }

    static bool showWindow(QQuickWindow *window);

    [[nodiscard]] static QPoint center(const QQuickItem *item);

    /** @brief Clicks the center of an item with the left button. */
    static void clickItem(QQuickWindow *window, QQuickItem *item);

private Q_SLOTS:
    void initTestCase();

    void cleanup();

private:
    Q_DISABLE_COPY_MOVE(QuickFixture)
};
