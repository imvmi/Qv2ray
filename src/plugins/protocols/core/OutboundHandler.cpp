#include "OutboundHandler.hpp"

#include "3rdparty/QJsonStruct/QJsonIO.hpp"

#include <QJsonDocument>
#include <QUrl>
#include <QUrlQuery>

using namespace Qv2rayPlugin;

const Qv2rayPlugin::OutboundInfoObject BuiltinSerializer::GetOutboundInfo(const QString &protocol, const QJsonObject &outbound) const
{
    OutboundInfoObject obj;
    obj[INFO_PROTOCOL] = protocol;
    if (protocol == "http")
    {
        const auto http = HttpServerObject::fromJson(outbound["servers"].toArray().first());
        obj[INFO_SERVER] = http.address;
        obj[INFO_PORT] = http.port;
    }
    else if (protocol == "socks")
    {
        const auto socks = SocksServerObject::fromJson(outbound["servers"].toArray().first());
        obj[INFO_SERVER] = socks.address;
        obj[INFO_PORT] = socks.port;
    }
    else if (protocol == "vmess")
    {
        const auto vmess = VMessServerObject::fromJson(outbound["vnext"].toArray().first());
        obj[INFO_SERVER] = vmess.address;
        obj[INFO_PORT] = vmess.port;
    }
    else if (protocol == "vless")
    {
        const auto vless = VLESSServerObject::fromJson(outbound["vnext"].toArray().first());
        obj[INFO_SERVER] = vless.address;
        obj[INFO_PORT] = vless.port;
    }
    else if (protocol == "shadowsocks")
    {
        const auto ss = ShadowSocksServerObject::fromJson(outbound["servers"].toArray().first());
        obj[INFO_SERVER] = ss.address;
        obj[INFO_PORT] = ss.port;
    }
    else if (protocol == "trojan")
    {
        obj[INFO_SERVER] = QJsonIO::GetValue(outbound, { "servers", 0, "address" }).toString();
        obj[INFO_PORT] = QJsonIO::GetValue(outbound, { "servers", 0, "port" }).toInt();
    }
    else if (protocol == "hysteria")
    {
        obj[INFO_SERVER] = outbound["address"].toString();
        obj[INFO_PORT] = outbound["port"].toInt();
    }
    return obj;
}

const void BuiltinSerializer::SetOutboundInfo(const QString &protocol, const Qv2rayPlugin::OutboundInfoObject &info, QJsonObject &outbound) const
{
    if ((QStringList{ "http", "socks", "shadowsocks", "trojan" }).contains(protocol))
    {
        QJsonIO::SetValue(outbound, info[INFO_SERVER].toString(), "servers", 0, "address");
        QJsonIO::SetValue(outbound, info[INFO_PORT].toInt(), "servers", 0, "port");
    }
    else if ((QStringList{ "vless", "vmess" }).contains(protocol))
    {
        QJsonIO::SetValue(outbound, info[INFO_SERVER].toString(), "vnext", 0, "address");
        QJsonIO::SetValue(outbound, info[INFO_PORT].toInt(), "vnext", 0, "port");
    }
    else if (protocol == "hysteria")
    {
        outbound["address"] = info[INFO_SERVER].toString();
        outbound["port"] = info[INFO_PORT].toInt();
    }
}

static QString SerializeHysteria2(const QString &alias, const QJsonObject &settings, const QJsonObject &stream)
{
    QUrl url;
    url.setScheme("hysteria2");
    url.setUserInfo(QUrl::toPercentEncoding(QJsonIO::GetValue(stream, { "hysteriaSettings", "auth" }).toString(), ":"), QUrl::StrictMode);
    url.setHost(settings["address"].toString());
    url.setPort(settings["port"].toInt());
    url.setPath("/");
    url.setFragment(alias, QUrl::DecodedMode);

    QUrlQuery query;
    const auto addItem = [&query](const QString &key, const QString &value) {
        if (!value.isEmpty())
            query.addQueryItem(key, QUrl::toPercentEncoding(value));
    };
    const auto tls = stream["tlsSettings"].toObject();
    addItem("sni", tls["serverName"].toString());
    addItem("pinSHA256", tls["pinnedPeerCertSha256"].toString());
    if (tls["allowInsecure"].toBool(false))
        addItem("insecure", "1");

    QString hopPorts;
    for (const auto mask : QJsonIO::GetValue(stream, { "finalmask", "udp" }).toArray())
    {
        const auto type = mask.toObject()["type"].toString();
        const auto maskSettings = mask.toObject()["settings"].toObject();
        if (type == "salamander")
        {
            addItem("obfs", type);
            addItem("obfs-password", maskSettings["password"].toString());
        }
        else if (type == "udphop")
            hopPorts = maskSettings["remotePorts"].toVariant().toString();
    }
    url.setQuery(query);

    auto link = url.toString(QUrl::FullyEncoded);
    // QUrl refuses a list of ports.
    if (!hopPorts.isEmpty())
    {
        const auto authority = url.authority(QUrl::FullyEncoded);
        auto newAuthority = authority;
        newAuthority.truncate(authority.lastIndexOf(':') + 1);
        link.replace(link.indexOf(authority), authority.length(), newAuthority + hopPorts);
    }
    return link;
}

