#pragma once
#include "3rdparty/QJsonStruct/QJsonIO.hpp"
#include "3rdparty/QJsonStruct/QJsonStruct.hpp"

#include <QList>
#include <QMap>
#include <QString>

namespace Qv2ray::base::objects
{
    // Applies the difference between two versions of the known settings to "target", and keeps the ones which Qv2ray has no option for.
    inline QJsonObject ApplyJsonChanges(QJsonObject target, const QJsonObject &before, const QJsonObject &after)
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
                const auto object = ApplyJsonChanges(target.value(key).toObject(), before[key].toObject(), after[key].toObject());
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

    struct DNSObject
    {
        struct DNSServerObject
        {
            bool QV2RAY_DNS_IS_COMPLEX_DNS;
            QString address;
            int port;
            QList<QString> domains;
            QList<QString> expectIPs;
            bool skipFallback = false;
            // Fields which Qv2ray has no option for.
            QJsonObject others;
            DNSServerObject() : QV2RAY_DNS_IS_COMPLEX_DNS(false), port(53){};
            DNSServerObject(const QString &_address) : DNSServerObject()
            {
                address = _address;
            };

            friend bool operator==(const DNSServerObject &left, const DNSServerObject &right)
            {
                return left.QV2RAY_DNS_IS_COMPLEX_DNS == right.QV2RAY_DNS_IS_COMPLEX_DNS && //
                       left.address == right.address &&                                     //
                       left.port == right.port &&                                           //
                       left.domains == right.domains &&                                     //
                       left.expectIPs == right.expectIPs &&                                 //
                       left.skipFallback == right.skipFallback &&                           //
                       left.others == right.others;
            }
            friend bool operator!=(const DNSServerObject &left, const DNSServerObject &right)
            {
                return !(left == right);
            }
            void loadJson(const QJsonValue &___json_object_)
            {
                DNSServerObject ___qjsonstruct_default_check;
                // Hack to convert simple DNS settings to complex format.
                if (___json_object_.isString())
                {
                    address = ___json_object_.toString();
                    QV2RAY_DNS_IS_COMPLEX_DNS = false;
                    return;
                }
                FOREACH_CALL_FUNC(___DESERIALIZE_FROM_JSON_EXTRACT_B_F,
                                  F(QV2RAY_DNS_IS_COMPLEX_DNS, address, port, domains, expectIPs, skipFallback));
                others = ___json_object_.toObject();
                // The newer name in Xray.
                if (expectIPs.isEmpty())
                    for (const auto &ip : others.take("expectedIPs").toArray())
                        expectIPs << ip.toString();
                for (const auto &key : { "QV2RAY_DNS_IS_COMPLEX_DNS", "address", "port", "domains", "expectIPs", "skipFallback" })
                    others.remove(key);
                // Servers from an imported config don't have this flag.
                if (!___json_object_.toObject().contains("QV2RAY_DNS_IS_COMPLEX_DNS"))
                    QV2RAY_DNS_IS_COMPLEX_DNS = port != 53 || !domains.isEmpty() || !expectIPs.isEmpty() || skipFallback || !others.isEmpty();
            }
            [[nodiscard]] static auto fromJson(const QJsonValue &___json_object_)
            {
                DNSServerObject _t;
                _t.loadJson(___json_object_);
                return _t;
            }
            [[nodiscard]] const QJsonObject toJson() const
            {
                QJsonObject ___json_object_ = others;
                DNSServerObject ___qjsonstruct_default_check;
                FOREACH_CALL_FUNC(___SERIALIZE_TO_JSON_EXTRACT_B_F, F(QV2RAY_DNS_IS_COMPLEX_DNS, address, port, domains, expectIPs, skipFallback));
                return ___json_object_;
            }
        };

