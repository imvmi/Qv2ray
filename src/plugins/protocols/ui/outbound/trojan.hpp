#pragma once

#include "QvGUIPluginInterface.hpp"
#include "ui_trojan.h"

#include <QJsonArray>

class TrojanOutboundEditor
    : public Qv2rayPlugin::QvPluginEditor
    , private Ui::trojanOutEditor
{
    Q_OBJECT

  public:
    explicit TrojanOutboundEditor(QWidget *parent = nullptr);

    void SetHostAddress(const QString &address, int port) override
    {
        server["address"] = address;
        server["port"] = port;
    }
    QPair<QString, int> GetHostAddress() const override
    {
        return { server["address"].toString(), server["port"].toInt() };
    }

    void SetContent(const QJsonObject &source) override
    {
        PLUGIN_EDITOR_LOADING_SCOPE({
            this->content = source;
            server = source["servers"].toArray().first().toObject();
            passwordTxt->setText(server["password"].toString());
        })
    }
    const QJsonObject GetContent() const override
    {
        auto result = content;
        result["servers"] = QJsonArray{ server };
        return result;
    }

  protected:
    void changeEvent(QEvent *e) override;

  private slots:
    void on_passwordTxt_textEdited(const QString &arg1);

  private:
    QJsonObject server;
};
