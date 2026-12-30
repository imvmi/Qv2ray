#include "Common.hpp"
#include "src/core/connection/Serialization.hpp"
#define CATCH_CONFIG_MAIN
#include "catch.hpp"

using namespace Qv2ray::core::connection::serialization;

TEST_CASE("Test Trojan URL Parsing")
{
    QvTestApplication app;
    QString alias;
    QString errMessage;

    SECTION("TLS is the default")
    {
        const auto result = trojan::Deserialize("trojan://p%40ss%3A%2Fw@example.com:443?peer=a.com#My%20Server", &alias, &errMessage);
        REQUIRE(errMessage.isEmpty());
        REQUIRE(alias.toStdString() == "My Server");
        REQUIRE(QJsonIO::GetValue(result, "outbounds", 0, "protocol").toString().toStdString() == "trojan");

        const auto server = QJsonIO::GetValue(result, "outbounds", 0, "settings", "servers", 0).toObject();
        REQUIRE(server == QJsonObject{ { "address", "example.com" }, { "port", 443 }, { "password", "p@ss:/w" } });

        const auto stream = QJsonIO::GetValue(result, "outbounds", 0, "streamSettings").toObject();
        REQUIRE(stream["security"].toString().toStdString() == "tls");
        REQUIRE(stream["tlsSettings"].toObject() == QJsonObject{ { "serverName", "a.com" } });
    }

    SECTION("WebSocket")
    {
        const auto result = trojan::Deserialize("trojan://password@example.com:443?type=ws&host=a.com&path=%2Fpath", &alias, &errMessage);
        REQUIRE(errMessage.isEmpty());
        REQUIRE(QJsonIO::GetValue(result, "outbounds", 0, "streamSettings", "network").toString().toStdString() == "ws");
        REQUIRE(QJsonIO::GetValue(result, "outbounds", 0, "streamSettings", "wsSettings", "path").toString().toStdString() == "/path");
    }

    SECTION("Unsupported or broken links")
    {
        const auto url = GENERATE("trojan://password@example.com:443?flow=xtls-rprx-direct", "trojan://example.com:443");
        trojan::Deserialize(url, &alias, &errMessage);
        REQUIRE(!errMessage.isEmpty());
    }
}
