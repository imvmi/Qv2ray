#pragma once
#include "base/Qv2rayBase.hpp"

#include <QNetworkAccessManager>
#include <QTimer>

class QNetworkReply;

// Give up after this many failed requests in a row.
constexpr auto QV2RAY_API_CALL_FAILEDCHECK_THRESHOLD = 30;

namespace Qv2ray::core::kernel
{
    struct APIConfigObject
    {
        QString protocol;
        StatisticsType type;
    };

    typedef std::map<QString, APIConfigObject> QvAPITagProtocolConfig;
    typedef std::map<StatisticsType, QStringList> QvAPIDataTypeConfig;

    // Polls the traffic counters of the core, from the "metrics" endpoint that RouteHandler adds to the config.
    class APIWorker : public QObject
    {
        Q_OBJECT

      public:
        explicit APIWorker(QObject *parent = nullptr);
        ~APIWorker() override;
        void StartAPI(const QMap<bool, QMap<QString, QString>> &tagProtocolPair);
        void StopAPI();

      signals:
        void onAPIDataReady(const QMap<StatisticsType, QvStatsSpeed> &data);
        void OnAPIErrored(const QString &err);

      private:
        void RequestStats();
        void OnReplyFinished(QNetworkReply *reply);
        QMap<StatisticsType, QvStatsSpeed> CalculateSpeed(const QJsonObject &stats);

        QvAPITagProtocolConfig tagProtocolConfig;
        // The counters only ever grow, so remember the values of the previous request.
        QMap<QString, qint64> lastValues;
        QNetworkAccessManager accessManager;
        QTimer timer;
        QNetworkReply *currentReply = nullptr;
        int apiFailCounter = 0;
    };
} // namespace Qv2ray::core::kernel

using namespace Qv2ray::core::kernel;
