#include "core/connection/Generation.hpp"
#include "utils/QvHelpers.hpp"

#define QV_MODULE_NAME "ConfigFilters"

namespace Qv2ray::core::connection::generation::filters
{
    void OutboundMarkSettingFilter(CONFIGROOT &root, const int mark)
    {
        for (auto i = 0; i < root["outbounds"].toArray().count(); i++)
        {
            QJsonIO::SetValue(root, mark, "outbounds", i, "streamSettings", "sockopt", "mark");
        }
    }

    void RemoveEmptyMuxFilter(CONFIGROOT &root)
    {
        for (auto i = 0; i < root["outbounds"].toArray().count(); i++)
        {
            if (!QJsonIO::GetValue(root, "outbounds", i, "mux", "enabled").toBool(false))
            {
                QJsonIO::SetValue(root, QJsonIO::Undefined, "outbounds", i, "mux");
            }
        }
    }

    void DNSInterceptFilter(CONFIGROOT &root, const bool have_tproxy, const bool have_tproxy_v6, const bool have_socks)
    {
        // Static DNS Objects
        static const QJsonObject dnsOutboundObj{ { "protocol", "dns" }, { "tag", "dns-out" } };

        QJsonArray dnsRouteInTag;

        if (have_tproxy)
            dnsRouteInTag.append("tproxy_IN");
        if (have_tproxy_v6)
            dnsRouteInTag.append("tproxy_IN_V6");
        if (have_socks)
            dnsRouteInTag.append("socks_IN");

        // If no UDP inbound, then DNS outbound is useless.
        if (dnsRouteInTag.isEmpty())
            return;

        const QJsonObject dnsRoutingRuleObj{ { "outboundTag", "dns-out" }, { "port", "53" }, { "type", "field" }, { "inboundTag", dnsRouteInTag } };

        // DNS Outbound
        QJsonIO::SetValue(root, dnsOutboundObj, "outbounds", root["outbounds"].toArray().count());
        // DNS Route
        auto _rules = QJsonIO::GetValue(root, "routing", "rules").toArray();
        _rules.prepend(dnsRoutingRuleObj);
        QJsonIO::SetValue(root, _rules, "routing", "rules");
    }

    void BypassBTFilter(CONFIGROOT &root)
    {
        static const QJsonObject bypassBTRuleObj{ { "protocol", QJsonArray{ "bittorrent" } },
                                                  { "outboundTag", OUTBOUND_TAG_DIRECT },
                                                  { "type", "field" } };
        auto _rules = QJsonIO::GetValue(root, "routing", "rules").toArray();
        _rules.prepend(bypassBTRuleObj);
        QJsonIO::SetValue(root, _rules, "routing", "rules");
    }

    // { "vnext": [ { "address", "port", "users": [ { "id", ... } ] } ] }  -->  { "address", "port", "id", ... }
    static void FlattenServerSettings(QJsonObject &settings, const QString &key)
    {
        if (!settings.contains(key))
            return;
        const auto servers = settings.take(key).toArray();
        if (servers.isEmpty())
            return;
        if (servers.count() > 1)
            LOG("Xray supports only one server in an outbound, ignored all but the first one.");
        auto server = servers.first().toObject();
        const auto user = server.take("users").toArray().first().toObject();
        for (const auto &object : { server, user })
            for (auto it = object.begin(); it != object.end(); it++)
                settings[it.key()] = it.value();
    }

    // The obfuscation of mKCP has been moved to "finalmask", including the one which used to be always enabled.
    static void ConvertKCPObfuscation(QJsonObject &stream)
    {
        auto kcp = stream.value("kcpSettings").toObject();
        const auto seed = kcp.take("seed").toString();
        auto header = kcp.take("header").toObject()["type"].toString();
        stream["kcpSettings"] = kcp;

        auto finalmask = stream.value("finalmask").toObject();
        if (finalmask.contains("udp"))
            return;

        const auto type = QStringLiteral("mkcp-legacy");
        // The first one is the innermost.
        QJsonArray masks{ QJsonObject{ { "type", type }, { "settings", seed.isEmpty() ? QJsonObject{} : QJsonObject{ { "value", seed } } } } };
        if (header == "wechat-video")
            header = "wechat";
        if (!header.isEmpty() && header != "none")
            masks << QJsonObject{ { "type", type }, { "settings", QJsonObject{ { "header", header } } } };
        finalmask["udp"] = masks;
        stream["finalmask"] = finalmask;
    }

