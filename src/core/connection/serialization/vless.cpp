#include "core/CoreUtils.hpp"
#include "core/connection/Generation.hpp"
#include "core/connection/Serialization.hpp"
#include "utils/QvHelpers.hpp"

#define QV_MODULE_NAME "VLESSImporter"

namespace Qv2ray::core::connection
{
    // Trojan links have the same format as the VLESS ones, except for the credentials.
    namespace serialization
    {
        static CONFIGROOT DeserializeLink(const QString &str, const QString &protocol, QString *alias, QString *errMessage)
        {
            const auto isTrojan = protocol == "trojan";

            // parse url
            QUrl url(str);
            if (!url.isValid())
            {
                *errMessage = QObject::tr("link parse failed: %1").arg(url.errorString());
                return CONFIGROOT();
            }

            // fetch host
            const auto hostRaw = url.host();
            if (hostRaw.isEmpty())
            {
                *errMessage = QObject::tr("empty host");
                return CONFIGROOT();
            }
            const auto host = (hostRaw.startsWith('[') && hostRaw.endsWith(']')) ? hostRaw.mid(1, hostRaw.length() - 2) : hostRaw;

            // fetch port
            const auto port = url.port();
            if (port == -1)
            {
                *errMessage = QObject::tr("missing port");
                return CONFIGROOT();
            }

            // fetch remarks
            const auto remarks = url.fragment();
            if (!remarks.isEmpty())
            {
                *alias = remarks;
            }

            // fetch uuid or password
            const auto credential = QUrl::fromPercentEncoding(url.userInfo(QUrl::FullyEncoded).toUtf8());
            if (credential.isEmpty())
            {
                *errMessage = isTrojan ? QObject::tr("missing password") : QObject::tr("missing uuid");
                return CONFIGROOT();
            }

            // initialize QJsonObject with basic info
            QJsonObject outbound;
            QJsonObject stream;

            const auto serversKey = isTrojan ? "servers" : "vnext";
            QJsonIO::SetValue(outbound, protocol, "protocol");
            QJsonIO::SetValue(outbound, host, { "settings", serversKey, 0, "address" });
            QJsonIO::SetValue(outbound, port, { "settings", serversKey, 0, "port" });
            if (isTrojan)
                QJsonIO::SetValue(outbound, credential, { "settings", serversKey, 0, "password" });
            else
                QJsonIO::SetValue(outbound, credential, { "settings", serversKey, 0, "users", 0, "id" });

            // parse query
            QUrlQuery query(url.query());

            const auto getValue = [&query](const QString &key, const QString &defaultValue = "") {
                const auto value = query.queryItemValue(key, QUrl::FullyDecoded);
                return value.isEmpty() ? defaultValue : value;
            };
            // Set a value only when the link contains it.
            const auto setIfPresent = [&](const QString &key, const QString &object, const QString &field) {
                if (const auto value = getValue(key); !value.isEmpty())
                    QJsonIO::SetValue(stream, value, { object, field });
            };
            const auto setJsonIfPresent = [&](const QString &key, const auto &setter) {
                const auto value = getValue(key);
                if (value.isEmpty())
                    return true;
                const auto json = JsonFromString(value);
                if (json.isEmpty())
                    return false;
                setter(json);
                return true;
            };

            // handle type
            const auto type = NormalizeTransportName(getValue("type", "tcp"));
            if (IsRemovedTransport(type))
            {
                *errMessage = QObject::tr("Xray no longer supports the \"%1\" transport").arg(type);
                return CONFIGROOT();
            }
            if (type != "tcp")
                QJsonIO::SetValue(stream, type, "network");

            // handle encryption
            if (!isTrojan)
                QJsonIO::SetValue(outbound, getValue("encryption", "none"), { "settings", "vnext", 0, "users", 0, "encryption" });

            // handle flow
            const auto flow = getValue("flow");
            const auto security = getValue("security", isTrojan ? "tls" : "none");
            if (security == "xtls" || (isTrojan && !flow.isEmpty()) || (!flow.isEmpty() && !flow.startsWith("xtls-rprx-vision")))
            {
                *errMessage = QObject::tr("Xray no longer supports legacy XTLS");
                return CONFIGROOT();
            }
            if (!flow.isEmpty())
                QJsonIO::SetValue(outbound, flow, { "settings", "vnext", 0, "users", 0, "flow" });

            // type-wise settings
            if (type == "tcp")
            {
                if (getValue("headerType", "none") == "http")
                {
                    QJsonIO::SetValue(stream, "http", { "tcpSettings", "header", "type" });
                    const auto paths = QJsonArray::fromStringList(getValue("path", "/").split(","));
                    QJsonIO::SetValue(stream, paths, { "tcpSettings", "header", "request", "path" });
                    if (const auto hosts = getValue("host"); !hosts.isEmpty())
                        QJsonIO::SetValue(stream, QJsonArray::fromStringList(hosts.split(",")),
                                          { "tcpSettings", "header", "request", "headers", "Host" });
                }
            }
            else if (type == "kcp")
            {
                setIfPresent("seed", "kcpSettings", "seed");
                const auto headerType = getValue("headerType", "none");
                if (headerType != "none")
                    QJsonIO::SetValue(stream, headerType, { "kcpSettings", "header", "type" });
            }
            else if (type == "ws")
            {
                setIfPresent("path", "wsSettings", "path");
                if (const auto host = getValue("host"); !host.isEmpty())
                    QJsonIO::SetValue(stream, host, { "wsSettings", "headers", "Host" });
            }
            else if (type == "httpupgrade")
            {
                setIfPresent("path", "httpupgradeSettings", "path");
                setIfPresent("host", "httpupgradeSettings", "host");
            }
            else if (type == "xhttp")
            {
                setIfPresent("path", "xhttpSettings", "path");
                setIfPresent("host", "xhttpSettings", "host");
                setIfPresent("mode", "xhttpSettings", "mode");
                if (!setJsonIfPresent("extra", [&](const QJsonObject &json) { QJsonIO::SetValue(stream, json, { "xhttpSettings", "extra" }); }))
                {
                    *errMessage = QObject::tr("invalid JSON in \"%1\"").arg("extra");
                    return CONFIGROOT();
                }
            }
            else if (type == "grpc")
            {
                setIfPresent("serviceName", "grpcSettings", "serviceName");
                setIfPresent("authority", "grpcSettings", "authority");
                if (getValue("mode") == "multi")
                    QJsonIO::SetValue(stream, true, { "grpcSettings", "multiMode" });
            }

            if (!setJsonIfPresent("fm", [&](const QJsonObject &json) { QJsonIO::SetValue(stream, json, "finalmask"); }))
            {
                *errMessage = QObject::tr("invalid JSON in \"%1\"").arg("fm");
                return CONFIGROOT();
            }

            // security-wise settings
            if (security != "none")
                QJsonIO::SetValue(stream, security, "security");

            if (security == "reality")
            {
                if (getValue("pbk").isEmpty())
                {
                    *errMessage = QObject::tr("missing REALITY public key");
                    return CONFIGROOT();
                }
                QJsonIO::SetValue(stream, getValue("fp", "chrome"), { "realitySettings", "fingerprint" });
                setIfPresent("sni", "realitySettings", "serverName");
                setIfPresent("pbk", "realitySettings", "publicKey");
                setIfPresent("sid", "realitySettings", "shortId");
                setIfPresent("spx", "realitySettings", "spiderX");
                setIfPresent("pqv", "realitySettings", "mldsa65Verify");
            }
            else if (security == "tls")
            {
                // Some Trojan links use the older name.
                if (isTrojan)
                    setIfPresent("peer", "tlsSettings", "serverName");
                setIfPresent("sni", "tlsSettings", "serverName");
                // Not supported by Xray, but the editor tells users what to do instead.
                if (isTrojan && QStringList{ "1", "true" }.contains(getValue("allowInsecure", getValue("insecure"))))
                    QJsonIO::SetValue(stream, true, { "tlsSettings", "allowInsecure" });
                setIfPresent("fp", "tlsSettings", "fingerprint");
                setIfPresent("pcs", "tlsSettings", "pinnedPeerCertSha256");
                setIfPresent("vcn", "tlsSettings", "verifyPeerCertByName");
                setIfPresent("ech", "tlsSettings", "echConfigList");
                if (const auto alpn = getValue("alpn"); !alpn.isEmpty())
                    QJsonIO::SetValue(stream, QJsonArray::fromStringList(alpn.split(",")), { "tlsSettings", "alpn" });
            }

            // assembling config
            CONFIGROOT root;
            outbound["streamSettings"] = stream;
            root["outbounds"] = QJsonArray{ outbound };

            // return
            return root;
        }

        CONFIGROOT vless::Deserialize(const QString &str, QString *alias, QString *errMessage)
        {
            if (!str.startsWith("vless://"))
            {
                *errMessage = QObject::tr("VLESS link should start with vless://");
                return CONFIGROOT();
            }
            return DeserializeLink(str, "vless", alias, errMessage);
        }

        CONFIGROOT trojan::Deserialize(const QString &str, QString *alias, QString *errMessage)
        {
            if (!str.startsWith("trojan://"))
            {
                *errMessage = QObject::tr("Trojan link should start with trojan://");
                return CONFIGROOT();
            }
            return DeserializeLink(str, "trojan", alias, errMessage);
        }
    } // namespace serialization
} // namespace Qv2ray::core::connection