        // Several addresses of a domain are separated by commas.
        QMap<QString, QString> hosts;
        QList<DNSServerObject> servers;
        QString clientIp;
        QString tag;
        bool disableCache = false;
        bool disableFallback = false;
        bool disableFallbackIfMatch = false;
        bool enableParallelQuery = false;
        bool useSystemHosts = false;
        QString queryStrategy = "UseIP";
        // Fields which Qv2ray has no option for.
        QJsonObject others;
        friend bool operator==(const DNSObject &left, const DNSObject &right)
        {
            return left.hosts == right.hosts &&                                   //
                   left.servers == right.servers &&                               //
                   left.clientIp == right.clientIp &&                             //
                   left.tag == right.tag &&                                       //
                   left.disableCache == right.disableCache &&                     //
                   left.disableFallback == right.disableFallback &&               //
                   left.disableFallbackIfMatch == right.disableFallbackIfMatch && //
                   left.enableParallelQuery == right.enableParallelQuery &&       //
                   left.useSystemHosts == right.useSystemHosts &&                 //
                   left.queryStrategy == right.queryStrategy &&                   //
                   left.others == right.others;
        }
        friend bool operator!=(const DNSObject &left, const DNSObject &right)
        {
            return !(left == right);
        }
        void loadJson(const QJsonValue &___json_object_)
        {
            DNSObject ___qjsonstruct_default_check;
            FOREACH_CALL_FUNC(___DESERIALIZE_FROM_JSON_EXTRACT_B_F, F(servers, clientIp, tag, disableCache, disableFallback, disableFallbackIfMatch,
                                                                      enableParallelQuery, useSystemHosts, queryStrategy));
            others = ___json_object_.toObject();
            const auto hostsObject = others.take("hosts").toObject();
            hosts.clear();
            for (const auto &host : hostsObject.keys())
            {
                QStringList addresses{ hostsObject[host].toString() };
                if (hostsObject[host].isArray())
                    addresses = hostsObject[host].toVariant().toStringList();
                hosts[host] = addresses.join(",");
            }
            for (const auto &key : { "servers", "clientIp", "tag", "disableCache", "disableFallback", "disableFallbackIfMatch", "enableParallelQuery",
                                     "useSystemHosts", "queryStrategy" })
                others.remove(key);
        }
        [[nodiscard]] static auto fromJson(const QJsonValue &___json_object_)
        {
            DNSObject _t;
            _t.loadJson(___json_object_);
            return _t;
        }
        [[nodiscard]] const QJsonObject toJson() const
        {
            QJsonObject ___json_object_ = others;
            DNSObject ___qjsonstruct_default_check;
            FOREACH_CALL_FUNC(___SERIALIZE_TO_JSON_EXTRACT_B_F, F(servers, clientIp, tag, disableCache, disableFallback, disableFallbackIfMatch,
                                                                  enableParallelQuery, useSystemHosts, queryStrategy));
            QJsonObject hostsObject;
            for (const auto &host : hosts.keys())
            {
                QStringList addresses;
                for (const auto &address : hosts[host].split(","))
                    if (!address.trimmed().isEmpty())
                        addresses << address.trimmed();
                if (host.isEmpty() || addresses.isEmpty())
                    continue;
                hostsObject[host] = addresses.count() == 1 ? QJsonValue(addresses.first()) : QJsonArray::fromStringList(addresses);
            }
            if (!hostsObject.isEmpty())
                ___json_object_["hosts"] = hostsObject;
            return ___json_object_;
        }
    };
    //
    // Used in config generation
    struct AccountObject
    {
        QString user;
        QString pass;
        JSONSTRUCT_COMPARE(AccountObject, user, pass)
        JSONSTRUCT_REGISTER(AccountObject, F(user, pass))
    };
    //
    //
    struct RuleObject
    {
        bool QV2RAY_RULE_ENABLED = true;
        QString QV2RAY_RULE_TAG = "New Rule";
        //
        QString type = "field";
        QList<QString> inboundTag;
        QString outboundTag;
        QString balancerTag;
        // Addresses
        QList<QString> source;
        QList<QString> domain;
        QList<QString> ip;
        // Ports
        QString sourcePort;
        QString port;
        //
        QString network;
        QList<QString> protocol;
        // The rule as it was loaded, contains the fields which Qv2ray has no option for.
        QJsonObject original;
        JSONSTRUCT_COMPARE(RuleObject, type, outboundTag, balancerTag, //
                           QV2RAY_RULE_ENABLED, QV2RAY_RULE_TAG,       //
                           domain, ip, port, sourcePort, network, source, inboundTag, protocol)
        JSONSTRUCT_REGISTER(RuleObject,                              //
                            A(type, outboundTag, balancerTag),       //
                            A(QV2RAY_RULE_ENABLED, QV2RAY_RULE_TAG), //
                            F(domain, ip, port, sourcePort, network, source, inboundTag, protocol))
        static RuleObject loadFromRule(QJsonObject json)
        {
            // Xray accepts several names and types for the same field.
            const auto rename = [&json](const QString &from, const QString &to) {
                if (json.contains(from) && !json.contains(to))
                    json[to] = json.take(from);
            };
            rename("sourceIP", "source");
            rename("domains", "domain");
            for (const auto &key : { "port", "sourcePort" })
                if (json.value(key).isDouble())
                    json[key] = QString::number(json.value(key).toInt());
            for (const auto &key : { "domain", "ip", "source", "inboundTag", "protocol" })
                if (json.value(key).isString())
                    json[key] = QJsonArray::fromStringList(json.value(key).toString().split(","));
            if (json.value("network").isArray())
                json["network"] = json.value("network").toVariant().toStringList().join(",");
            auto rule = fromJson(json);
            rule.original = json;
            return rule;
        }
        [[nodiscard]] QJsonObject toRule() const
        {
            return ApplyJsonChanges(original, original.isEmpty() ? QJsonObject{} : fromJson(original).toJson(), toJson());
        }
    };
    //
    //

