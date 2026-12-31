// Off-screen transparent HTML/CSS/SVG/JS motion graphics renderer powered by
// the system Microsoft Edge WebView2 Runtime (loaded dynamically from
// EmbeddedBrowserWebView.dll with zero external SDK DLLs required).
// Gracefully reports unavailability with an install hint when WebView2 Runtime
// is not present on the machine.
// Copyright (c) 2026 神烦老狗. MIT; see LICENSE.
#pragma once
#include <QImage>
#include <QString>
#include <memory>

namespace dogsc {

class WebView2HtmlRenderer {
  public:
    struct CacheStats {
        size_t entries = 0;
        size_t bytes = 0;
        size_t maxBytes = 96 * 1024 * 1024;
        quint64 hits = 0;
        quint64 misses = 0;
        quint64 evictions = 0;
    };

    static WebView2HtmlRenderer &shared();

    // Registry & filesystem probe for Microsoft Edge WebView2 Runtime.
    static bool isRuntimeAvailable();
    static QString runtimeVersion();
    static QString runtimeDllPath();
    static QString missingRuntimeHint();
    static QString downloadUrl();
    static QString defaultSampleHtml(const QString &title = QStringLiteral("自定义 HTML 动效"),
                                     const QString &subtitle = QStringLiteral("支持 CSS / SVG / JS 时间驱动"));

    // Loads resources/agent/DogSCMotion.js (with safe fallback) and injects it
    // before page scripts so both window.DogSCMotion and window.__dogscSetTime work.
    static QString loadMotionRuntimeScript();
    static QString injectMotionRuntime(const QString &html);
    static QString makeCacheKey(const QString &html, int width, int height, double localTime,
                                double fpsBucket = 60.0);

    // Same identity on the CPU and GPU. Keep the precision delivered to the JS clock.
    static QString frameKey(const QString &html, int width, int height, double localTime,
                            double progress, double duration);
    void prefetch(const QString &html, int width, int height, double localTime,
                  double progress, double duration);

    // Renders `html` into a transparent ARGB32_Premultiplied QImage at
    // (width x height) and drives optional JS hooks:
    //   window.DogSCMotion / window.__dogscSetTime(localTime, progress, duration, reentered)
    // Uses a thread-safe LRU frame cache keyed by content hash + size + quantized time.
    QImage render(const QString &html, int width, int height, double localTime,
                  double progress, double duration, int timeoutMs = 4500);

    QImage getCachedFrame(const QString &key);
    // A live preview may briefly reuse a prior frame. Export never uses this lookup.
    QImage recentPreview(const QString &frameKey, double localTime);
    void setDiskCache(const QString &root, const QString &projectPrefix, qint64 limitBytes);
    void putCachedFrame(const QString &key, const QImage &image);
    void clearCache();
    void setMaxCacheBytes(size_t maxBytes);
    CacheStats cacheStats() const;

    QString lastError() const;
    void shutdown();

  private:
    QImage requestFrame(const QString &html, int width, int height, double localTime,
                        double progress, double duration, int timeoutMs, bool background);
    WebView2HtmlRenderer();
    ~WebView2HtmlRenderer();
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace dogsc
