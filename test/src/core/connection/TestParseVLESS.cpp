#include "3rdparty/QJsonStruct/QJsonIO.hpp"
#include "Common.hpp"
#include "src/core/connection/Serialization.hpp"
#define CATCH_CONFIG_MAIN
#include "catch.hpp"

TEST_CASE("Test VLESS URL Parsing")
{
    QvTestApplication app;
    QString alias;
    QString errMessage;

    SECTION("REALITY with Vision")
    {
        const static auto url = "vless://b0dd64e4-0fbd-4038-9139-d1f32a68a0dc@qv2ray.net:3279?security=reality&flow=xtls-rprx-vision&sni=example.com"
                                "&fp=firefox&pbk=Z84J2IelR9ch3k8VtlVhhs5ycBUlXA7wHBWcBrjqnAw&sid=6ba85179e30d4fc2&spx=%2Fpath#REALITY";

        const auto result = vless::Deserialize(url, &alias, &errMessage);

        INFO("Parsed: " << QJsonDocument(result).toJson().toStdString());
        REQUIRE(errMessage.isEmpty());
        REQUIRE(alias.toStdString() == "REALITY");

        const auto reality = QJsonIO::GetValue(result, "outbounds", 0, "streamSettings", "realitySettings").toObject();
        REQUIRE(reality["publicKey"].toString().toStdString() == "Z84J2IelR9ch3k8VtlVhhs5ycBUlXA7wHBWcBrjqnAw");
        REQUIRE(reality["serverName"].toString().toStdString() == "example.com");
        REQUIRE(reality["fingerprint"].toString().toStdString() == "firefox");
        REQUIRE(reality["shortId"].toString().toStdString() == "6ba85179e30d4fc2");
        REQUIRE(reality["spiderX"].toString().toStdString() == "/path");
        const auto flow = QJsonIO::GetValue(result, "outbounds", 0, "settings", "vnext", 0, "users", 0, "flow");
        REQUIRE(flow.toString().toStdString() == "xtls-rprx-vision");
    }

    SECTION("XHTTP")
    {
        const static auto url = "vless://b0dd64e4-0fbd-4038-9139-d1f32a68a0dc@qv2ray.net:443?security=tls&type=xhttp&path=%2Fa%3Fb%3D1&host=example.com"
                                "&mode=stream-up&extra=%7B%22xPaddingBytes%22%3A%22100-200%22%7D";

        const auto result = vless::Deserialize(url, &alias, &errMessage);

        INFO("Parsed: " << QJsonDocument(result).toJson().toStdString());
        REQUIRE(errMessage.isEmpty());

        const auto xhttp = QJsonIO::GetValue(result, "outbounds", 0, "streamSettings", "xhttpSettings").toObject();
        REQUIRE(xhttp["path"].toString().toStdString() == "/a?b=1");
        REQUIRE(xhttp["host"].toString().toStdString() == "example.com");
        REQUIRE(xhttp["mode"].toString().toStdString() == "stream-up");
        REQUIRE(xhttp["extra"].toObject()["xPaddingBytes"].toString().toStdString() == "100-200");
    }

    SECTION("Features which Xray has removed")
    {
        for (const auto &query : { "security=xtls&flow=xtls-rprx-direct", "security=tls&type=http", "security=tls&type=quic" })
        {
            errMessage.clear();
            vless::Deserialize(QString("vless://b0dd64e4-0fbd-4038-9139-d1f32a68a0dc@qv2ray.net:443?") + query, &alias, &errMessage);
            INFO("Query: " << query);
            REQUIRE(!errMessage.isEmpty());
        }
    }

    SECTION("ALPN Parse Test")
    {
        const static auto url = "vless://24a613c1-de83-4c63-ba73-a9d08c88fec3@qv2ray.net:13432?security=tls&alpn=h2%2Chttp%2F1.1";

        const auto result = vless::Deserialize(url, &alias, &errMessage);

        INFO("Parsed: " << QJsonDocument(result).toJson().toStdString());
        REQUIRE(errMessage.isEmpty());

        const auto alpnField = QJsonIO::GetValue(result, "outbounds", 0, "streamSettings", "tlsSettings", "alpn");
        REQUIRE(alpnField.isArray());

        const auto alpnArray = alpnField.toArray();
        REQUIRE(!alpnArray.empty());
        REQUIRE(alpnArray.size() == 2);

        const auto firstALPN = alpnArray.first();
        REQUIRE(firstALPN.isString());

        const auto firstALPNString = firstALPN.toString();
        REQUIRE(firstALPNString.toStdString() == "h2");

        const auto lastALPN = alpnArray.last();
        REQUIRE(lastALPN.isString());

        const auto lastALPNString = lastALPN.toString();
        REQUIRE(lastALPNString.toStdString() == "http/1.1");
    }

    SECTION("gRPC Parse Test")
    {
        const static auto url = "vless://6d76fa31-8de2-40d4-8fee-6e61339c416f@qv2ray.net:123?type=grpc&security=tls&serviceName=FuckGFW&mode=multi";
        const auto result = vless::Deserialize(url, &alias, &errMessage);

        INFO("Parsed: " << QJsonDocument(result).toJson().toStdString());
        REQUIRE(errMessage.isEmpty());

        const auto grpcSettings = QJsonIO::GetValue(result, { "outbounds", 0, "streamSettings", "grpcSettings" });
        REQUIRE(grpcSettings.isObject());

        const auto grpcSettingsObj = grpcSettings.toObject();
        REQUIRE(grpcSettingsObj.contains("serviceName"));
        REQUIRE(grpcSettingsObj.contains("multiMode"));

        const auto serviceName = grpcSettingsObj["serviceName"];
        REQUIRE(serviceName.isString());

        const auto serviceNameString = serviceName.toString();
        REQUIRE(serviceNameString == "FuckGFW");

        const auto mode = grpcSettingsObj["multiMode"];
        REQUIRE(mode.isBool());

        const auto modeString = mode.toBool();
        REQUIRE(mode == true);
    }
}
