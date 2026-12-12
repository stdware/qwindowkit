/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickfixture.h"

#include "../shared/windowexposure.h"

QuickFixture::~QuickFixture() = default;

QObject *QuickFixture::create(const QByteArray &body) {
    root = createObject<QObject>(body);
    return root.get();
}

QQuickWindow *QuickFixture::createWindow(const QByteArray &content,
                                         const QByteArray &windowProperties) {
    return qobject_cast<QQuickWindow *>(
        create("Window { width: 300; height: 200; " + windowProperties + "\n" + content + "\n}"));
}

QQuickWindow *QuickFixture::createCaptionWindow() {
    return createWindow("Item { objectName: 'bar'; width: 300; height: 30; "
                        "WindowChrome.role: WindowChrome.Caption }");
}

bool QuickFixture::showWindow(QQuickWindow *window) {
    return QwkTest::showAndWait(window);
}

QPoint QuickFixture::center(const QQuickItem *item) {
    return item->mapToScene(item->boundingRect().center()).toPoint();
}

void QuickFixture::clickItem(QQuickWindow *window, QQuickItem *item) {
    QTest::mouseClick(window, Qt::LeftButton, {}, center(item));
}

void QuickFixture::initTestCase() {
    QwkTest::dropOffscreenPlatformWarnings();
    QWK::registerQmlTypes();
    engine = new QQmlEngine(this);
    engine->addImportPath(QString::fromUtf8(QWK_TEST_QML_IMPORT_PATH));
}

void QuickFixture::cleanup() {
    root.reset();
}
