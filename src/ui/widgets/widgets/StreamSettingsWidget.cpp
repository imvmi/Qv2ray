#include "StreamSettingsWidget.hpp"

#include "ui/widgets/common/WidgetUIBase.hpp"
#include "ui/widgets/editors/w_JsonEditor.hpp"
#include "utils/QvHelpers.hpp"

#define QV_MODULE_NAME "StreamSettingsWidget"

constexpr auto EARLY_DATA_HEADER_NAME = "Sec-WebSocket-Protocol";

// Apply the difference between two versions of the known settings, and keep the unknown ones.
static QJsonObject ApplyChanges(QJsonObject target, const QJsonObject &before, const QJsonObject &after)
{
    for (const auto &key : before.keys())
        if (!after.contains(key) && !before[key].isObject())
            target.remove(key);

    for (const auto &key : before.keys() + after.keys())
    {
        if (before[key] == after[key])
            continue;
        if (before[key].isObject() || after[key].isObject())
        {
            const auto object = ApplyChanges(target.value(key).toObject(), before[key].toObject(), after[key].toObject());
            if (object.isEmpty())
                target.remove(key);
            else
                target[key] = object;
        }
        else if (after.contains(key))
            target[key] = after[key];
    }
    return target;
}

StreamSettingsWidget::StreamSettingsWidget(QWidget *parent) : QWidget(parent)
{
    setupUi(this);
    // What Xray uses if it's empty.
    fingerprintCB->lineEdit()->setPlaceholderText("chrome");
    // Don't move the other options when there is no page to show.
    auto policy = v2rayStackView->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    v2rayStackView->setSizePolicy(policy);
    QvMessageBusConnect(StreamSettingsWidget);
}

QvMessageBusSlotImpl(StreamSettingsWidget)
{
    switch (msg)
    {
        case RETRANSLATE:
            retranslateUi(this);
            UpdateNotice();
            break;
        case UPDATE_COLORSCHEME:
        case HIDE_WINDOWS:
        case SHOW_WINDOWS: break;
    }
}

QJsonObject StreamSettingsWidget::GetStreamSettings() const
{
    auto result = ApplyChanges(originalSettings, originalKnownSettings, stream.toJson());
    auto xhttp = result.value("xhttpSettings").toObject();
    if (xhttp.value("extra").toObject() != xhttpExtra)
    {
        if (xhttpExtra.isEmpty())
            xhttp.remove("extra");
        else
            xhttp["extra"] = xhttpExtra;
        result["xhttpSettings"] = xhttp;
    }
    return result;
}

void StreamSettingsWidget::UpdateNotice()
{
    const auto network = NormalizeTransportName(stream.network);
    const auto allowInsecure = originalSettings.value("tlsSettings").toObject()["allowInsecure"].toBool(false);
    QStringList notices;

    if (IsRemovedTransport(network))
        notices << tr("Xray no longer supports the \"%1\" transport. Choose the one which your server uses now.").arg(network);
    if (stream.security == "xtls")
        notices << tr("Xray no longer supports legacy XTLS. Choose TLS or REALITY, as your server uses now.");
    if (stream.security == "tls" && allowInsecure && stream.tlsSettings.pinnedPeerCertSha256.isEmpty())
        notices << tr("Xray no longer allows insecure certificates. If your server uses a self-signed one, enter its SHA-256 hash.");
    if (stream.security == "reality" && !QStringList{ "tcp", "xhttp", "grpc" }.contains(network))
        notices << tr("REALITY only works with the tcp, xhttp and grpc transports.");

    noticeLabel->setText(notices.join("\n"));
    noticeLabel->setVisible(!notices.isEmpty());
}

