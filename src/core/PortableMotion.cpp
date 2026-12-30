#include "PortableMotion.h"
#include <QJsonDocument>
#include <algorithm>
#include <cmath>
#include <QRegularExpression>

namespace dogsc::PortableMotion {
namespace {
QString scriptData(const QJsonObject &obj) {
    // Values are JSON data, including when a title contains a literal closing script tag.
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact))
        .replace('<', "\\u003c").replace('>', "\\u003e").replace('&', "\\u0026");
}

QJsonObject defaults(const QString &html) {
    static const QRegularExpression script(
        QStringLiteral(R"JS(<script\b[^>]*\bid\s*=\s*["']dogsc-params["'][^>]*>(.*?)</script\s*>)JS"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    if (!html.contains("dogsc-params"))
        return {};
    return QJsonDocument::fromJson(script.match(html).captured(1).toUtf8()).object();
}
} // namespace

QList<Field> editableFields(const QString &html, const QJsonObject &motion) {
    auto source = defaults(html);
    const auto overrides = motion.value("properties").toObject();
    for (auto it = overrides.constBegin(); it != overrides.constEnd(); ++it)
        source.insert(it.key(), it.value());
    QList<Field> fields;
    for (auto it = source.constBegin(); it != source.constEnd(); ++it) {
        QJsonValue value = it.value();
        QString kind;
        if (value.isObject()) {
            // Swift Codable encodes an associated value as {string: {_0: ...}}.
            const auto box = value.toObject();
            if (box.size() != 1)
                continue;
            kind = box.begin().key();
            value = box.begin().value().toObject().value("_0");
        }
        if (value.isBool())
            fields.append(Field{it.key(), "boolean", value.toBool() ? "1" : "0"});
        else if (value.isDouble())
            fields.append(Field{it.key(), "number", QString::number(value.toDouble(), 'g', 15)});
        else if (value.isString())
            fields.append(Field{it.key(), kind == "color" ? "color" : "string", value.toString()});
    }
    return fields;
}

bool updateField(AnimationClip &clip, const QString &name, const QString &text) {
    for (const auto &field : editableFields(clip.htmlSource, clip.motion)) {
        if (field.name != name || field.text == text)
            continue;
        QJsonValue value = text;
        if (field.kind == "boolean") {
            const auto flag = text.trimmed().toLower();
            if (flag != "true" && flag != "false" && flag != "1" && flag != "0")
                return false;
            value = flag == "true" || flag == "1";
        } else if (field.kind == "number") {
            bool ok = false;
            const double n = text.toDouble(&ok);
            if (!ok || !std::isfinite(n))
                return false;
            value = n;
        } else if (field.kind == "color") {
            const auto color = HexColor::parse(text);
            if (!color)
                return false;
            value = color->hexString();
        }
        auto props = clip.motion.value("properties").toObject();
        props.insert(name, QJsonObject{{field.kind, QJsonObject{{"_0", value}}}});
        clip.motion.insert("properties", props);
        return true;
    }
    return false;
}

QString applyFields(const QString &html, const QJsonObject &motion) {
    QJsonObject props;
    for (const auto &field : editableFields(html, motion))
        props.insert(field.name, field.text);
    const auto edits = motion.value("elementEdits").toObject();
    if (html.isEmpty() || (props.isEmpty() && edits.isEmpty()))
        return html;
    const auto payload = scriptData({{"props", props}, {"edits", edits}});
    const auto script = QString::fromUtf8(R"JS(<script>
(() => {
  const {props, edits} = %1;
  const init = () => {
    const styleSheet = document.createElement("style");
    styleSheet.textContent = "*,*::before,*::after,:root{" + Object.entries(props).map(([key,value]) =>
        "--"+CSS.escape(key)+":"+String(value).replace(/[;{}<>]/g,"")+" !important").join(";")+"}";
    document.head.append(styleSheet);
    for (const [name,value] of Object.entries(props)) {
      document.documentElement.style.setProperty("--" + name, String(value), "important");
      for (const el of document.querySelectorAll("[data-param]"))
        if (el.dataset.param === name) el.textContent = String(value);
    }
    if (typeof window.dogsc?.params === "function") window.dogsc.params(props);
    const byKey = new Map([["background",document.body]]);
    const editedTexts = [];
    for (const el of document.body.querySelectorAll("*")) {
      if (el.id) byKey.set("#"+el.id,el);
      if (el.dataset.param) byKey.set("param:"+el.dataset.param,el);
      if (el.dataset.name) byKey.set("name:"+el.dataset.name,el);
    }
    for (const [key,edit] of Object.entries(edits)) {
      let el = byKey.get(key);
      if (/^path:\d+(\.\d+)*$/.test(key))
        el = key.slice(5).split(".").reduce((node,i) => node?.children[Number(i)],document.body);
      if (!el || !edit || /^(SCRIPT|STYLE|LINK|META|IFRAME)$/.test(el.tagName)) continue;
      const {style} = el;
      if (edit.hidden) style.setProperty("visibility","hidden","important");
      if (typeof edit.text === "string") {
        el.textContent = edit.text;
        editedTexts.push([el,edit.text]);
      }
      if (edit.dx || edit.dy) style.translate = (Number(edit.dx)||0)+"px "+(Number(edit.dy)||0)+"px";
      if (edit.scale > 0) style.scale = String(edit.scale);
      if (edit.color) style.color = edit.color;
      if (edit.fill) style.setProperty("background-color",edit.fill,"important");
      if (Number.isFinite(edit.rotation)) style.rotate = edit.rotation+"deg";
      if (Number.isFinite(edit.opacity)) style.setProperty("opacity",String(edit.opacity),"important");
      if (Number.isFinite(edit.strokeWidth) || edit.strokeColor) {
        const w = Math.max(0,edit.strokeWidth ?? 2)+"px", c = edit.strokeColor || "currentColor";
        if (el instanceof SVGElement) { style.stroke=c; style.strokeWidth=w; }
        else style.boxShadow="inset 0 0 0 "+w+" "+c;
      }
      if (edit.fontFamily) style.fontFamily = edit.fontFamily;
      if (edit.fontWeight) style.fontWeight = String(edit.fontWeight);
      if (Number.isFinite(edit.radius)) style.borderRadius = edit.radius+"px";
    }
    window.__dogscFinishEdits = () => {
      for (const [el,text] of editedTexts) if (el.textContent !== text) el.textContent = text;
    };
  };
  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded",init,{once:true});
  else init();
})();
</script>)JS").arg(payload);
    const auto end = html.lastIndexOf("</body>", -1, Qt::CaseInsensitive);
    auto result = html;
    result.insert(end < 0 ? result.size() : end, script);
    return result;
}

