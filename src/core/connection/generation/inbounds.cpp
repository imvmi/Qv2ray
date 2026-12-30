#include "core/connection/Generation.hpp"

#define QV_MODULE_NAME "InboundGenerator"

namespace Qv2ray::core::connection::generation::inbounds
{
    INBOUNDSETTING GenerateDokodemoIN(const QString &address, int port, const QString &network, bool followRedirect)
    {
        INBOUNDSETTING root;
        JADD(address, port, network, followRedirect)
        return root;
    }

    INBOUNDSETTING GenerateHTTPIN(bool enableAuth, const QList<AccountObject> &_accounts, bool allowTransparent)
    {
        INBOUNDSETTING root;
        QJsonArray accounts;

        for (const auto &account : _accounts)
        {
            if (account.user.isEmpty() && account.pass.isEmpty())
                continue;
            accounts.append(account.toJson());
        }

        if (enableAuth && !accounts.isEmpty())
            JADD(accounts)

        JADD(allowTransparent)
        return root;
    }

    INBOUNDSETTING GenerateSocksIN(const QString &auth, const QList<AccountObject> &_accounts, bool udp, const QString &ip)
    {
        INBOUNDSETTING root;
        QJsonArray accounts;
        for (const auto &acc : _accounts)
        {
            if (acc.user.isEmpty() && acc.pass.isEmpty())
                continue;
            accounts.append(acc.toJson());
        }

        if (!accounts.isEmpty())
            JADD(accounts)

        if (udp)
        {
            JADD(auth, udp, ip)
        }
        else
        {
            JADD(auth)
        }
        return root;
    }

    INBOUND GenerateInboundEntry(const QString &tag, const QString &protocol, const QString &listen, int port, const INBOUNDSETTING &settings,
                                 const QJsonObject &sniffing)
    {
        INBOUND root;
        JADD(listen, port, protocol, settings, tag, sniffing)
        return root;
    }

    QJsonObject GenerateSniffingObject(bool enabled, QList<QString> destOverride, bool metadataOnly, bool routeOnly)
    {
        QJsonObject root;
        QStringList list;
        const auto size = destOverride.size();
        if (!enabled)
            return root;

        root.insert("enabled", enabled);
        root["metadataOnly"] = metadataOnly;
        if (routeOnly)
            root["routeOnly"] = routeOnly;

        if (!destOverride.isEmpty())
        {
            for (auto i = 0; i < size; ++i)
                list << destOverride.at(i);
            root.insert("destOverride", QJsonArray::fromStringList(list));
        }
        return root;
    }

    INBOUNDS GenerateDefaultInbounds()
    {
#define INCONF GlobalConfig.inboundConfig
        INBOUNDS inboundsList;

        // HTTP Inbound
        if (GlobalConfig.inboundConfig.useHTTP)
        {
            const auto httpInSettings = GenerateHTTPIN(INCONF.httpSettings.useAuth, { INCONF.httpSettings.account });
            const auto httpSniffingObject = GenerateSniffingObject(INCONF.httpSettings.sniffing,     //
                                                                   INCONF.httpSettings.destOverride, //
                                                                   INCONF.httpSettings.metadataOnly, //
                                                                   INCONF.httpSettings.routeOnly);
            const auto httpInboundObject = GenerateInboundEntry("http_IN", "http",        //
                                                                INCONF.listenip,          //
                                                                INCONF.httpSettings.port, //
                                                                httpInSettings,           //
                                                                httpSniffingObject);
            inboundsList.append(httpInboundObject);
        }

        // SOCKS Inbound
        if (INCONF.useSocks)
        {
            const auto socksInSettings = GenerateSocksIN(INCONF.socksSettings.useAuth ? "password" : "noauth", //
                                                         { INCONF.socksSettings.account },                     //
                                                         INCONF.socksSettings.enableUDP,                       //
                                                         INCONF.socksSettings.localIP);
            const auto socksSniffingObject = GenerateSniffingObject(INCONF.socksSettings.sniffing,     //
                                                                    INCONF.socksSettings.destOverride, //
                                                                    INCONF.socksSettings.metadataOnly, //
                                                                    INCONF.socksSettings.routeOnly);
            const auto socksInboundObject = GenerateInboundEntry("socks_IN", "socks",       //
                                                                 INCONF.listenip,           //
                                                                 INCONF.socksSettings.port, //
                                                                 socksInSettings,           //
                                                                 socksSniffingObject);
            inboundsList.append(socksInboundObject);
        }

        // TPROXY
        if (INCONF.useTPROXY)
        {
            QList<QString> networks;
            if (INCONF.tProxySettings.hasTCP)
                networks << "tcp";
            if (INCONF.tProxySettings.hasUDP)
                networks << "udp";
            const auto tproxy_network = networks.join(",");
            const auto tProxySettings = GenerateDokodemoIN("", 0, tproxy_network, true);
            const auto tproxySniffingObject = GenerateSniffingObject(INCONF.tProxySettings.sniffing,     //
                                                                     INCONF.tProxySettings.destOverride, //
                                                                     INCONF.tProxySettings.metadataOnly, //
                                                                     INCONF.tProxySettings.routeOnly);
            // tProxy IPv4 Settings
            {
                LOG("Processing tProxy IPv4 inbound");
                auto tProxyIn = GenerateInboundEntry("tproxy_IN", "dokodemo-door",   //
                                                     INCONF.tProxySettings.tProxyIP, //
                                                     INCONF.tProxySettings.port,     //
                                                     tProxySettings,                 //
                                                     tproxySniffingObject);
                tProxyIn.insert("streamSettings", QJsonObject{ { "sockopt", QJsonObject{ { "tproxy", INCONF.tProxySettings.mode } } } });
                inboundsList.append(tProxyIn);
            }
            if (!INCONF.tProxySettings.tProxyV6IP.isEmpty())
            {
                LOG("Processing tProxy IPv6 inbound");
                auto tProxyIn = GenerateInboundEntry("tproxy_IN_V6", "dokodemo-door",  //
                                                     INCONF.tProxySettings.tProxyV6IP, //
                                                     INCONF.tProxySettings.port,       //
                                                     tProxySettings,                   //
                                                     tproxySniffingObject);
                tProxyIn.insert("streamSettings", QJsonObject{ { "sockopt", QJsonObject{ { "tproxy", INCONF.tProxySettings.mode } } } });
                inboundsList.append(tProxyIn);
            }
        }

#undef INCONF
        return inboundsList;
    }
} // namespace Qv2ray::core::connection::generation::inbounds
