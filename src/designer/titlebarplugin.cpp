/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "titlebarplugin.h"

#include <QtGui/QIcon>

#include <QWKWidgets/titlebar.h>

using namespace Qt::StringLiterals;

namespace QWK {

    TitleBarPlugin::TitleBarPlugin(QObject *parent) : QObject(parent) {
    }

    TitleBarPlugin::~TitleBarPlugin() = default;

    QString TitleBarPlugin::name() const {
        return u"QWK::TitleBar"_s;
    }

    QString TitleBarPlugin::group() const {
        return u"QWindowKit"_s;
    }

    QString TitleBarPlugin::toolTip() const {
        return u"Title bar with the window icon, the title and the system buttons"_s;
    }

    QString TitleBarPlugin::whatsThis() const {
        return u"The title bar declares its roles for the window chrome of "
               "QWindowKit, which the application creates for the window."_s;
    }

    QString TitleBarPlugin::includeFile() const {
        return u"QWKWidgets/titlebar.h"_s;
    }

    QIcon TitleBarPlugin::icon() const {
        return {};
    }

    bool TitleBarPlugin::isContainer() const {
        return false;
    }

    QWidget *TitleBarPlugin::createWidget(QWidget *parent) {
        return new TitleBar(parent);
    }

    QString TitleBarPlugin::domXml() const {
        return uR"(<ui language="c++">
    <widget class="QWK::TitleBar" name="titleBar">
        <property name="geometry">
            <rect><x>0</x><y>0</y><width>400</width><height>32</height></rect>
        </property>
    </widget>
</ui>
)"_s;
    }

}
