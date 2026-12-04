#!/usr/bin/env python3
"""
Compare les RTT du test ping-pong entre plusieurs logs (ex. reel vs Renode).

Usage :
    python3 compareRtt.py ping_reel.log ping_renode.log
    python3 compareRtt.py ping_reel.log ping_renode.log --skip 1 --csv rtt.csv
    python3 compareRtt.py ping_reel.log ping_renode.log --html rapport.html

Lit les lignes du type :  "PONG 12 recu, RTT = 13 ticks = 396 us"
et les lignes "PING n perdu".

Affiche les statistiques en millisecondes et genere un rapport HTML avec des
graphiques comparatifs (par defaut : rtt_comparaison.html, a ouvrir dans un
navigateur ; aucune bibliotheque a installer).
"""
import argparse
import csv
import html
import json
import math
import os
import re
import statistics as st

RTT_RE = re.compile(r"PONG\s+(\d+)\s+recu,\s*RTT\s*=\s*(\d+)\s*ticks\s*=\s*(\d+)\s*us")
LOST_RE = re.compile(r"PING\s+(\d+)\s+perdu")


def parse(path):
    rtts, lost = {}, set()
    with open(path, errors="replace") as f:
        for line in f:
            m = RTT_RE.search(line)
            if m:
                rtts[int(m.group(1))] = (int(m.group(2)), int(m.group(3)))
                continue
            m = LOST_RE.search(line)
            if m:
                lost.add(int(m.group(1)))
    return rtts, lost


def fmt_ms(x):
    """Temps donne en secondes -> affiche en millisecondes, 4 chiffres significatifs."""
    ms = x * 1000
    if ms == 0:
        return "0 ms"
    dec = max(0, 3 - math.floor(math.log10(abs(ms))))
    return f"{ms:.{dec}f} ms"


def label_of(path):
    """ping_reel.log -> reel ; ping_renode.log -> renode."""
    name = re.sub(r"\.log(\.\d+)?$", "", os.path.basename(path))
    return name[5:] if name.startswith("ping_") else name


def stats(rtts, lost, skip):
    seqs = sorted(s for s in rtts if s > skip)
    sec = [rtts[s][1] / 1e6 for s in seqs]
    sent = max(list(rtts) + list(lost)) if (rtts or lost) else 0
    r = {"seqs": seqs, "sec": sec, "recus": len(rtts), "perdus": len(lost), "envoyes": sent}
    if sec:
        r.update(moyen=st.mean(sec), median=st.median(sec), min=min(sec), max=max(sec),
                 ecart=st.stdev(sec) if len(sec) > 1 else 0.0, distinctes=len(set(sec)))
    return r


def resume(name, s, skip):
    print(f"\n=== {name} ===")
    if not s["sec"]:
        print("  aucune mesure RTT trouvee")
        return
    print(f"  pongs recus           : {s['recus']}")
    print(f"  pings perdus (logges) : {s['perdus']}")
    if s["envoyes"]:
        print(f"  taux de livraison     : {100 * s['recus'] / s['envoyes']:.1f} % (sur {s['envoyes']} pings)")
    print(f"  mesures utilisees     : {len(s['sec'])} (les {skip} premieres ignorees)")
    print(f"  RTT moyen             : {fmt_ms(s['moyen'])}")
    print(f"  RTT median            : {fmt_ms(s['median'])}")
    print(f"  RTT min / max         : {fmt_ms(s['min'])} / {fmt_ms(s['max'])}")
    if len(s["sec"]) > 1:
        print(f"  ecart-type            : {fmt_ms(s['ecart'])}")
    print(f"  valeurs distinctes    : {s['distinctes']}")


