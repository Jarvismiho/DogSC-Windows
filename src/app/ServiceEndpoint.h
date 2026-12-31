#pragma once
#include <QUrl>

namespace dogsc {
// Accept an API root or a complete endpoint, with a gateway query string.
inline QUrl serviceEndpoint(const QString &base, const QString &route) {
    QUrl url(base.trimmed(), QUrl::StrictMode);
    const auto host = url.host();
    const bool local = host == "localhost" || host == "127.0.0.1" || host == "::1";
    if (!url.isValid() || host.isEmpty() || !url.userInfo().isEmpty() ||
        (url.scheme() != "https" && !(local && url.scheme() == "http")))
        return {};
    QString path = url.path();
    while (path.endsWith('/'))
        path.chop(1);
    for (const QString &suffix : {QStringLiteral("/chat/completions"), QStringLiteral("/audio/transcriptions")})
        if (path.endsWith(suffix)) {
            path.chop(suffix.size());
            break;
        }
    url.setPath(path + route);
    url.setFragment({});
    return url;
}
} // namespace dogsc
