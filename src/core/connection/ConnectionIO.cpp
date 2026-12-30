#include "ConnectionIO.hpp"

#include "Generation.hpp"
#include "Serialization.hpp"
#include "utils/QvHelpers.hpp"

namespace Qv2ray::core::connection::connectionIO
{
    CONFIGROOT ConvertConfigFromFile(const QString &sourceFilePath, bool importComplex)
    {
        auto root = CONFIGROOT(JsonFromString(StringFromFile(sourceFilePath)));

        if (!importComplex)
        {
            root.remove("inbounds");
            root.remove("routing");
            root.remove("dns");
        }

        root.remove("log");
        root.remove("api");
        root.remove("stats");
        NestServerSettingsFilter(root);
        return root;
    }
} // namespace Qv2ray::core::connection::connectionIO
