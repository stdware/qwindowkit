/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QPluginLoader>
#include <QtTest/QTest>
#include <QtUiPlugin/QDesignerCustomWidgetInterface>
#include <QtWidgets/QApplication>

#include <QWKWidgets/widgetchrome.h>
#include "../shared/offscreenmain.h"

using namespace Qt::StringLiterals;

/*
 * Tests of the Qt Designer plugin, which the test loads as Qt Designer does and whose widget the
 * test creates.
 */
class DesignerPluginTest final : public QObject {
    Q_OBJECT
public:
    DesignerPluginTest() = default;
    ~DesignerPluginTest() override;

private Q_SLOTS:
    void providesTheTitleBar() {
        QPluginLoader loader(QString::fromUtf8(QWK_TEST_DESIGNER_PLUGIN));
        const auto plugin = qobject_cast<QDesignerCustomWidgetInterface *>(loader.instance());
        QVERIFY2(plugin, qUtf8Printable(loader.errorString()));
        QCOMPARE(plugin->name(), u"QWK::TitleBar"_s);
        QCOMPARE(plugin->includeFile(), u"QWKWidgets/titlebar.h"_s);
        QVERIFY(!plugin->isContainer());
        QVERIFY(plugin->domXml().contains(u"class=\"QWK::TitleBar\""_s));

        QWidget form;
        const auto widget = plugin->createWidget(&form);
        // A static build links one copy of QWKWidgets into the plugin and another into the test,
        // and qobject_cast() compares the meta objects of the two copies. The class name is the
        // same in both copies.
        QVERIFY(widget);
        QVERIFY(widget->inherits("QWK::TitleBar"));
        QCOMPARE(widget->parentWidget(), &form);
        QCOMPARE(QWK::WidgetChrome::role(widget), QWK::WindowChrome::Caption);
    }

private:
    Q_DISABLE_COPY_MOVE(DesignerPluginTest)
};

DesignerPluginTest::~DesignerPluginTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QApplication, DesignerPluginTest>(argc, argv);
}

#include "tst_designerplugin.moc"
