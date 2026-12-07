// Palette switch for the Nocturne mockups.
//
// The mockups are drawn in the dark palette. When the sepia palette is picked,
// this script swaps each dark color for its sepia partner in inline styles,
// SVG colors and <style> blocks, and swaps them back for dark.
//
//   ?palette=sepia     open a page in sepia (or ?palette=dark)
//   ?bare              hide the switch, for screenshots
//
// The choice is remembered in this browser and passed to the screens shown
// in frames on the spec page. Parts marked data-palette-keep keep their colors
// (photos, the previews of each palette). Parts marked data-only="dark" or
// data-only="sepia" show only in that palette.
(function () {
  "use strict";

  // Dark color -> sepia color, for backgrounds, borders, lines and text.
  var SEPIA = {
    "#0a0b0e": "#c8b998", "#0b0c0f": "#cbbd9c",
    "#101216": "#fbf7ee", "#14161b": "#e9dfc8", "#191b21": "#efe6d2",
    "#1b1e24": "#f6f0e2", "#1c2027": "#ddd0b3", "#1d2027": "#f2ead8",
    "#1f232b": "#d8cab0", "#20232a": "#ece2cc", "#22252d": "#e8ddc5",
    "#262a33": "#e5d9bf", "#2a2e37": "#ddd0b2", "#2c313b": "#d3c4a4",
    "#2f3440": "#e6d6b2", "#343945": "#cdbd9c", "#3a3f4b": "#c4b38f",
    "#4a505c": "#ae9b76", "#5b6372": "#977f5c", "#6b7382": "#8f7a58",
    "#8b93a1": "#7a6347", "#9aa3b2": "#6d573d", "#aab2bf": "#5f4a33",
    "#c9d0db": "#47372a", "#cfd5de": "#433325", "#e6e8ec": "#33261a",
    "#f3f4f6": "#2a1f15",
    // accent and its partners
    "#f5c542": "#c98a1e", "#ffd970": "#b57716", "#1a1606": "#1e1406",
    "#3a3420": "#ecd8a4", "#c9bfa0": "#6a5232", "#5a4a1c": "#d8b56e",
    // status and accent choices
    "#59b48a": "#3f7d55", "#2f5a46": "#9fc4a8", "#e0804a": "#b0532a",
    "#5a3520": "#e2b39a", "#d9605a": "#b3443d", "#5b9bd5": "#36689c",
    "#6aa9ff": "#2f64b0", "#a58bdb": "#7356a8"
  };
  // The accent as text or icon ink is darker than as a fill, so it stays readable on paper.
  var SEPIA_INK = { "#f5c542": "#93600f", "#ffd970": "#7a4e0b" };
  var RGBA = [[/rgba\(\s*170\s*,\s*178\s*,\s*191\s*,/g, "rgba(95,74,51,"]];

  var KEY = "nocturne-palette";
  var params = new URLSearchParams(location.search);
  var framed = window.self !== window.top;
  var saved = null;
  var current = "dark";

  function swapValue(value, ink) {
    value = value.replace(/#[0-9a-fA-F]{6}\b/g, function (hex) {
      var h = hex.toLowerCase();
      return (ink && SEPIA_INK[h]) || SEPIA[h] || hex;
    });
    RGBA.forEach(function (r) { value = value.replace(r[0], r[1]); });
    return value;
  }

  // Swap colors declaration by declaration, so `color` gets the ink variant.
  function swapDeclarations(text) {
    return text.replace(/([a-zA-Z-]+)(\s*:\s*)([^;{}"]+)/g, function (m, prop, sep, value) {
      var p = prop.toLowerCase();
      return prop + sep + swapValue(value, p === "color" || p.indexOf("--ink") === 0);
    });
  }

  function kept(el) {
    return el.closest && el.closest("[data-palette-keep]");
  }

  function collect() {
    saved = [];
    document.querySelectorAll("[style]").forEach(function (el) {
      if (!kept(el)) saved.push([el, "style", el.getAttribute("style")]);
    });
    ["fill", "stroke", "stop-color"].forEach(function (a) {
      document.querySelectorAll("[" + a + "]").forEach(function (el) {
        if (!kept(el)) saved.push([el, a, el.getAttribute(a)]);
      });
    });
    document.querySelectorAll("style:not([data-palette-own])").forEach(function (el) {
      saved.push([el, "#text", el.textContent]);
    });
  }

  function apply(palette) {
    palette = palette === "sepia" ? "sepia" : "dark";
    if (palette === current && saved) return;
    if (!saved) {
      if (palette === "dark") { current = "dark"; mark(); return; }
      collect();
    }
    saved.forEach(function (s) {
      var el = s[0], attr = s[1], value = s[2];
      if (palette === "sepia") {
        value = attr === "style" || attr === "#text" ? swapDeclarations(value)
          : swapValue(value, attr === "stroke" || attr === "fill");
      }
      if (attr === "#text") el.textContent = value; else el.setAttribute(attr, value);
    });
    current = palette;
    mark();
  }

  function mark() {
    document.documentElement.setAttribute("data-palette", current);
    var sw = document.getElementById("palette-switch");
    if (sw) sw.querySelectorAll("button").forEach(function (b) {
      b.setAttribute("aria-pressed", String(b.getAttribute("data-p") === current));
    });
    // Keep the palette when following links to other mockups.
    document.querySelectorAll("a[href]").forEach(function (a) {
      var href = a.getAttribute("href");
      if (!/^[^:?#]+\.html(\?[^#]*)?(#.*)?$/.test(href)) return;
      var path = href.replace(/[?#].*$/, "");
      var hash = (href.match(/#.*$/) || [""])[0];
      a.setAttribute("href", path + (current === "sepia" ? "?palette=sepia" : "") + hash);
    });
    document.querySelectorAll("iframe").forEach(tell);
  }

  function tell(frame) {
    try { frame.contentWindow.postMessage({ nocturnePalette: current }, "*"); } catch (e) {}
  }

  function choose(palette) {
    apply(palette);
    try { localStorage.setItem(KEY, current); } catch (e) {}
  }

  function addSwitch() {
    var css = document.createElement("style");
    css.setAttribute("data-palette-own", "");
    css.textContent =
      "html[data-palette=sepia] [data-only=dark],html:not([data-palette=sepia]) [data-only=sepia]{display:none!important}" +
      "#palette-switch{position:fixed;right:16px;bottom:16px;z-index:2147483647;display:flex;align-items:center;gap:2px;" +
      "padding:3px;background:rgba(20,20,20,.82);color:#fff;font:500 12px/1 system-ui,sans-serif;box-shadow:0 2px 10px rgba(0,0,0,.35)}" +
      "#palette-switch span{padding:0 8px 0 6px;opacity:.75}" +
      "#palette-switch button{font:inherit;color:inherit;background:transparent;border:0;padding:7px 12px;cursor:pointer}" +
      "#palette-switch button[aria-pressed=true]{background:#fff;color:#111}" +
      "#palette-switch button:focus-visible{outline:2px solid #fff;outline-offset:1px}";
    document.head.appendChild(css);
    if (framed || params.has("bare")) return;
    var sw = document.createElement("div");
    sw.id = "palette-switch";
    sw.setAttribute("role", "group");
    sw.setAttribute("aria-label", "Mockup palette");
    sw.innerHTML = '<span>Palette</span><button type="button" data-p="dark">Dark</button>' +
      '<button type="button" data-p="sepia">Sepia</button>';
    sw.addEventListener("click", function (e) {
      var b = e.target.closest("button");
      if (b) choose(b.getAttribute("data-p"));
    });
    document.body.appendChild(sw);
  }

  window.addEventListener("message", function (e) {
    if (e.data && typeof e.data.nocturnePalette === "string") apply(e.data.nocturnePalette);
  });
  window.addEventListener("load", function () { document.querySelectorAll("iframe").forEach(tell); });
  document.addEventListener("load", function (e) {
    if (e.target.tagName === "IFRAME") tell(e.target);
  }, true);

  var start = params.get("palette");
  if (!start) { try { start = localStorage.getItem(KEY); } catch (e) {} }
  addSwitch();
  apply(start || "dark");
})();
