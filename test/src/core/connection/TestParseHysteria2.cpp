#include "Common.hpp"
#include "src/core/connection/Serialization.hpp"
#define CATCH_CONFIG_MAIN
#include "catch.hpp"

using namespace Qv2ray::core::connection::serialization;

TEST_CASE("Test Hysteria2 URL Parsing")
{
    QvTestApplication app;
    QString alias;
    QString errMessage;

    SECTION("Obfuscation and port hopping")
    {
        const auto result = hysteria2::Deserialize("hysteria2://user:p%40ss@example.com:443,5000-6000/?sni=a.com&obfs=salamander&obfs-password=secret#name",
                                                   &alias, &errMessage);
        REQUIRE(errMessage.isEmpty());
        REQUIRE(alias.toStdString() == "name");

        const auto settings = QJsonIO::GetValue(result, "outbounds", 0, "settings").toObject();
        REQUIRE(settings == QJsonObject{ { "version", 2 }, { "address", "example.com" }, { "port", 443 } });

        const auto stream = QJsonIO::GetValue(result, "outbounds", 0, "streamSettings").toObject();
        REQUIRE(stream["network"].toString().toStdString() == "hysteria");
        REQUIRE(stream["hysteriaSettings"].toObject()["auth"].toString().toStdString() == "user:p@ss");
        REQUIRE(stream["tlsSettings"].toObject()["serverName"].toString().toStdString() == "a.com");

        // Xray refuses to connect if port hopping isn't the last one.
        const auto masks = QJsonIO::GetValue(stream, "finalmask", "udp").toArray();
        REQUIRE(masks.size() == 2);
        REQUIRE(masks[0].toObject()["type"].toString().toStdString() == "salamander");
        REQUIRE(masks[1].toObject()["type"].toString().toStdString() == "udphop");
        REQUIRE(masks[1].toObject()["settings"].toObject()["remotePorts"].toString().toStdString() == "443,5000-6000");
    }

    SECTION("Default port")
    {
        const auto result = hysteria2::Deserialize("hy2://password@example.com", &alias, &errMessage);
        REQUIRE(errMessage.isEmpty());
        REQUIRE(QJsonIO::GetValue(result, "outbounds", 0, "settings", "port").toInt() == 443);
        REQUIRE(!QJsonIO::GetValue(result, "outbounds", 0, "streamSettings").toObject().contains("finalmask"));
    }

    SECTION("Unsupported or broken links")
    {
        const auto url = GENERATE("hy2://password@example.com:443/?obfs=unknown", "hy2://", "hysteria://example.com:443");
        hysteria2::Deserialize(url, &alias, &errMessage);
        REQUIRE(!errMessage.isEmpty());
    }
}
