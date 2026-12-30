#include "APIBackend.hpp"

#include <QJsonDocument>
#include <QNetworkProxy>
#include <QNetworkReply>

#define QV_MODULE_NAME "APIBackend"

namespace Qv2ray::core::kernel
{
    constexpr auto API_POLL_INTERVAL = 1000;
    constexpr auto API_REQUEST_TIMEOUT = 5000;
    static QvAPIDataTypeConfig DefaultInboundAPIConfig{ { API_INBOUND, { "dokodemo-door", "http", "socks" } } };
    static QvAPIDataTypeConfig DefaultOutboundAPIConfig{ { API_OUTBOUND_PROXY,
                                                           { "dns", "http", "mtproto", "shadowsocks", "socks", "vmess", "vless", "trojan" } },
                                                         { API_OUTBOUND_DIRECT, { "freedom" } },
                                                         { API_OUTBOUND_BLACKHOLE, { "blackhole" } } };

    APIWorker::APIWorker(QObject *parent) : QObject(parent)
    {
        // The system proxy may be the very core we are asking.
        accessManager.setProxy(QNetworkProxy::NoProxy);
        timer.setInterval(API_POLL_INTERVAL);
        connect(&timer, &QTimer::timeout, this, &APIWorker::RequestStats);
    }

    APIWorker::~APIWorker()
    {
        StopAPI();
    }

    void APIWorker::StartAPI(const QMap<bool, QMap<QString, QString>> &tagProtocolPair)
    {
        StopAPI();
        lastValues.clear();
        apiFailCounter = 0;
        tagProtocolConfig.clear();
        for (const auto &key : tagProtocolPair.keys())
        {
            const auto config = key ? DefaultOutboundAPIConfig : DefaultInboundAPIConfig;
            for (const auto &[tag, protocol] : tagProtocolPair[key].toStdMap())
            {
                for (const auto &[type, protocols] : config)
                {
                    if (protocols.contains(protocol))
                        tagProtocolConfig[tag] = { protocol, type };
                }
            }
        }

        timer.start();
    }

    void APIWorker::StopAPI()
    {
        timer.stop();
        if (currentReply)
        {
            // Aborting emits finished(), so clear the pointer first to have the reply ignored.
            const auto reply = currentReply;
            currentReply = nullptr;
            reply->abort();
        }
    }

    void APIWorker::RequestStats()
    {
        if (currentReply)
            return;

        QNetworkRequest request{ QUrl("http://127.0.0.1:" + QString::number(GlobalConfig.kernelConfig.statsPort) + "/debug/vars") };
        request.setTransferTimeout(API_REQUEST_TIMEOUT);
        const auto reply = accessManager.get(request);
        currentReply = reply;
        connect(reply, &QNetworkReply::finished, this, [this, reply] { OnReplyFinished(reply); });
    }

    void APIWorker::OnReplyFinished(QNetworkReply *reply)
    {
        reply->deleteLater();
        if (reply != currentReply)
            return;
        currentReply = nullptr;

        const auto stats = QJsonDocument::fromJson(reply->readAll()).object().value("stats");
        if (reply->error() == QNetworkReply::NoError && stats.isObject())
        {
            apiFailCounter = 0;
            emit onAPIDataReady(CalculateSpeed(stats.toObject()));
            return;
        }

        LOG("Failed to get statistics: " + (reply->error() == QNetworkReply::NoError ? QString("unexpected response") : reply->errorString()));
        if (++apiFailCounter >= QV2RAY_API_CALL_FAILEDCHECK_THRESHOLD)
        {
            LOG("API call failure threshold reached, cancelling further API calls.");
            timer.stop();
            emit OnAPIErrored(tr("Failed to get statistics data, please check if V2Ray is running properly"));
        }
    }

    QMap<StatisticsType, QvStatsSpeed> APIWorker::CalculateSpeed(const QJsonObject &stats)
    {
        QMap<StatisticsType, QvStatsSpeed> result;
        for (const auto &[tag, config] : tagProtocolConfig)
        {
            const QString direction = config.type == API_INBOUND ? "inbound" : "outbound";
            const auto counters = stats.value(direction).toObject().value(tag).toObject();
            const auto getIncrease = [&, tag = tag](const QString &name) {
                const auto value = static_cast<qint64>(counters.value(name).toDouble());
                auto &last = lastValues[direction % ">>>" % tag % ">>>" % name];
                const auto increase = value - last;
                last = value;
                return std::max(increase, 0LL);
            };
            auto &speed = result[config.type];
            speed.first += getIncrease("uplink");
            speed.second += getIncrease("downlink");
        }
        return result;
    }
} // namespace Qv2ray::core::kernel