    struct StrategyObject
    {
        QString type;
        JSONSTRUCT_COMPARE(StrategyObject, type)
        JSONSTRUCT_REGISTER(StrategyObject, F(type))
    };

    struct BalancerObject
    {
        QString tag;
        QList<QString> selector;
        StrategyObject strategy;
        JSONSTRUCT_COMPARE(BalancerObject, tag, selector, strategy)
        JSONSTRUCT_REGISTER(BalancerObject, F(tag, selector, strategy))
    };
    //
    //
    namespace transfer
    {
        struct HTTPRequestObject
        {
            QString version = "1.1";
            QString method = "GET";
            QList<QString> path = { "/" };
            QMap<QString, QList<QString>> headers;
            HTTPRequestObject()
            {
                headers = {
                    { "Host", { "www.baidu.com", "www.bing.com" } },
                    { "User-Agent",
                      { "Mozilla/5.0 (Windows NT 10.0; WOW64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/53.0.2785.143 Safari/537.36",
                        "Mozilla/5.0 (iPhone; CPU iPhone OS 10_0_2 like Mac OS X) AppleWebKit/601.1 (KHTML, like Gecko) CriOS/53.0.2785.109 Mobile/14A456 Safari/601.1.46" } },
                    { "Accept-Encoding", { "gzip, deflate" } },
                    { "Connection", { "keep-alive" } },
                    { "Pragma", { "no-cache" } }
                };
            }
            JSONSTRUCT_COMPARE(HTTPRequestObject, version, method, path, headers)
            JSONSTRUCT_REGISTER(HTTPRequestObject, F(version, method, path, headers))
        };
        //
        //
        struct HTTPResponseObject
        {
            QString version = "1.1";
            QString status = "200";
            QString reason = "OK";
            QMap<QString, QList<QString>> headers;
            HTTPResponseObject()
            {
                headers = { { "Content-Type", { "application/octet-stream", "video/mpeg" } }, //
                            { "Transfer-Encoding", { "chunked" } },                           //
                            { "Connection", { "keep-alive" } },                               //
                            { "Pragma", { "no-cache" } } };
            }
            JSONSTRUCT_COMPARE(HTTPResponseObject, version, status, reason, headers)
            JSONSTRUCT_REGISTER(HTTPResponseObject, F(version, status, reason, headers))
        };
        //
        //
        struct TCPHeader_Internal
        {
            QString type = "none";
            HTTPRequestObject request;
            HTTPResponseObject response;
            JSONSTRUCT_COMPARE(TCPHeader_Internal, type, request, response)
            JSONSTRUCT_REGISTER(TCPHeader_Internal, A(type), F(request, response))
        };
        //
        //
        struct ObfsHeaderObject
        {
            QString type = "none";
            JSONSTRUCT_COMPARE(ObfsHeaderObject, type)
            JSONSTRUCT_REGISTER(ObfsHeaderObject, F(type))
        };
        //
        //
        struct TCPObject
        {
            TCPHeader_Internal header;
            JSONSTRUCT_COMPARE(TCPObject, header)
            JSONSTRUCT_REGISTER(TCPObject, F(header))
        };
        //
        //
        struct KCPObject
        {
            int mtu = 1350;
            int tti = 50;
            int uplinkCapacity = 5;
            int downlinkCapacity = 20;
            bool congestion = false;
            int readBufferSize = 2;
            int writeBufferSize = 2;
            QString seed;
            ObfsHeaderObject header;
            KCPObject(){};
            JSONSTRUCT_COMPARE(KCPObject, mtu, tti, uplinkCapacity, downlinkCapacity, congestion, readBufferSize, writeBufferSize, seed, header)
            JSONSTRUCT_REGISTER(KCPObject, F(mtu, tti, uplinkCapacity, downlinkCapacity, congestion, readBufferSize, writeBufferSize, header, seed))
        };
        //
        //
        struct WebSocketObject
        {
            QString path = "/";
            QMap<QString, QString> headers;
            int maxEarlyData = 0;
            bool useBrowserForwarding = false;
            QString earlyDataHeaderName;
            JSONSTRUCT_COMPARE(WebSocketObject, path, headers, maxEarlyData, useBrowserForwarding, earlyDataHeaderName)
            JSONSTRUCT_REGISTER(WebSocketObject, F(path, headers, maxEarlyData, useBrowserForwarding, earlyDataHeaderName))
        };
        //
        //
        struct XHTTPObject
        {
            QString host;
            QString path = "/";
            QString mode = "auto";
            JSONSTRUCT_COMPARE(XHTTPObject, host, path, mode)
            JSONSTRUCT_REGISTER(XHTTPObject, F(host, path, mode))
        };
        //
        //
        struct HTTPUpgradeObject
        {
            QString host;
            QString path = "/";
            JSONSTRUCT_COMPARE(HTTPUpgradeObject, host, path)
            JSONSTRUCT_REGISTER(HTTPUpgradeObject, F(host, path))
        };
        //
        //
        struct gRPCObject
        {
            QString serviceName;
            QString authority;
            bool multiMode = false;
            JSONSTRUCT_COMPARE(gRPCObject, serviceName, authority, multiMode)
            JSONSTRUCT_REGISTER(gRPCObject, F(serviceName, authority, multiMode))
        };

