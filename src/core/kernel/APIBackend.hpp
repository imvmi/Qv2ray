#pragma once
#include "base/Qv2rayBase.hpp"

// gRPC and abseil use these names as identifiers or macros.
#pragma push_macro("signals")
#pragma push_macro("slots")
#pragma push_macro("emit")
#pragma push_macro("LOG")
#pragma push_macro("DEBUG")
#undef signals
#undef slots
#undef emit
#undef LOG
#undef DEBUG
#include "v2ray_api.grpc.pb.h"

#include <grpcpp/grpcpp.h>
#pragma pop_macro("DEBUG")
#pragma pop_macro("LOG")
#pragma pop_macro("emit")
#pragma pop_macro("slots")
#pragma pop_macro("signals")

// Check 10 times before telling user that API has failed.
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

    class APIWorker : public QObject
    {
        Q_OBJECT

      public:
        APIWorker();
        ~APIWorker();
        void StartAPI(const QMap<bool, QMap<QString, QString>> &tagProtocolPair);
        void StopAPI();

      signals:
        void onAPIDataReady(const QMap<StatisticsType, QvStatsSpeed> &data);
        void OnAPIErrored(const QString &err);

      private slots:
        void process();

      private:
        qint64 CallStatsAPIByName(const QString &name);
        QvAPITagProtocolConfig tagProtocolConfig;
        QThread *workThread;
        //
        bool started = false;
        bool running = false;
        std::shared_ptr<::grpc::Channel> grpc_channel;
        std::unique_ptr<::v2ray::core::app::stats::command::StatsService::Stub> stats_service_stub;
    };
} // namespace Qv2ray::core::kernel

using namespace Qv2ray::core::kernel;
