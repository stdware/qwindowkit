/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <QtTest/QTest>
#include <QtWidgets/QWidget>
#include <QWKCore/windowchrome.h>

#include <tuple>

/*
 * A reference to any WidgetChrome symbol would retain the resolver and mask a link failure.
 */
class HostResolverTest final : public QObject {
    Q_OBJECT
public:
    HostResolverTest() = default;
    ~HostResolverTest() override;

private Q_SLOTS:
    void widgetFromWindowHandle() {
        QWidget host;
        std::ignore = host.winId();
        const auto chrome = QWK::WindowChrome::of(host.windowHandle());
        QVERIFY(chrome);
        QVERIFY(chrome->inherits("QWK::WidgetChrome"));
        QCOMPARE(chrome->parent(), &host);
        QCOMPARE(QWK::WindowChrome::find(host.windowHandle()), chrome);
    }

private:
    Q_DISABLE_COPY_MOVE(HostResolverTest)
};

HostResolverTest::~HostResolverTest() = default;

QTEST_MAIN(HostResolverTest)

#include "tst_hostresolver.moc"