void StreamSettingsWidget::SetStreamSettings(const QJsonObject &settings)
{
    isLoading = true;
    originalSettings = settings;
    // "password" is the newer name of "publicKey", and takes precedence in Xray.
    if (auto reality = settings.value("realitySettings").toObject(); !reality.value("password").toString().isEmpty())
    {
        reality["publicKey"] = reality.take("password");
        originalSettings["realitySettings"] = reality;
    }
    stream = StreamSettingsObject::fromJson(originalSettings);
    originalKnownSettings = stream.toJson();
    xhttpExtra = originalSettings.value("xhttpSettings").toObject()["extra"].toObject();

    // Nothing is selected if Xray doesn't support the value, so that users have to choose one.
    const auto transportIndex = transportCombo->findText(NormalizeTransportName(stream.network));
    transportCombo->setCurrentIndex(transportIndex);
    v2rayStackView->setCurrentIndex(qMax(transportIndex, 0));
    v2rayStackView->setVisible(transportIndex >= 0);

    const auto securityIndex = stream.security.isEmpty() ? 0 : securityTypeCB->findText(stream.security, Qt::MatchFixedString);
    securityTypeCB->setCurrentIndex(securityIndex);
    securityStackView->setCurrentIndex(qMax(securityIndex, 0));
    // TLS
    {
        serverNameTxt->setText(stream.tlsSettings.serverName);
        fingerprintCB->setCurrentText(stream.tlsSettings.fingerprint);
        alpnTxt->setText(stream.tlsSettings.alpn.join("|"));
        pinnedPeerCertSha256Txt->setText(stream.tlsSettings.pinnedPeerCertSha256);
        verifyPeerCertByNameTxt->setText(stream.tlsSettings.verifyPeerCertByName);
        echConfigListTxt->setText(stream.tlsSettings.echConfigList);
        enableSessionResumptionCB->setChecked(stream.tlsSettings.enableSessionResumption);
        disableSystemRoot->setChecked(stream.tlsSettings.disableSystemRoot);
    }
    // REALITY
    {
        realityServerNameTxt->setText(stream.realitySettings.serverName);
        const auto fingerprint = stream.realitySettings.fingerprint;
        realityFingerprintCB->setCurrentText(fingerprint.isEmpty() ? "chrome" : fingerprint);
        realityPublicKeyTxt->setText(stream.realitySettings.publicKey);
        realityShortIdTxt->setText(stream.realitySettings.shortId);
        realitySpiderXTxt->setText(stream.realitySettings.spiderX);
        realityMldsa65VerifyTxt->setText(stream.realitySettings.mldsa65Verify);
    }
    // TCP
    {
        tcpHeaderTypeCB->setCurrentText(stream.tcpSettings.header.type);
        tcpRequestTxt->setPlainText(JsonToString(stream.tcpSettings.header.request.toJson()));
        tcpRespTxt->setPlainText(JsonToString(stream.tcpSettings.header.response.toJson()));
    }
    // XHTTP
    {
        xhttpHostTxt->setText(stream.xhttpSettings.host);
        xhttpPathTxt->setText(stream.xhttpSettings.path);
        xhttpModeCB->setCurrentText(stream.xhttpSettings.mode);
        xhttpExtraTxt->setPlainText(xhttpExtra.isEmpty() ? "" : JsonToString(xhttpExtra));
    }
    // HTTPUpgrade
    {
        httpupgradeHostTxt->setText(stream.httpupgradeSettings.host);
        httpupgradePathTxt->setText(stream.httpupgradeSettings.path);
    }
    // WS
    {
        wsPathTxt->setText(stream.wsSettings.path);
        QString wsHeaders;
        for (const auto &[key, value] : stream.wsSettings.headers.toStdMap())
        {
            wsHeaders = wsHeaders % key % "|" % value % NEWLINE;
        }
        wsHeadersTxt->setPlainText(wsHeaders);
        wsEarlyDataSB->setValue(stream.wsSettings.maxEarlyData);
    }
    // mKCP
    {
        kcpMTU->setValue(stream.kcpSettings.mtu);
        kcpTTI->setValue(stream.kcpSettings.tti);
        kcpHeaderType->setCurrentText(stream.kcpSettings.header.type);
        kcpCongestionCB->setChecked(stream.kcpSettings.congestion);
        kcpReadBufferSB->setValue(stream.kcpSettings.readBufferSize);
        kcpUploadCapacSB->setValue(stream.kcpSettings.uplinkCapacity);
        kcpDownCapacitySB->setValue(stream.kcpSettings.downlinkCapacity);
        kcpWriteBufferSB->setValue(stream.kcpSettings.writeBufferSize);
        kcpSeedTxt->setText(stream.kcpSettings.seed);
    }
    // gRPC
    {
        grpcServiceNameTxt->setText(stream.grpcSettings.serviceName);
        grpcAuthorityTxt->setText(stream.grpcSettings.authority);
        grpcModeCB->setCurrentText(stream.grpcSettings.multiMode ? "multi" : "gun");
    }
    // SOCKOPT
    {
        tProxyCB->setCurrentText(stream.sockopt.tproxy);
        tcpFastOpenCB->setChecked(stream.sockopt.tcpFastOpen);
        soMarkSpinBox->setValue(stream.sockopt.mark);
        tcpKeepAliveIntervalSpinBox->setValue(stream.sockopt.tcpKeepAliveInterval);
    }
    UpdateNotice();
    isLoading = false;
}