QString templateDocument(const AnimationClip &clip) {
    // A self-contained HTML rendition lets a Mac project show a Windows title
    // without installing any Windows fonts or shipping a rendered video.
    using T = AnimationTemplate;
    if (clip.templateKind == T::customHtml)
        return clip.htmlSource;
    const auto accent = clip.accentColor.hexString();
    const auto bg = clip.backgroundColor.hexString();
    const auto fg = clip.textColor.hexString();
    QString layout, badge, title = clip.title.toHtmlEscaped();
    switch (clip.templateKind) {
    case T::lowerThird: layout = "border-left:1.6vw solid var(--accent)"; break;
    case T::headline: layout = "text-align:center;border-bottom:1vw solid var(--accent)"; break;
    case T::calloutBadge: badge = "<b class='dot'></b>"; break;
    case T::stepCounter: badge = "<b>" + clip.badgeText.toHtmlEscaped() + "</b>"; break;
    case T::quoteCard: title = "“" + title + "”"; layout = "font-family:serif"; break;
    case T::customHtml: break;
    }
    const auto alpha = QString::number(std::clamp(clip.backgroundOpacity, 0., 1.));
    const QString color = QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(bg.mid(1,2).toInt(nullptr,16)).arg(bg.mid(3,2).toInt(nullptr,16))
        .arg(bg.mid(5,2).toInt(nullptr,16)).arg(alpha);
    const auto css = QStringLiteral(R"CSS(<!doctype html><meta charset="utf-8"><meta name="dogsc-template" content="1">
<style>html,body{margin:0;height:100%;background:transparent}body{display:grid;place-items:center}
main{--accent:%1;font:600 6.8vw/1.2 system-ui,sans-serif;width:100%;box-sizing:border-box;
display:flex;align-items:center;padding:3.4vw 5vw;gap:3vw;border-radius:2.6vw;background:%2;color:%3;%4}
div{flex:1;min-width:0;overflow-wrap:anywhere;white-space:pre-wrap}small{display:block;font-size:4vw;opacity:.8;margin-top:1.2vw}
b{background:var(--accent);border-radius:50%;width:12vw;height:12vw;display:grid;place-items:center}
.dot{width:4vw;height:4vw}</style>)CSS").arg(accent,color,fg,layout);
    const auto secondary = clip.subtitle.isEmpty() ? QString{} :
        "<small data-param='subtitle'>" + clip.subtitle.toHtmlEscaped() + "</small>";
    const auto timing = scriptData({{"duration",clip.timing.duration},{"enter",clip.enterDuration},
                                    {"exit",clip.exitDuration},{"offset",clip.timeOffset},{"rate",clip.playbackRate}});
    return css + "<body><main>" + badge + "<div><span data-param='title'>" + title + "</span>" +
           secondary + "</div></main><script>const timing=" + timing + R"JS(;
window.dogsc={seek(time){
const t=(time-timing.offset)/Math.max(.1,timing.rate);
const clamp=n=>Math.min(1,Math.max(0,n));
const f=Math.min(timing.enter>0?clamp(t/timing.enter):1,timing.exit>0?clamp((timing.duration-t)/timing.exit):1);
const card=document.querySelector("main");card.style.opacity=f;card.style.translate="0 "+(1-f)*2+"vw";
}};</script></body>)JS";
}
} // namespace dogsc::PortableMotion