def write_html(path, sources, skip):
    data = [{"label": lab, "file": os.path.basename(p), "seqs": s["seqs"], "sec": s["sec"]}
            for p, lab, s in sources if s["sec"]]

    # Tuiles : RTT moyen de chaque source + rapport entre les deux premieres
    tiles = "".join(
        f'<div class="tile"><div class="tile-k"><span class="sw" style="background:var(--series-{i + 1})"></span>'
        f'RTT moyen – {html.escape(lab)}</div><div class="tile-v">{fmt_ms(s["moyen"])}</div>'
        f'<div class="tile-s">médiane {fmt_ms(s["median"])}</div></div>'
        for i, (_, lab, s) in enumerate(x for x in sources if x[2]["sec"]))
    ok = [x for x in sources if x[2]["sec"]]
    if len(ok) >= 2:
        a, b = ok[0], ok[1]
        hi, lo = (a, b) if a[2]["moyen"] >= b[2]["moyen"] else (b, a)
        ratio = hi[2]["moyen"] / lo[2]["moyen"]
        tiles += (f'<div class="tile"><div class="tile-k">Écart</div>'
                  f'<div class="tile-v">× {ratio:.0f}</div>'
                  f'<div class="tile-s">RTT moyen {html.escape(hi[1])} / {html.escape(lo[1])}</div></div>')

    rows = [("Pongs reçus", lambda s: str(s["recus"])),
            ("Pings perdus (loggés)", lambda s: str(s["perdus"])),
            ("Taux de livraison", lambda s: f'{100 * s["recus"] / s["envoyes"]:.1f} %' if s["envoyes"] else "–"),
            (f"Mesures utilisées ({skip} première(s) ignorée(s))", lambda s: str(len(s["sec"]))),
            ("RTT moyen", lambda s: fmt_ms(s["moyen"]) if s["sec"] else "–"),
            ("RTT médian", lambda s: fmt_ms(s["median"]) if s["sec"] else "–"),
            ("RTT min", lambda s: fmt_ms(s["min"]) if s["sec"] else "–"),
            ("RTT max", lambda s: fmt_ms(s["max"]) if s["sec"] else "–"),
            ("Écart-type", lambda s: fmt_ms(s["ecart"]) if s["sec"] else "–"),
            ("Valeurs distinctes", lambda s: str(s["distinctes"]) if s["sec"] else "–")]
    head = "".join(f"<th>{html.escape(lab)}</th>" for _, lab, _ in sources)
    body = "".join("<tr><td>" + html.escape(n) + "</td>" +
                   "".join(f"<td>{f(s)}</td>" for _, _, s in sources) + "</tr>" for n, f in rows)

    page = TEMPLATE.replace("%%FILES%%", " · ".join(html.escape(os.path.basename(p)) for p, _, _ in sources)) \
                   .replace("%%TILES%%", tiles).replace("%%HEAD%%", head).replace("%%BODY%%", body) \
                   .replace("%%DATA%%", json.dumps(data))
    with open(path, "w", encoding="utf-8") as f:
        f.write(page)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("logs", nargs="+", help="fichiers .log de la carte ping")
    ap.add_argument("--skip", type=int, default=1,
                    help="ignorer les N premiers echanges (echauffement, defaut 1)")
    ap.add_argument("--csv", help="exporter toutes les mesures dans ce CSV")
    ap.add_argument("--html", default="rtt_comparaison.html",
                    help="rapport HTML avec graphiques (defaut : rtt_comparaison.html)")
    ap.add_argument("--no-html", action="store_true", help="ne pas generer le rapport HTML")
    a = ap.parse_args()

    data = {p: parse(p) for p in a.logs}
    sources = [(p, label_of(p), stats(rtts, lost, a.skip)) for p, (rtts, lost) in data.items()]
    for p, _, s in sources:
        resume(p, s, a.skip)

    if a.csv:
        with open(a.csv, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["source", "seq", "rtt_ticks", "rtt_us", "rtt_ms"])
            for p, (rtts, _) in data.items():
                for s in sorted(rtts):
                    w.writerow([p, s, *rtts[s], rtts[s][1] / 1e3])
        print(f"\nCSV ecrit : {a.csv}")

    if not a.no_html:
        write_html(a.html, sources, a.skip)
        print(f"\nGraphiques : {a.html}  (a ouvrir dans un navigateur : open {a.html})")