const QString BuiltinSerializer::SerializeOutbound(const QString &protocol, const QString &alias, const QString &, const QJsonObject &obj,
                                                   const QJsonObject &objStream) const
{
    if (protocol == "http" || protocol == "socks")
    {
        QUrl url;
        url.setScheme(protocol);
        url.setHost(QJsonIO::GetValue(obj, { "servers", 0, "address" }).toString());
        url.setPort(QJsonIO::GetValue(obj, { "servers", 0, "port" }).toInt());
        if (QJsonIO::GetValue(obj, { "servers", 0 }).toObject().contains("users"))
        {
            url.setUserName(QJsonIO::GetValue(obj, { "servers", 0, "users", 0, "user" }).toString());
            url.setPassword(QJsonIO::GetValue(obj, { "servers", 0, "users", 0, "pass" }).toString());
        }
        return url.toString();
    }
    if (protocol == "hysteria")
        return SerializeHysteria2(alias, obj, objStream);
    if (protocol == "vless" || protocol == "trojan")
    {
        const auto isTrojan = protocol == "trojan";
        const auto serversKey = isTrojan ? "servers" : "vnext";
        QUrl url;
        url.setFragment(QUrl::toPercentEncoding(alias));
        url.setScheme(protocol);
        url.setHost(QJsonIO::GetValue(obj, { serversKey, 0, "address" }).toString());
        url.setPort(QJsonIO::GetValue(obj, { serversKey, 0, "port" }).toInt());
        if (isTrojan)
            url.setUserName(QJsonIO::GetValue(obj, { serversKey, 0, "password" }).toString(), QUrl::DecodedMode);
        else
            url.setUserName(QJsonIO::GetValue(obj, { serversKey, 0, "users", 0, "id" }).toString());

        QUrlQuery query;
        const auto addItem = [&query](const QString &key, const QString &value) {
            if (!value.isEmpty())
                query.addQueryItem(key, QUrl::toPercentEncoding(value));
        };
        const auto streamValue = [&objStream](const QString &object, const QString &field) {
            return QJsonIO::GetValue(objStream, { object, field });
        };
        const auto joinArray = [](const QJsonValue &value) {
            QStringList list;
            for (const auto item : value.toArray())
                if (const auto string = item.toString(); !string.isEmpty())
                    list << string;
            return list.join(",");
        };
        const auto addJson = [&addItem](const QString &key, const QJsonValue &value) {
            if (const auto object = value.toObject(); !object.isEmpty())
                addItem(key, QJsonDocument(object).toJson(QJsonDocument::Compact));
        };

        // -------- COMMON INFORMATION --------
        const auto encryption = QJsonIO::GetValue(obj, { "vnext", 0, "users", 0, "encryption" }).toString("none");
        if (encryption != "none")
            addItem("encryption", encryption);
        addItem("flow", QJsonIO::GetValue(obj, { "vnext", 0, "users", 0, "flow" }).toString());

        auto network = objStream["network"].toString("tcp");
        if (network == "raw")
            network = "tcp";
        else if (network == "splithttp")
            network = "xhttp";
        if (network != "tcp")
            addItem("type", network);

        const auto security = objStream["security"].toString("none");
        // Trojan links use TLS by default.
        if (security != "none" || isTrojan)
            addItem("security", security);

        // -------- TRANSPORT RELATED --------
        if (network == "tcp")
        {
            const auto header = streamValue("tcpSettings", "header").toObject();
            if (header["type"].toString() == "http")
            {
                addItem("headerType", "http");
                addItem("path", joinArray(QJsonIO::GetValue(header, { "request", "path" })));
                addItem("host", joinArray(QJsonIO::GetValue(header, { "request", "headers", "Host" })));
            }
        }
        else if (network == "kcp")
        {
            addItem("seed", streamValue("kcpSettings", "seed").toString());
            const auto headerType = QJsonIO::GetValue(objStream, { "kcpSettings", "header", "type" }).toString("none");
            if (headerType != "none")
                addItem("headerType", headerType);
        }
        else if (network == "ws")
        {
            addItem("path", streamValue("wsSettings", "path").toString("/"));
            const auto host = QJsonIO::GetValue(objStream, { "wsSettings", "headers", "Host" }).toString();
            addItem("host", host.isEmpty() ? streamValue("wsSettings", "host").toString() : host);
        }
        else if (network == "httpupgrade")
        {
            addItem("path", streamValue("httpupgradeSettings", "path").toString("/"));
            addItem("host", streamValue("httpupgradeSettings", "host").toString());
        }
        else if (network == "xhttp")
        {
            addItem("path", streamValue("xhttpSettings", "path").toString("/"));
            addItem("host", streamValue("xhttpSettings", "host").toString());
            addItem("mode", streamValue("xhttpSettings", "mode").toString());
            addJson("extra", streamValue("xhttpSettings", "extra"));
        }
        else if (network == "grpc")
        {
            addItem("serviceName", streamValue("grpcSettings", "serviceName").toString());
            addItem("authority", streamValue("grpcSettings", "authority").toString());
            if (streamValue("grpcSettings", "multiMode").toBool(false))
                addItem("mode", "multi");
        }
        addJson("fm", objStream["finalmask"]);

        // -------- SECURITY RELATED --------
        if (security == "tls")
        {
            addItem("sni", streamValue("tlsSettings", "serverName").toString());
            addItem("fp", streamValue("tlsSettings", "fingerprint").toString());
            addItem("alpn", joinArray(streamValue("tlsSettings", "alpn")));
            addItem("pcs", streamValue("tlsSettings", "pinnedPeerCertSha256").toString());
            addItem("vcn", streamValue("tlsSettings", "verifyPeerCertByName").toString());
            addItem("ech", streamValue("tlsSettings", "echConfigList").toString());
            if (isTrojan && streamValue("tlsSettings", "allowInsecure").toBool(false))
                addItem("allowInsecure", "1");
        }
        else if (security == "reality")
        {
            // Xray also accepts the newer name "password" for the public key.
            const auto password = streamValue("realitySettings", "password").toString();
            addItem("sni", streamValue("realitySettings", "serverName").toString());
            addItem("fp", streamValue("realitySettings", "fingerprint").toString("chrome"));
            addItem("pbk", password.isEmpty() ? streamValue("realitySettings", "publicKey").toString() : password);
            addItem("sid", streamValue("realitySettings", "shortId").toString());
            addItem("spx", streamValue("realitySettings", "spiderX").toString());
            addItem("pqv", streamValue("realitySettings", "mldsa65Verify").toString());
        }

        // ======== END OF QUERY ========
        url.setQuery(query);
        return url.toString(QUrl::FullyEncoded);
    }
    return "(Unsupported)";
}

const QPair<QString, QJsonObject> BuiltinSerializer::DeserializeOutbound(const QString &link, QString *alias, QString *errorMessage) const
{
    if (link.startsWith("http://") || link.startsWith("socks://"))
    {
        const QUrl url = link;
        QJsonObject root;
        QJsonIO::SetValue(root, url.host(), "servers", 0, "address");
        QJsonIO::SetValue(root, url.port(), "servers", 0, "port");
        if (!url.userName().isEmpty())
        {
            QJsonIO::SetValue(root, url.userName(), "servers", 0, "users", 0, "user");
        }
        if (!url.password().isEmpty())
        {
            QJsonIO::SetValue(root, url.password(), "servers", 0, "users", 0, "pass");
        }
        return { url.scheme(), root };
    }
    return {};
}

const QList<QString> BuiltinSerializer::SupportedLinkPrefixes() const
{
    return { "http", "socks" };
}
