#pragma once

#include "QvGUIPluginInterface.hpp"
#include "ui_hysteria.h"

#include <QJsonArray>

class HysteriaOutboundEditor
    : public Qv2rayPlugin::QvPluginEditor
    , private Ui::hysteriaOutEditor
{
    Q_OBJECT

  public:
    explicit HysteriaOutboundEditor(QWidget *parent = nullptr);

    void SetHostAddress(const QString &address, int port) override
    {
        content["address"] = address;
        content["port"] = port;
    }
    QPair<QString, int> GetHostAddress() const override
    {
        return { content["address"].toString(), content["port"].toInt() };
    }

    void SetContent(const QJsonObject &source) override
    {
        content = source;
    }
    const QJsonObject GetContent() const override
    {
        auto result = content;
        // The only version which Xray supports.
        result["version"] = 2;
        return result;
    }

  protected:
    void changeEvent(QEvent *e) override;
};
