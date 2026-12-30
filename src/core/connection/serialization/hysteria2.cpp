#include "core/connection/Generation.hpp"
#include "core/connection/Serialization.hpp"
#include "utils/QvHelpers.hpp"

#include <QUrlQuery>

#define QV_MODULE_NAME "Hysteria2Importer"

namespace Qv2ray::core::connection::serialization::hysteria2
{
    // https://v2.hysteria.network/docs/developers/URI-Scheme/
    CONFIGROOT Deserialize(const QString &str, QString *alias, QString *errMessage)
    {
        const static QRegularExpression scheme("^(hysteria2|hy2)://", QRegularExpression::CaseInsensitiveOption);
        if (!str.contains(scheme))
        {
            *errMessage = QObject::tr("Hysteria2 link should start with hysteria2:// or hy2://");
            return CONFIGROOT();
        }

        // The port can be a list with ranges, which QUrl refuses.
        auto link = str;
        QString hopPorts;
        const static QRegularExpression portList("^([a-zA-Z0-9]+://[^/?#]*:)(\\d+)([-,][\\d,-]+)(?=[/?#]|$)");
        if (const auto match = portList.match(link); match.hasMatch())
        {
            hopPorts = match.captured(2) + match.captured(3);
            link.replace(match.capturedStart(), match.capturedLength(), match.captured(1) + match.captured(2));
        }

        const QUrl url(link);
        if (!url.isValid())
        {
            *errMessage = QObject::tr("link parse failed: %1").arg(url.errorString());
            return CONFIGROOT();
        }
        if (url.host().isEmpty())
        {
            *errMessage = QObject::tr("empty host");
            return CONFIGROOT();
        }
        if (const auto remarks = url.fragment(QUrl::FullyDecoded); !remarks.isEmpty())
            *alias = remarks;

        const QUrlQuery query(url.query(QUrl::FullyEncoded));
        const auto getValue = [&query](const QString &key) { return query.queryItemValue(key, QUrl::FullyDecoded); };
        const auto setIfNotEmpty = [](QJsonObject &object, const QString &key, const QString &value) {
            if (!value.isEmpty())
                object[key] = value;
        };

        QJsonObject tls{ { "alpn", QJsonArray{ "h3" } } };
        setIfNotEmpty(tls, "serverName", getValue("sni"));
        setIfNotEmpty(tls, "pinnedPeerCertSha256", getValue("pinSHA256"));
        // Not supported by Xray, but the editor tells users what to do instead.
        if (QStringList{ "1", "true" }.contains(getValue("insecure")))
            tls["allowInsecure"] = true;

        QJsonObject hysteria{ { "version", 2 } };
        setIfNotEmpty(hysteria, "auth", QUrl::fromPercentEncoding(url.userInfo(QUrl::FullyEncoded).toUtf8()));

        QJsonObject stream{ { "network", "hysteria" }, { "security", "tls" }, { "tlsSettings", tls }, { "hysteriaSettings", hysteria } };

        QJsonArray masks;
        if (const auto obfs = getValue("obfs"); obfs == "salamander")
        {
            masks << QJsonObject{ { "type", "salamander" }, { "settings", QJsonObject{ { "password", getValue("obfs-password") } } } };
        }
        else if (!obfs.isEmpty() && obfs != "none")
        {
            *errMessage = QObject::tr("unsupported obfuscation: %1").arg(obfs);
            return CONFIGROOT();
        }
        // Used by some other clients.
        if (hopPorts.isEmpty())
            hopPorts = getValue("mport");
        // Xray requires port hopping to be the last mask.
        if (!hopPorts.isEmpty())
            masks << QJsonObject{ { "type", "udphop" }, //
                                  { "settings", QJsonObject{ { "mode", "intervalRemote" }, { "remotePorts", hopPorts } } } };
        if (!masks.isEmpty())
            stream["finalmask"] = QJsonObject{ { "udp", masks } };

        const QJsonObject settings{ { "version", 2 }, { "address", url.host() }, { "port", url.port(443) } };
        CONFIGROOT root;
        root["outbounds"] = QJsonArray{ QJsonObject{ { "protocol", "hysteria" }, { "settings", settings }, { "streamSettings", stream } } };
        return root;
    }
} // namespace Qv2ray::core::connection::serialization::hysteria2