        //
        //
        struct HysteriaObject
        {
            int version = 2;
            QString auth;
            JSONSTRUCT_COMPARE(HysteriaObject, version, auth)
            JSONSTRUCT_REGISTER(HysteriaObject, A(version), F(auth))
        };
        //
        //
        struct SockoptObject
        {
            int mark = 0;
            bool tcpFastOpen = false;
            QString tproxy = "off";
            int tcpKeepAliveInterval = 0;
            JSONSTRUCT_COMPARE(SockoptObject, mark, tcpFastOpen, tproxy, tcpKeepAliveInterval)
            JSONSTRUCT_REGISTER(SockoptObject, F(mark, tcpFastOpen, tproxy, tcpKeepAliveInterval))
        };
        //
        //
        struct CertificateObject
        {
            QString usage = "encipherment";
            QString certificateFile;
            QString keyFile;
            QList<QString> certificate;
            QList<QString> key;
            JSONSTRUCT_COMPARE(CertificateObject, usage, certificateFile, keyFile, certificate, key)
            JSONSTRUCT_REGISTER(CertificateObject, F(usage, certificateFile, keyFile, certificate, key))
        };
        //
        //
        struct TLSObject
        {
            QString serverName;
            QString fingerprint;
            QList<QString> alpn;
            // Comma separated lists.
            QString pinnedPeerCertSha256;
            QString verifyPeerCertByName;
            QString echConfigList;
            bool enableSessionResumption = false;
            bool disableSystemRoot = false;
            QList<CertificateObject> certificates;
            JSONSTRUCT_COMPARE(TLSObject, serverName, fingerprint, alpn, pinnedPeerCertSha256, verifyPeerCertByName, echConfigList,
                               enableSessionResumption, disableSystemRoot, certificates)
            JSONSTRUCT_REGISTER(TLSObject, F(serverName, fingerprint, alpn, pinnedPeerCertSha256, verifyPeerCertByName, echConfigList),
                                F(enableSessionResumption, disableSystemRoot, certificates))
        };
        //
        //
        struct REALITYObject
        {
            QString serverName;
            QString fingerprint;
            QString publicKey;
            QString shortId;
            QString spiderX;
            QString mldsa65Verify;
            JSONSTRUCT_COMPARE(REALITYObject, serverName, fingerprint, publicKey, shortId, spiderX, mldsa65Verify)
            JSONSTRUCT_REGISTER(REALITYObject, F(serverName, fingerprint, publicKey, shortId, spiderX, mldsa65Verify))
        };
    } // namespace transfer
    //
    //
    struct StreamSettingsObject
    {
        QString network = "tcp";
        QString security = "none";
        transfer::SockoptObject sockopt;
        transfer::TLSObject tlsSettings;
        transfer::REALITYObject realitySettings;
        transfer::TCPObject tcpSettings;
        transfer::KCPObject kcpSettings;
        transfer::WebSocketObject wsSettings;
        transfer::XHTTPObject xhttpSettings;
        transfer::HTTPUpgradeObject httpupgradeSettings;
        transfer::gRPCObject grpcSettings;
        transfer::HysteriaObject hysteriaSettings;
        JSONSTRUCT_COMPARE(StreamSettingsObject, network, security, sockopt, //
                           tcpSettings, tlsSettings, realitySettings, kcpSettings, wsSettings, xhttpSettings, httpupgradeSettings, grpcSettings,
                           hysteriaSettings)
        JSONSTRUCT_REGISTER(StreamSettingsObject, F(network, security, sockopt),
                            F(tcpSettings, tlsSettings, realitySettings, kcpSettings, wsSettings, xhttpSettings, httpupgradeSettings, grpcSettings,
                              hysteriaSettings))
    };