void StreamSettingsWidget::on_xhttpHostTxt_textEdited(const QString &arg1)
{
    stream.xhttpSettings.host = arg1.trimmed();
}

void StreamSettingsWidget::on_xhttpPathTxt_textEdited(const QString &arg1)
{
    stream.xhttpSettings.path = arg1;
}

void StreamSettingsWidget::on_xhttpModeCB_currentIndexChanged(int arg1)
{
    stream.xhttpSettings.mode = xhttpModeCB->itemText(arg1);
}

void StreamSettingsWidget::on_xhttpExtraTxt_textChanged()
{
    const auto text = xhttpExtraTxt->toPlainText().trimmed();
    const auto document = QJsonDocument::fromJson(text.toUtf8());
    if (!text.isEmpty() && !document.isObject())
    {
        // Keep the last valid one.
        RED(xhttpExtraTxt);
        return;
    }
    xhttpExtra = document.object();
    BLACK(xhttpExtraTxt);
}

void StreamSettingsWidget::on_httpupgradeHostTxt_textEdited(const QString &arg1)
{
    stream.httpupgradeSettings.host = arg1.trimmed();
}

void StreamSettingsWidget::on_httpupgradePathTxt_textEdited(const QString &arg1)
{
    stream.httpupgradeSettings.path = arg1;
}

void StreamSettingsWidget::on_wsHeadersTxt_textChanged()
{
    const auto headers = SplitLines(wsHeadersTxt->toPlainText());
    stream.wsSettings.headers.clear();
    for (const auto &header : headers)
    {
        if (header.isEmpty())
            continue;

        if (!header.contains("|"))
        {
            LOG("Header missing '|' separator");
            RED(wsHeadersTxt);
            return;
        }

        const auto index = header.indexOf("|");
        auto key = header.left(index);
        auto value = header.right(header.length() - index - 1);
        stream.wsSettings.headers[key] = value;
    }
    BLACK(wsHeadersTxt);
}

void StreamSettingsWidget::on_tcpRequestDefBtn_clicked()
{
    tcpRequestTxt->clear();
    tcpRequestTxt->setPlainText(JsonToString(HTTPRequestObject().toJson()));
    stream.tcpSettings.header.request = HTTPRequestObject();
}

void StreamSettingsWidget::on_tcpRespDefBtn_clicked()
{
    tcpRespTxt->clear();
    tcpRespTxt->setPlainText(JsonToString(HTTPResponseObject().toJson()));
    stream.tcpSettings.header.response = HTTPResponseObject();
}

void StreamSettingsWidget::on_soMarkSpinBox_valueChanged(int arg1)
{
    stream.sockopt.mark = arg1;
}

void StreamSettingsWidget::on_tcpFastOpenCB_stateChanged(int arg1)
{
    stream.sockopt.tcpFastOpen = arg1 == Qt::Checked;
}

void StreamSettingsWidget::on_tProxyCB_currentIndexChanged(int arg1)
{
    stream.sockopt.tproxy = tProxyCB->itemText(arg1);
}

void StreamSettingsWidget::on_tcpHeaderTypeCB_currentIndexChanged(int arg1)
{
    stream.tcpSettings.header.type = tcpHeaderTypeCB->itemText(arg1);
}

