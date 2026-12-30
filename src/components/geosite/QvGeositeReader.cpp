#include "QvGeositeReader.hpp"

#define QV_MODULE_NAME "GeositeReader"

namespace Qv2ray::components::geosite
{
    QMap<QString, QStringList> GeositeEntries;

    // geosite.dat and geoip.dat are protobuf messages, of which we only need the name of each entry:
    //   message GeoSiteList { repeated GeoSite entry = 1; }
    //   message GeoSite { string country_code = 1; ... }
    // GeoIPList and GeoIP use the same field numbers.
    namespace
    {
        class ProtobufReader
        {
          public:
            ProtobufReader(const char *begin, const char *end) : pos(begin), end(end)
            {
            }

            // Moves to the next field. Returns false at the end of the message, or if it is malformed.
            bool Next()
            {
                quint64 key, value;
                if (pos == end || !ReadVarint(key))
                    return false;
                field = key >> 3;
                data = nullptr;
                length = 0;
                switch (key & 7)
                {
                    case 0: return ReadVarint(value);
                    case 1: return Skip(8);
                    case 2:
                        if (!ReadVarint(value))
                            return false;
                        data = pos;
                        length = value;
                        return Skip(value);
                    case 5: return Skip(4);
                    default: return false;
                }
            }

            quint64 field = 0;
            // Only set for strings and nested messages.
            const char *data = nullptr;
            quint64 length = 0;

          private:
            bool Skip(quint64 size)
            {
                if (size > static_cast<quint64>(end - pos))
                    return false;
                pos += size;
                return true;
            }

            bool ReadVarint(quint64 &value)
            {
                value = 0;
                for (auto shift = 0; shift < 64 && pos != end; shift += 7)
                {
                    const auto byte = static_cast<quint8>(*pos++);
                    value |= static_cast<quint64>(byte & 0x7f) << shift;
                    if (!(byte & 0x80))
                        return true;
                }
                return false;
            }

            const char *pos;
            const char *end;
        };

        QStringList ReadCountryCodes(const QByteArray &content)
        {
            QStringList codes;
            ProtobufReader list(content.constData(), content.constData() + content.size());
            while (list.Next())
            {
                if (list.field != 1 || !list.data)
                    continue;
                ProtobufReader entry(list.data, list.data + list.length);
                while (entry.Next())
                {
                    if (entry.field == 1 && entry.data)
                    {
                        codes << QString::fromUtf8(entry.data, entry.length);
                        break;
                    }
                }
            }
            return codes;
        }
    } // namespace

    QStringList ReadGeoSiteFromFile(const QString &filepath)
    {
        if (GeositeEntries.contains(filepath))
        {
            return GeositeEntries.value(filepath);
        }
        else
        {
            QStringList list;
            LOG("Reading geosites from: " + filepath);
            QFile f(filepath);
            bool opened = f.open(QFile::OpenModeFlag::ReadOnly);

            if (!opened)
            {
                LOG("File cannot be opened: " + filepath);
                return list;
            }

            auto content = f.readAll();
            f.close();
            //
            for (const auto &code : ReadCountryCodes(content))
            {
                // We want to use lower string.
                list << code.toLower();
            }

            LOG("Loaded " + QSTRN(list.count()) + " geosite entries from data file.");
            list.sort();
            GeositeEntries[filepath] = list;
            return list;
        }
    }
} // namespace Qv2ray::components::geosite