    // Xray accepts several names for the same transport.
    inline QString NormalizeTransportName(const QString &network)
    {
        const auto name = network.toLower();
        if (name.isEmpty() || name == "raw")
            return "tcp";
        if (name == "splithttp")
            return "xhttp";
        if (name == "websocket")
            return "ws";
        if (name == "mkcp")
            return "kcp";
        if (name == "h2" || name == "h3")
            return "http";
        return name;
    }

    // Transports which existed in V2Ray but which Xray refuses to load.
    inline bool IsRemovedTransport(const QString &network)
    {
        return QList<QString>{ "http", "quic", "domainsocket" }.contains(NormalizeTransportName(network));
    }

    struct FakeDNSObject
    {
        QString ipPool = "198.18.0.0/15";
        int poolSize = 65535;
        JSONSTRUCT_REGISTER(FakeDNSObject, A(ipPool, poolSize))
        JSONSTRUCT_COMPARE(FakeDNSObject, ipPool, poolSize)
    };

    //
    // Some protocols from: https://v2ray.com/chapter_02/02_protocols.html
    namespace protocol
    {
        //
        // VMess Server
        constexpr auto VMESS_USER_ALTERID_DEFAULT = 0;
        struct VMessServerObject
        {
            struct UserObject
            {
                QString id;
                int alterId = VMESS_USER_ALTERID_DEFAULT;
                QString security = "auto";
                int level = 0;
                JSONSTRUCT_COMPARE(UserObject, id, alterId, security, level)
                JSONSTRUCT_REGISTER(UserObject, F(id, alterId, security, level))
            };

            QString address;
            int port;
            QList<UserObject> users;
            JSONSTRUCT_COMPARE(VMessServerObject, address, port, users)
            JSONSTRUCT_REGISTER(VMessServerObject, F(address, port, users))
        };
        //
        // ShadowSocks Server
        struct ShadowSocksServerObject
        {
            QString address;
            QString method;
            QString password;
            int port;
            JSONSTRUCT_COMPARE(ShadowSocksServerObject, address, method, password)
            JSONSTRUCT_REGISTER(ShadowSocksServerObject, F(address, port, method, password))
        };
    } // namespace protocol
} // namespace Qv2ray::base::objects
