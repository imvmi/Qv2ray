#include "Common.hpp"
#include "src/core/connection/Generation.hpp"
#define CATCH_CONFIG_MAIN
#include "catch.hpp"

static QJsonObject ConvertOutbound(const char *json)
{
    CONFIGROOT root;
    root.insert("outbounds", QJsonArray{ QJsonDocument::fromJson(json).object() });
    XrayCompatibilityFilter(root);
    return root["outbounds"].toArray().first().toObject();
}

TEST_CASE("Xray Compatibility Filter")
{
    QvTestApplication app;

    SECTION("Server settings and forward proxy")
    {
        const auto outbound = ConvertOutbound(R"({
            "protocol": "vless",
            "settings": { "vnext": [ { "address": "a.com", "port": 443, "users": [ { "id": "uuid", "encryption": "none" } ] } ] },
            "proxySettings": { "tag": "proxy", "transportLayer": true }
        })");
        const auto settings = outbound["settings"].toObject();
        REQUIRE(settings == QJsonObject{ { "address", "a.com" }, { "port", 443 }, { "id", "uuid" }, { "encryption", "none" } });
        REQUIRE(!outbound.contains("proxySettings"));
        REQUIRE(QJsonIO::GetValue(outbound, "streamSettings", "sockopt", "dialerProxy").toString().toStdString() == "proxy");
    }

    SECTION("mKCP obfuscation")
    {
        const auto outbound = ConvertOutbound(R"({
            "protocol": "vmess",
            "streamSettings": { "network": "kcp", "kcpSettings": { "seed": "secret", "header": { "type": "wechat-video" } } }
        })");
        REQUIRE(QJsonIO::GetValue(outbound, "streamSettings", "kcpSettings").toObject().isEmpty());
        const auto masks = QJsonIO::GetValue(outbound, "streamSettings", "finalmask", "udp").toArray();
        REQUIRE(masks.size() == 2);
        REQUIRE(masks[0].toObject()["settings"].toObject()["value"].toString().toStdString() == "secret");
        REQUIRE(masks[1].toObject()["settings"].toObject()["header"].toString().toStdString() == "wechat");
    }

    SECTION("Insecure certificates")
    {
        const auto outbound = ConvertOutbound(R"({ "streamSettings": { "security": "tls", "tlsSettings": { "allowInsecure": true, "serverName": "a" } } })");
        REQUIRE(QJsonIO::GetValue(outbound, "streamSettings", "tlsSettings").toObject() == QJsonObject{ { "serverName", "a" } });
    }
}

TEST_CASE("Options without a widget are kept")
{
    QvTestApplication app;

    SECTION("DNS")
    {
        const auto dns = QJsonDocument::fromJson(R"({
            "hosts": { "a.com": [ "1.1.1.1", "2.2.2.2" ], "b.com": "c.com" },
            "servers": [ "8.8.8.8", { "address": "1.1.1.1", "domains": [ "geosite:cn" ], "skipFallback": true, "timeoutMs": 3000 } ],
            "queryStrategy": "UseSystem",
            "serveStale": true
        })")
                             .object();
        const auto result = GenerateDNS(DNSObject::fromJson(dns));
        REQUIRE(result["hosts"].toObject() == dns["hosts"].toObject());
        REQUIRE(result["queryStrategy"].toString().toStdString() == "UseSystem");
        REQUIRE(result["serveStale"].toBool());
        const auto server = result["servers"].toArray()[1].toObject();
        REQUIRE(server["skipFallback"].toBool());
        REQUIRE(server["timeoutMs"].toInt() == 3000);
    }

    SECTION("Rules")
    {
        const auto json = QJsonDocument::fromJson(R"({
            "type": "field", "domain": [ "geosite:cn" ], "attrs": { ":method": "GET" }, "outboundTag": "direct"
        })")
                              .object();
        auto rule = RuleObject::loadFromRule(json);
        REQUIRE(rule.toRule() == json);

        rule.outboundTag = "proxy";
        auto expected = json;
        expected["outboundTag"] = "proxy";
        REQUIRE(rule.toRule() == expected);
    }

    SECTION("Sniffing")
    {
        const auto sniffing = GenerateSniffingObject(true, { "http", "tls", "quic" }, false, true);
        REQUIRE(sniffing["routeOnly"].toBool());
        REQUIRE(sniffing["destOverride"].toArray().contains("quic"));
    }
}