TEMPLATE = r"""<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Comparaison RTT ping-pong</title>
<style>
:root {
  color-scheme: light;
  --page: #f9f9f7; --surface: #fcfcfb; --ink: #0b0b0b; --ink-2: #52514e; --muted: #898781;
  --grid: #e1e0d9; --axis: #c3c2b7; --ring: rgba(11,11,11,0.10);
  --series-1: #2a78d6; --series-2: #eb6834; --series-3: #1baf7a; --series-4: #eda100;
}
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) {
    color-scheme: dark;
    --page: #0d0d0d; --surface: #1a1a19; --ink: #f0efec; --ink-2: #c3c2b7; --muted: #898781;
    --grid: #2c2c2a; --axis: #383835; --ring: rgba(255,255,255,0.10);
    --series-1: #3987e5; --series-2: #d95926; --series-3: #199e70; --series-4: #c98500;
  }
}
:root[data-theme="dark"] {
  color-scheme: dark;
  --page: #0d0d0d; --surface: #1a1a19; --ink: #f0efec; --ink-2: #c3c2b7; --muted: #898781;
  --grid: #2c2c2a; --axis: #383835; --ring: rgba(255,255,255,0.10);
  --series-1: #3987e5; --series-2: #d95926; --series-3: #199e70; --series-4: #c98500;
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--page); color: var(--ink);
  font: 15px/1.5 system-ui, -apple-system, "Segoe UI", sans-serif; }
main { max-width: 980px; margin: 0 auto; padding: 32px 16px 48px; }
h1 { font-size: 24px; margin: 0 0 4px; }
h2 { font-size: 17px; margin: 0 0 2px; }
.sub { color: var(--ink-2); margin: 0 0 24px; }
.note { color: var(--ink-2); font-size: 13px; margin: 0 0 12px; }
.tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 12px; margin-bottom: 20px; }
.tile, .card { background: var(--surface); border: 1px solid var(--ring); border-radius: 10px; }
.tile { padding: 14px 16px; }
.tile-k { color: var(--ink-2); font-size: 13px; display: flex; align-items: center; gap: 6px; }
.tile-v { font-size: 26px; font-weight: 600; margin-top: 2px; }
.tile-s { color: var(--muted); font-size: 12px; }
.sw { width: 10px; height: 10px; border-radius: 3px; display: inline-block; flex: none; }
.card { padding: 18px 18px 12px; margin-bottom: 20px; position: relative; }
.legend { display: flex; gap: 16px; flex-wrap: wrap; font-size: 13px; color: var(--ink-2); margin: 6px 0 4px; }
.legend span { display: inline-flex; align-items: center; gap: 6px; }
svg { display: block; width: 100%; overflow: visible; }
svg text { fill: var(--muted); font-size: 11px; font-variant-numeric: tabular-nums; }
svg .lbl { fill: var(--ink-2); font-size: 12px; font-weight: 600; }
.tip { position: absolute; pointer-events: none; background: var(--surface); color: var(--ink);
  border: 1px solid var(--ring); border-radius: 8px; padding: 8px 10px; font-size: 12px;
  box-shadow: 0 4px 14px rgba(0,0,0,.12); display: none; white-space: nowrap; z-index: 2; }
.tip b { display: block; margin-bottom: 2px; }
.tip div { display: flex; align-items: center; gap: 6px; }
table { width: 100%; border-collapse: collapse; font-size: 14px; }
th, td { text-align: right; padding: 7px 10px; border-bottom: 1px solid var(--grid); font-variant-numeric: tabular-nums; }
th:first-child, td:first-child { text-align: left; color: var(--ink-2); }
th { color: var(--ink); font-weight: 600; }
.scroll { overflow-x: auto; }
</style>
</head>
<body>
<main>
  <h1>Comparaison du RTT ping-pong</h1>
  <p class="sub">Temps aller-retour (RTT) d'un ping et de sa réponse, en millisecondes (1 ms = 0,001 s). Fichiers : %%FILES%%</p>

  <div class="tiles">%%TILES%%</div>

  <section class="card">
    <h2>RTT de chaque échange</h2>
    <p class="note">Échelle logarithmique : chaque ligne de la grille vaut 10 fois la précédente, pour voir toutes les sources sur le même graphique.</p>
    <div class="legend" id="leg1"></div>
    <div id="c1"></div>
  </section>

  <section class="card">
    <h2>Répartition des mesures</h2>
    <p class="note">Un point par échange. Le trait vertical marque la médiane. Plus les points sont étalés, plus le RTT varie.</p>
    <div id="c2"></div>
  </section>

  <section class="card">
    <h2>Tableau récapitulatif</h2>
    <div class="scroll"><table><thead><tr><th></th>%%HEAD%%</tr></thead><tbody>%%BODY%%</tbody></table></div>
  </section>
</main>
<script>
const DATA = %%DATA%%;
const NS = "http://www.w3.org/2000/svg";
const col = i => `var(--series-${i + 1})`;

// Les mesures sont en secondes dans DATA ; on les affiche en millisecondes.
function fmt(x) {
  const ms = x * 1000;
  if (ms === 0) return "0 ms";
  const d = Math.max(0, 3 - Math.floor(Math.log10(Math.abs(ms))));
  return ms.toFixed(d) + " ms";
}
function tickLabel(v) {
  const ms = v * 1000;
  return (ms >= 1 ? ms.toFixed(0) : ms.toFixed(-Math.floor(Math.log10(ms) + 1e-9))) + " ms";
}
function el(tag, attrs, parent) {
  const e = document.createElementNS(NS, tag);
  for (const k in attrs) e.setAttribute(k, attrs[k]);
  if (parent) parent.appendChild(e);
  return e;
}
const all = DATA.flatMap(d => d.sec);
const lo = Math.pow(10, Math.floor(Math.log10(Math.min(...all))));
const hi = Math.pow(10, Math.ceil(Math.log10(Math.max(...all))));
function logScale(a, b) { const la = Math.log10(lo), lb = Math.log10(hi); return v => a + (Math.log10(v) - la) / (lb - la) * (b - a); }
function decades() { const t = []; for (let v = lo; v <= hi * 1.0001; v *= 10) t.push(v); return t; }
function minors() { const t = []; for (let v = lo; v < hi; v *= 10) for (const m of [2, 5]) t.push(v * m); return t; }

function tipFor(card) {
  let t = card.querySelector(".tip");
  if (!t) { t = document.createElement("div"); t.className = "tip"; card.appendChild(t); }
  return t;
}
function placeTip(tip, card, x, y) {
  const r = card.getBoundingClientRect();
  tip.style.display = "block";
  let left = x - r.left + 14, top = y - r.top + 14;
  if (left + tip.offsetWidth > r.width - 8) left = x - r.left - tip.offsetWidth - 14;
  tip.style.left = left + "px"; tip.style.top = top + "px";
}

// Légende
document.getElementById("leg1").innerHTML = DATA.map((d, i) =>
  `<span><span class="sw" style="background:${col(i)}"></span>${d.label}</span>`).join("");

function chart1() {
  const host = document.getElementById("c1"); host.innerHTML = "";
  const direct = DATA.length <= 2;
  const W = host.clientWidth, H = 320, m = { l: 64, r: direct ? 8 + 7 * Math.max(...DATA.map(d => d.label.length)) : 16, t: 10, b: 34 };
  const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, height: H, role: "img",
    "aria-label": "RTT de chaque échange, échelle logarithmique" }, host);
  const seqAll = DATA.flatMap(d => d.seqs);
  const x0 = Math.min(...seqAll), x1 = Math.max(...seqAll);
  const X = s => m.l + (x1 === x0 ? 0.5 : (s - x0) / (x1 - x0)) * (W - m.l - m.r);
  const Y = logScale(H - m.b, m.t);
  for (const v of minors()) el("line", { x1: m.l, x2: W - m.r, y1: Y(v), y2: Y(v), stroke: "var(--grid)", "stroke-width": 1, "stroke-dasharray": "2 3" }, svg);
  for (const v of decades()) {
    el("line", { x1: m.l, x2: W - m.r, y1: Y(v), y2: Y(v), stroke: "var(--grid)", "stroke-width": 1 }, svg);
    el("text", { x: m.l - 8, y: Y(v) + 4, "text-anchor": "end" }, svg).textContent = tickLabel(v);
  }
  el("line", { x1: m.l, x2: W - m.r, y1: H - m.b, y2: H - m.b, stroke: "var(--axis)" }, svg);
  const step = Math.max(1, Math.ceil((x1 - x0) / Math.max(2, Math.floor((W - m.l - m.r) / 60))));
  for (let s = x0; s <= x1; s += step)
    el("text", { x: X(s), y: H - m.b + 18, "text-anchor": "middle" }, svg).textContent = s;
  el("text", { x: (m.l + W - m.r) / 2, y: H - 2, "text-anchor": "middle" }, svg).textContent = "Numéro de l'échange";

  DATA.forEach((d, i) => {
    const pts = d.seqs.map((s, k) => [X(s), Y(d.sec[k])]);
    el("polyline", { points: pts.map(p => p.join(",")).join(" "), fill: "none", stroke: col(i),
      "stroke-width": 2, "stroke-linejoin": "round", "stroke-linecap": "round" }, svg);
    for (const p of pts) el("circle", { cx: p[0], cy: p[1], r: 3, fill: col(i), stroke: "var(--surface)", "stroke-width": 1.5 }, svg);
    const last = pts[pts.length - 1];
    if (direct) el("text", { x: last[0] + 10, y: last[1] + 4, class: "lbl" }, svg).textContent = d.label;
  });

  // Survol : ligne verticale + infobulle
  const card = host.closest(".card"), tip = tipFor(card);
  const cross = el("line", { y1: m.t, y2: H - m.b, stroke: "var(--axis)", "stroke-width": 1, visibility: "hidden" }, svg);
  const dots = DATA.map((d, i) => el("circle", { r: 5, fill: col(i), stroke: "var(--surface)", "stroke-width": 2, visibility: "hidden" }, svg));
  const hit = el("rect", { x: m.l, y: m.t, width: W - m.l - m.r, height: H - m.t - m.b, fill: "transparent" }, svg);
  hit.addEventListener("pointermove", ev => {
    const r = svg.getBoundingClientRect(), px = (ev.clientX - r.left) * (W / r.width);
    const s = Math.round(x0 + (px - m.l) / (W - m.l - m.r) * (x1 - x0));
    cross.setAttribute("x1", X(s)); cross.setAttribute("x2", X(s)); cross.setAttribute("visibility", "visible");
    let rowsHtml = "";
    DATA.forEach((d, i) => {
      const k = d.seqs.indexOf(s);
      if (k < 0) { dots[i].setAttribute("visibility", "hidden"); return; }
      dots[i].setAttribute("cx", X(s)); dots[i].setAttribute("cy", Y(d.sec[k])); dots[i].setAttribute("visibility", "visible");
      rowsHtml += `<div><span class="sw" style="background:${col(i)}"></span>${d.label} : ${fmt(d.sec[k])}</div>`;
    });
    tip.innerHTML = `<b>Échange ${s}</b>` + (rowsHtml || "<div>pas de mesure</div>");
    placeTip(tip, card, ev.clientX, ev.clientY);
  });
  hit.addEventListener("pointerleave", () => { tip.style.display = "none"; cross.setAttribute("visibility", "hidden"); dots.forEach(c => c.setAttribute("visibility", "hidden")); });
}

function chart2() {
  const host = document.getElementById("c2"); host.innerHTML = "";
  const W = host.clientWidth, row = 70, m = { l: 20 + 7 * Math.max(...DATA.map(d => d.label.length)), r: 24, t: 6, b: 34 };
  const H = m.t + row * DATA.length + m.b;
  const svg = el("svg", { viewBox: `0 0 ${W} ${H}`, height: H, role: "img",
    "aria-label": "Répartition des RTT par source, échelle logarithmique" }, host);
  const X = logScale(m.l, W - m.r);
  for (const v of minors()) el("line", { x1: X(v), x2: X(v), y1: m.t, y2: H - m.b, stroke: "var(--grid)", "stroke-dasharray": "2 3" }, svg);
  for (const v of decades()) {
    el("line", { x1: X(v), x2: X(v), y1: m.t, y2: H - m.b, stroke: "var(--grid)" }, svg);
    el("text", { x: X(v), y: H - m.b + 18, "text-anchor": "middle" }, svg).textContent = tickLabel(v);
  }
  el("line", { x1: m.l, x2: W - m.r, y1: H - m.b, y2: H - m.b, stroke: "var(--axis)" }, svg);
  el("text", { x: (m.l + W - m.r) / 2, y: H - 2, "text-anchor": "middle" }, svg).textContent = "RTT (millisecondes)";
  const card = host.closest(".card"), tip = tipFor(card);
  DATA.forEach((d, i) => {
    const cy = m.t + row * i + row / 2;
    el("text", { x: m.l - 12, y: cy + 4, "text-anchor": "end", class: "lbl" }, svg).textContent = d.label;
    // dispersion verticale déterministe pour éviter que les points se superposent
    d.sec.forEach((v, k) => {
      const jitter = ((k * 37) % 11 - 5) * 3;
      const c = el("circle", { cx: X(v), cy: cy + jitter, r: 4, fill: col(i), "fill-opacity": 0.85,
        stroke: "var(--surface)", "stroke-width": 1.5 }, svg);
      const h = el("circle", { cx: X(v), cy: cy + jitter, r: 9, fill: "transparent" }, svg);
      h.addEventListener("pointermove", ev => {
        c.setAttribute("r", 6);
        tip.innerHTML = `<b>${d.label} – échange ${d.seqs[k]}</b><div>RTT : ${fmt(v)}</div>`;
        placeTip(tip, card, ev.clientX, ev.clientY);
      });
      h.addEventListener("pointerleave", () => { c.setAttribute("r", 4); tip.style.display = "none"; });
    });
    const sorted = [...d.sec].sort((a, b) => a - b), n = sorted.length;
    const med = n % 2 ? sorted[(n - 1) / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2;
    el("line", { x1: X(med), x2: X(med), y1: cy - 24, y2: cy + 24, stroke: "var(--ink)", "stroke-width": 2, "stroke-linecap": "round" }, svg);
    el("text", { x: X(med), y: cy - 28, "text-anchor": "middle" }, svg).textContent = "médiane " + fmt(med);
  });
}
function draw() { chart1(); chart2(); }
draw();
let rt; window.addEventListener("resize", () => { clearTimeout(rt); rt = setTimeout(draw, 120); });
</script>
</body>
</html>
"""

if __name__ == "__main__":
    main()