    static void ConvertWebSocketEarlyData(QJsonObject &stream)
    {
        auto ws = stream.value("wsSettings").toObject();
        const auto maxEarlyData = ws.take("maxEarlyData").toInt();
        const auto headerName = ws.take("earlyDataHeaderName").toString();
        ws.remove("useBrowserForwarding");

        // Xray always uses this header.
        if (maxEarlyData > 0 && headerName.toLower() == "sec-websocket-protocol")
        {
            auto path = ws.value("path").toString("/");
            const static QRegularExpression hasEarlyData("[?&]ed=");
            if (!path.contains(hasEarlyData))
                path += (path.contains('?') ? "&ed=" : "?ed=") + QString::number(maxEarlyData);
            ws["path"] = path;
        }
        stream["wsSettings"] = ws;
    }

    void XrayCompatibilityFilter(CONFIGROOT &root)
    {
        QJsonArray outbounds;
        for (const auto &value : root["outbounds"].toArray())
        {
            auto outbound = value.toObject();
            const auto protocol = outbound.value("protocol").toString();
            auto stream = outbound.value("streamSettings").toObject();

            if (outbound.contains("settings"))
            {
                auto settings = outbound.value("settings").toObject();
                if (protocol == "vmess" || protocol == "vless")
                    FlattenServerSettings(settings, "vnext");
                else if (QStringList{ "shadowsocks", "socks", "http", "trojan" }.contains(protocol))
                    FlattenServerSettings(settings, "servers");
                outbound["settings"] = settings;
            }

            if (outbound.contains("proxySettings"))
            {
                const auto tag = outbound.take("proxySettings").toObject()["tag"].toString();
                if (!tag.isEmpty())
                {
                    auto sockopt = stream.value("sockopt").toObject();
                    sockopt["dialerProxy"] = tag;
                    stream["sockopt"] = sockopt;
                }
            }

            if (stream.contains("tlsSettings"))
            {
                auto tls = stream.value("tlsSettings").toObject();
                // The certificate will be verified as usual.
                if (tls.take("allowInsecure").toBool(false))
                    LOG("Xray doesn't support allowInsecure anymore, ignored it for outbound:", outbound.value("tag").toString());
                stream["tlsSettings"] = tls;
            }

            const auto network = NormalizeTransportName(stream.value("network").toString());
            if (network == "kcp")
                ConvertKCPObfuscation(stream);
            else if (network == "ws")
                ConvertWebSocketEarlyData(stream);

            if (!stream.isEmpty())
                outbound["streamSettings"] = stream;
            outbounds << outbound;
        }
        root["outbounds"] = outbounds;
    }

    void NestServerSettingsFilter(CONFIGROOT &root)
    {
        if (!root.contains("outbounds"))
            return;
        const static QStringList serverKeys{ "address", "port", "method", "password" };
        const static QStringList userKeys{ "id", "encryption", "flow", "security", "alterId", "experiments", "user", "pass", "level", "email" };
        QJsonArray outbounds;
        for (const auto &value : root["outbounds"].toArray())
        {
            auto outbound = value.toObject();
            const auto protocol = outbound.value("protocol").toString();
            const auto hasUsersInVnext = protocol == "vmess" || protocol == "vless";
            const auto hasPasswordInServer = protocol == "shadowsocks" || protocol == "trojan";
            auto settings = outbound.value("settings").toObject();

            if ((hasUsersInVnext || hasPasswordInServer || protocol == "socks" || protocol == "http") && settings.contains("address"))
            {
                QJsonObject server, user;
                for (const auto &key : settings.keys())
                {
                    if (serverKeys.contains(key))
                        server[key] = settings.take(key);
                    else if (userKeys.contains(key))
                        (hasPasswordInServer ? server : user)[key] = settings.take(key);
                }
                if (!user.isEmpty())
                    server["users"] = QJsonArray{ user };
                settings[hasUsersInVnext ? "vnext" : "servers"] = QJsonArray{ server };
                outbound["settings"] = settings;
            }
            outbounds << outbound;
        }
        root["outbounds"] = outbounds;
    }

    void FillupTagsFilter(CONFIGROOT &root, const QString &subKey)
    {
        for (auto i = 0; i < root[subKey].toArray().count(); i++)
        {
            if (QJsonIO::GetValue(root, subKey, i, "tag").toString().isEmpty())
            {
                const auto tag = GenerateRandomString(8);
                QJsonIO::SetValue(root, tag, subKey, i, "tag");
            }
        }
    }

} // namespace Qv2ray::core::connection::generation::filters