void StreamSettingsWidget::on_wsPathTxt_textEdited(const QString &arg1)
{
    stream.wsSettings.path = arg1;
}

void StreamSettingsWidget::on_kcpMTU_valueChanged(int arg1)
{
    stream.kcpSettings.mtu = arg1;
}

void StreamSettingsWidget::on_kcpTTI_valueChanged(int arg1)
{
    stream.kcpSettings.tti = arg1;
}

void StreamSettingsWidget::on_kcpUploadCapacSB_valueChanged(int arg1)
{
    stream.kcpSettings.uplinkCapacity = arg1;
}

void StreamSettingsWidget::on_kcpCongestionCB_stateChanged(int arg1)
{
    stream.kcpSettings.congestion = arg1 == Qt::Checked;
}

void StreamSettingsWidget::on_kcpDownCapacitySB_valueChanged(int arg1)
{
    stream.kcpSettings.downlinkCapacity = arg1;
}

void StreamSettingsWidget::on_kcpReadBufferSB_valueChanged(int arg1)
{
    stream.kcpSettings.readBufferSize = arg1;
}

void StreamSettingsWidget::on_kcpWriteBufferSB_valueChanged(int arg1)
{
    stream.kcpSettings.writeBufferSize = arg1;
}

void StreamSettingsWidget::on_kcpHeaderType_currentIndexChanged(int arg1)
{
    stream.kcpSettings.header.type = kcpHeaderType->itemText(arg1);
}

void StreamSettingsWidget::on_kcpSeedTxt_textEdited(const QString &arg1)
{
    stream.kcpSettings.seed = arg1;
}

void StreamSettingsWidget::on_tcpRequestEditBtn_clicked()
{
    JsonEditor w(JsonFromString(tcpRequestTxt->toPlainText()), this);
    auto rJson = w.OpenEditor();
    tcpRequestTxt->setPlainText(JsonToString(rJson));
    auto tcpReqObject = HTTPRequestObject::fromJson(rJson);
    stream.tcpSettings.header.request = tcpReqObject;
}

void StreamSettingsWidget::on_tcpResponseEditBtn_clicked()
{
    JsonEditor w(JsonFromString(tcpRespTxt->toPlainText()), this);
    auto rJson = w.OpenEditor();
    tcpRespTxt->setPlainText(JsonToString(rJson));
    auto tcpRspObject = HTTPResponseObject::fromJson(rJson);
    stream.tcpSettings.header.response = tcpRspObject;
}

void StreamSettingsWidget::on_transportCombo_currentIndexChanged(int arg1)
{
    if (isLoading || arg1 < 0)
        return;
    stream.network = transportCombo->itemText(arg1);
    v2rayStackView->setCurrentIndex(arg1);
    v2rayStackView->setVisible(true);
    UpdateNotice();
}

void StreamSettingsWidget::on_securityTypeCB_currentIndexChanged(int arg1)
{
    if (isLoading || arg1 < 0)
        return;
    stream.security = securityTypeCB->itemText(arg1).toLower();
    // REALITY requires a fingerprint.
    if (stream.security == "reality" && stream.realitySettings.fingerprint.isEmpty())
        stream.realitySettings.fingerprint = realityFingerprintCB->currentText();
    securityStackView->setCurrentIndex(arg1);
    UpdateNotice();
}

void StreamSettingsWidget::on_serverNameTxt_textEdited(const QString &arg1)
{
    stream.tlsSettings.serverName = arg1.trimmed();
}

void StreamSettingsWidget::on_fingerprintCB_currentTextChanged(const QString &arg1)
{
    stream.tlsSettings.fingerprint = arg1.trimmed();
}

void StreamSettingsWidget::on_alpnTxt_textEdited(const QString &arg1)
{
    stream.tlsSettings.alpn.clear();
    for (const auto &alpn : arg1.split(QRegularExpression("[|,]")))
        if (!alpn.trimmed().isEmpty())
            stream.tlsSettings.alpn << alpn.trimmed();
}

