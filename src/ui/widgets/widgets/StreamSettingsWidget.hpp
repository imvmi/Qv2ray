#pragma once

#include "base/Qv2rayBase.hpp"
#include "ui/common/QvMessageBus.hpp"
#include "ui_StreamSettingsWidget.h"

#include <QWidget>

class StreamSettingsWidget
    : public QWidget
    , private Ui::StreamSettingsWidget
{
    Q_OBJECT

  public:
    explicit StreamSettingsWidget(QWidget *parent = nullptr);
    void SetStreamSettings(const QJsonObject &settings);
    // Contains everything from SetStreamSettings which this widget has no option for.
    QJsonObject GetStreamSettings() const;

  private slots:
    void on_transportCombo_currentIndexChanged(int arg1);

    // XHTTP
    void on_xhttpHostTxt_textEdited(const QString &arg1);
    void on_xhttpPathTxt_textEdited(const QString &arg1);
    void on_xhttpModeCB_currentIndexChanged(int arg1);
    void on_xhttpExtraTxt_textChanged();

    // HTTPUpgrade
    void on_httpupgradeHostTxt_textEdited(const QString &arg1);
    void on_httpupgradePathTxt_textEdited(const QString &arg1);

    // KCP
    void on_kcpCongestionCB_stateChanged(int arg1);
    void on_kcpDownCapacitySB_valueChanged(int arg1);
    void on_kcpHeaderType_currentIndexChanged(int arg1);
    void on_kcpMTU_valueChanged(int arg1);
    void on_kcpReadBufferSB_valueChanged(int arg1);
    void on_kcpSeedTxt_textEdited(const QString &arg1);
    void on_kcpTTI_valueChanged(int arg1);
    void on_kcpUploadCapacSB_valueChanged(int arg1);
    void on_kcpWriteBufferSB_valueChanged(int arg1);

    // Security
    void on_securityTypeCB_currentIndexChanged(int arg1);

    // TLS
    void on_serverNameTxt_textEdited(const QString &arg1);
    void on_fingerprintCB_currentTextChanged(const QString &arg1);
    void on_alpnTxt_textEdited(const QString &arg1);
    void on_pinnedPeerCertSha256Txt_textChanged(const QString &arg1);
    void on_verifyPeerCertByNameTxt_textEdited(const QString &arg1);
    void on_echConfigListTxt_textEdited(const QString &arg1);
    void on_enableSessionResumptionCB_stateChanged(int arg1);
    void on_disableSystemRoot_stateChanged(int arg1);

    // REALITY
    void on_realityServerNameTxt_textEdited(const QString &arg1);
    void on_realityFingerprintCB_currentTextChanged(const QString &arg1);
    void on_realityPublicKeyTxt_textChanged(const QString &arg1);
    void on_realityShortIdTxt_textChanged(const QString &arg1);
    void on_realitySpiderXTxt_textEdited(const QString &arg1);
    void on_realityMldsa65VerifyTxt_textEdited(const QString &arg1);

    // TCP
    void on_tcpFastOpenCB_stateChanged(int arg1);
    void on_tcpHeaderTypeCB_currentIndexChanged(int arg1);
    void on_tcpRequestDefBtn_clicked();
    void on_tcpRequestEditBtn_clicked();
    void on_tcpRespDefBtn_clicked();
    void on_tcpResponseEditBtn_clicked();

    // SOCKOPT
    void on_tProxyCB_currentIndexChanged(int arg1);
    void on_soMarkSpinBox_valueChanged(int arg1);
    void on_tcpKeepAliveIntervalSpinBox_valueChanged(int arg1);

    // WebSocket
    void on_wsHeadersTxt_textChanged();
    void on_wsPathTxt_textEdited(const QString &arg1);
    void on_wsEarlyDataSB_valueChanged(int arg1);

    // gRPC
    void on_grpcServiceNameTxt_textEdited(const QString &arg1);
    void on_grpcAuthorityTxt_textEdited(const QString &arg1);
    void on_grpcModeCB_currentIndexChanged(int arg1);

    // Hysteria
    void on_hysteriaAuthTxt_textEdited(const QString &arg1);
    void on_hysteriaObfsTxt_textEdited(const QString &arg1);
    void on_hysteriaHopPortsTxt_textEdited(const QString &arg1);

  private:
    QvMessageBusSlotDecl;
    void AlignLabels();
    void UpdateNotice();
    // "finalmask" is a list, change or remove one of its members.
    void SetUdpMask(const QString &type, const QString &key, const QString &value);

    // The settings as they were given, and the part of them which this widget understands.
    QJsonObject originalSettings;
    QJsonObject originalKnownSettings;
    StreamSettingsObject stream;
    QJsonObject xhttpExtra;
    QJsonObject finalmask;
    bool isLoading = false;
};
