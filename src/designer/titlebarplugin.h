/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtUiPlugin/QDesignerCustomWidgetInterface>

namespace QWK {

    /**
     * @brief Qt Designer plugin that provides QWK::TitleBar in the widget box.
     *
     * A form places the title bar at the top of its window. The window chrome is not created in
     * Qt Designer, therefore the application calls WidgetChrome::of() for the window of the form.
     */
    class TitleBarPlugin final : public QObject, public QDesignerCustomWidgetInterface {
        Q_OBJECT
        Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QDesignerCustomWidgetInterface")
        Q_INTERFACES(QDesignerCustomWidgetInterface)
    public:
        explicit TitleBarPlugin(QObject *parent = nullptr);
        ~TitleBarPlugin() override;

        [[nodiscard]] QString name() const override;
        [[nodiscard]] QString group() const override;
        [[nodiscard]] QString toolTip() const override;
        [[nodiscard]] QString whatsThis() const override;
        [[nodiscard]] QString includeFile() const override;
        [[nodiscard]] QIcon icon() const override;
        [[nodiscard]] bool isContainer() const override;
        QWidget *createWidget(QWidget *parent) override;
        [[nodiscard]] QString domXml() const override;

    private:
        Q_DISABLE_COPY_MOVE(TitleBarPlugin)
    };

}