void StreamSettingsWidget::on_pinnedPeerCertSha256Txt_textChanged(const QString &arg1)
{
    // OpenSSL separates the bytes by colons.
    const static QRegularExpression sha256List("^\\s*(([0-9a-fA-F]{2}:?){32}\\s*(,\\s*|$))*$");
    if (sha256List.match(arg1).hasMatch())
        BLACK(pinnedPeerCertSha256Txt);
    else
        RED(pinnedPeerCertSha256Txt);
    if (isLoading)
        return;
    stream.tlsSettings.pinnedPeerCertSha256 = arg1.trimmed();
    UpdateNotice();
}

void StreamSettingsWidget::on_verifyPeerCertByNameTxt_textEdited(const QString &arg1)
{
    stream.tlsSettings.verifyPeerCertByName = arg1.trimmed();
}

void StreamSettingsWidget::on_echConfigListTxt_textEdited(const QString &arg1)
{
    stream.tlsSettings.echConfigList = arg1.trimmed();
}

void StreamSettingsWidget::on_enableSessionResumptionCB_stateChanged(int arg1)
{
    stream.tlsSettings.enableSessionResumption = arg1 == Qt::Checked;
}

void StreamSettingsWidget::on_disableSystemRoot_stateChanged(int arg1)
{
    stream.tlsSettings.disableSystemRoot = arg1 == Qt::Checked;
}

void StreamSettingsWidget::on_realityServerNameTxt_textEdited(const QString &arg1)
{
    stream.realitySettings.serverName = arg1.trimmed();
}

void StreamSettingsWidget::on_realityFingerprintCB_currentTextChanged(const QString &arg1)
{
    if (!isLoading)
        stream.realitySettings.fingerprint = arg1.trimmed();
}

void StreamSettingsWidget::on_realityPublicKeyTxt_textChanged(const QString &arg1)
{
    // 32 bytes in unpadded base64url.
    const static QRegularExpression publicKey("^([A-Za-z0-9_-]{43})?$");
    if (publicKey.match(arg1.trimmed()).hasMatch())
        BLACK(realityPublicKeyTxt);
    else
        RED(realityPublicKeyTxt);
    stream.realitySettings.publicKey = arg1.trimmed();
}

void StreamSettingsWidget::on_realityShortIdTxt_textChanged(const QString &arg1)
{
    const static QRegularExpression shortId("^([0-9a-fA-F]{2}){0,8}$");
    if (shortId.match(arg1.trimmed()).hasMatch())
        BLACK(realityShortIdTxt);
    else
        RED(realityShortIdTxt);
    stream.realitySettings.shortId = arg1.trimmed();
}

void StreamSettingsWidget::on_realitySpiderXTxt_textEdited(const QString &arg1)
{
    stream.realitySettings.spiderX = arg1.trimmed();
}

void StreamSettingsWidget::on_realityMldsa65VerifyTxt_textEdited(const QString &arg1)
{
    stream.realitySettings.mldsa65Verify = arg1.trimmed();
}

void StreamSettingsWidget::on_grpcServiceNameTxt_textEdited(const QString &arg1)
{
    stream.grpcSettings.serviceName = arg1;
}

void StreamSettingsWidget::on_grpcAuthorityTxt_textEdited(const QString &arg1)
{
    stream.grpcSettings.authority = arg1.trimmed();
}

void StreamSettingsWidget::on_grpcModeCB_currentIndexChanged(int arg1)
{
    stream.grpcSettings.multiMode = grpcModeCB->itemText(arg1).toLower() == "multi";
}

void StreamSettingsWidget::on_wsEarlyDataSB_valueChanged(int arg1)
{
    if (isLoading)
        return;
    stream.wsSettings.maxEarlyData = arg1;
    // The only one which Xray supports.
    stream.wsSettings.earlyDataHeaderName = arg1 > 0 ? EARLY_DATA_HEADER_NAME : "";
}

void StreamSettingsWidget::on_tcpKeepAliveIntervalSpinBox_valueChanged(int arg1)
{
    stream.sockopt.tcpKeepAliveInterval = arg1;
}
