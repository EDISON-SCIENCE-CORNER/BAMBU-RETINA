#pragma once
// Small Lottie (.tgs) player used by the setup page for sticker previews + conversion.
const char LOTTIE_JS[] PROGMEM = R"LOTTIE(// Minimal Lottie renderer (subset): precomps, shape/null layers, parenting, transforms,
// keyframes (bezier easing, hold, spatial), sh/el/rc, gr, fl, st, tm. Canvas 2D.
(function () {
  function bez(x1, y1, x2, y2, x) {           // cubic-bezier easing y(x)
    let t = x;
    for (let i = 0; i < 8; i++) {
      const cx = 3 * x1 * t * (1 - t) * (1 - t) + 3 * x2 * t * t * (1 - t) + t * t * t - x;
      const dx = 3 * x1 * (1 - t) * (1 - t) + 6 * (x2 - x1) * t * (1 - t) + 3 * (1 - x2) * t * t;
      if (Math.abs(cx) < 1e-6) break;
      if (Math.abs(dx) < 1e-6) break;
      t -= cx / dx;
      t = Math.min(1, Math.max(0, t));
    }
    return 3 * y1 * t * (1 - t) * (1 - t) + 3 * y2 * t * t * (1 - t) + t * t * t;
  }
  const first = v => Array.isArray(v) ? v[0] : v;
  function lerp(a, b, t) {
    if (typeof a === 'number') return a + (b - a) * t;
    if (Array.isArray(a)) return a.map((x, i) => lerp(x, b[i], t));
    if (a && a.v) return { c: a.c, i: lerp(a.i, b.i, t), o: lerp(a.o, b.o, t), v: lerp(a.v, b.v, t) };
    return a;
  }
  function val(p, f) {
    if (!p) return undefined;
    if (p.a !== 1) return unwrapShape(p.k);
    const k = p.k;
    if (f <= k[0].t) return unwrapShape(k[0].s);
    for (let i = 0; i < k.length - 1; i++) {
      const a = k[i], b = k[i + 1];
      if (f < b.t) {
        const s = unwrapShape(a.s), e = unwrapShape(a.e !== undefined ? a.e : b.s);
        if (a.h === 1 || e === undefined) return s;
        let u = (f - a.t) / (b.t - a.t);
        if (a.o && a.i) u = bez(first(a.o.x), first(a.o.y), first(a.i.x), first(a.i.y), u);
        if (a.to && a.ti && Array.isArray(s) && (a.to.some(x => x) || a.ti.some(x => x))) {
          const p0 = s, p1 = s.map((x, j) => x + (a.to[j] || 0)), p2 = e.map((x, j) => x + (a.ti[j] || 0)), p3 = e;
          return p0.map((_, j) => { const m = 1 - u; return m * m * m * p0[j] + 3 * m * m * u * p1[j] + 3 * m * u * u * p2[j] + u * u * u * p3[j]; });
        }
        return lerp(s, e, u);
      }
    }
    const last = k[k.length - 1];
    if (last.s !== undefined) return unwrapShape(last.s);
    const prev = k[k.length - 2];
    return unwrapShape(prev.e !== undefined ? prev.e : prev.s);
  }
  function unwrapShape(s) { return (Array.isArray(s) && s.length && s[0] && s[0].v) ? s[0] : s; }

  function trMatrix(t, f) {                     // returns DOMMatrix + opacity
    const m = new DOMMatrix();
    let p;
    if (t.p && t.p.s) p = [val(t.p.x, f), val(t.p.y, f)]; else p = val(t.p, f) || [0, 0];
    const a = val(t.a, f) || [0, 0], s = val(t.s, f) || [100, 100];
    const r = val(t.r, f) || 0;
    m.translateSelf(p[0], p[1]);
    if (r) m.rotateSelf(r);
    m.scaleSelf(s[0] / 100, s[1] / 100);
    m.translateSelf(-a[0], -a[1]);
    const o = t.o ? val(t.o, f) : 100;
    return { m, o: (o === undefined ? 100 : o) / 100 };
  }

  function shapePath(sh) {                      // {i,o,v,c} -> Path2D
    const P = new Path2D(), v = sh.v, i = sh.i, o = sh.o, n = v.length;
    if (!n) return P;
    P.moveTo(v[0][0], v[0][1]);
    const seg = (a, b) => P.bezierCurveTo(v[a][0] + o[a][0], v[a][1] + o[a][1], v[b][0] + i[b][0], v[b][1] + i[b][1], v[b][0], v[b][1]);
    for (let k = 1; k < n; k++) seg(k - 1, k);
    if (sh.c) { seg(n - 1, 0); P.closePath(); }
    return P;
  }
  function ellipseShape(p, s) {
    const K = 0.5522847, rx = s[0] / 2, ry = s[1] / 2, x = p[0], y = p[1];
    return { c: true, v: [[x, y - ry], [x + rx, y], [x, y + ry], [x - rx, y]],
      o: [[rx * K, 0], [0, ry * K], [-rx * K, 0], [0, -ry * K]],
      i: [[-rx * K, 0], [0, -ry * K], [rx * K, 0], [0, ry * K]] };
  }
  function rectShape(p, s) {
    const x = p[0] - s[0] / 2, y = p[1] - s[1] / 2;
    const z = [0, 0];
    return { c: true, v: [[x, y], [x + s[0], y], [x + s[0], y + s[1]], [x, y + s[1]]], i: [z, z, z, z], o: [z, z, z, z] };
  }
  // flatten bezier shape into polyline points
  function flatten(sh) {
    const v = sh.v, i = sh.i, o = sh.o, n = v.length, pts = [];
    if (!n) return pts;
    pts.push(v[0]);
    const seg = (a, b) => {
      const p0 = v[a], p1 = [v[a][0] + o[a][0], v[a][1] + o[a][1]], p2 = [v[b][0] + i[b][0], v[b][1] + i[b][1]], p3 = v[b];
      for (let k = 1; k <= 24; k++) { const t = k / 24, m = 1 - t;
        pts.push([m*m*m*p0[0]+3*m*m*t*p1[0]+3*m*t*t*p2[0]+t*t*t*p3[0], m*m*m*p0[1]+3*m*m*t*p1[1]+3*m*t*t*p2[1]+t*t*t*p3[1]]); }
    };
    for (let k = 1; k < n; k++) seg(k - 1, k);
    if (sh.c) seg(n - 1, 0);
    return pts;
  }
  function trimPoly(pts, s, e, off) {           // s,e in 0..1, off in turns
    const L = [0]; for (let k = 1; k < pts.length; k++) L.push(L[k - 1] + Math.hypot(pts[k][0] - pts[k - 1][0], pts[k][1] - pts[k - 1][1]));
    const tot = L[L.length - 1]; if (tot <= 0) return [];
    let a = s + off, b = e + off;
    if (Math.abs(e - s) >= 0.9999) return [pts];
    if (Math.abs(e - s) < 1e-4) return [];
    if (a > b) [a, b] = [b, a];
    const out = [];
    const piece = (u0, u1) => {                // u in 0..1 (no wrap)
      const d0 = u0 * tot, d1 = u1 * tot, seg = [];
      const at = d => { let k = 1; while (k < L.length - 1 && L[k] < d) k++; const f = (d - L[k - 1]) / ((L[k] - L[k - 1]) || 1); return [pts[k - 1][0] + (pts[k][0] - pts[k - 1][0]) * f, pts[k - 1][1] + (pts[k][1] - pts[k - 1][1]) * f]; };
      seg.push(at(d0)); for (let k = 0; k < L.length; k++) if (L[k] > d0 && L[k] < d1) seg.push(pts[k]); seg.push(at(d1));
      out.push(seg);
    };
    a = a - Math.floor(a); b = a + (e - s > 0 ? (e - s) : (s - e));
    if (b <= 1) piece(a, b); else { piece(a, 1); piece(0, b - 1); }
    return out;
  }
  function polyPath(polys) { const P = new Path2D(); polys.forEach(pl => { pl.forEach((p, k) => k ? P.lineTo(p[0], p[1]) : P.moveTo(p[0], p[1])); }); return P; }

  // collect geometry of items[0..end) in this group's frame. returns array of {path, open?}
  function gather(items, end, f) {
    let geo = [];                               // entries: {shape} or {poly}
    for (let k = 0; k < end; k++) {
      const it = items[k]; if (it.hd) continue;
      if (it.ty === 'sh') geo.push({ shape: val(it.ks, f) });
      else if (it.ty === 'el') geo.push({ shape: ellipseShape(val(it.p, f), val(it.s, f)) });
      else if (it.ty === 'rc') geo.push({ shape: rectShape(val(it.p, f), val(it.s, f)) });
      else if (it.ty === 'gr') {
        const tr = it.it.find(x => x.ty === 'tr');
        const sub = gather(it.it, it.it.length, f);
        const M = tr ? trMatrix(tr, f).m : new DOMMatrix();
        sub.forEach(g => geo.push({ path: g.path || toPath(g), m: M.multiply(g.m || new DOMMatrix()) }));
      } else if (it.ty === 'tm') {
        const s = val(it.s, f) / 100, e = val(it.e, f) / 100, o = (val(it.o, f) || 0) / 360;
        geo = geo.map(g => {
          if (!g.shape) return g;               // can't trim already-built nested paths (rare)
          return { poly: trimPoly(flatten(g.shape), s, e, o) };
        });
      }
    }
    return geo;
  }
  function toPath(g) { if (g.path) return g.path; if (g.poly) return polyPath(g.poly); return shapePath(g.shape); }
  function buildPath(geo) {
    const P = new Path2D();
    geo.forEach(g => { const p = toPath(g); if (g.m) P.addPath(p, g.m); else P.addPath(p); });
    return P;
  }
  // nested gather must also trim nested shapes: handle by trimming inside the group gather (done above),
  // since gather() is recursive and tm inside a group applies to that group's shapes.

  function renderItems(ctx, items, M, alpha, f) {
    for (let k = items.length - 1; k >= 0; k--) {
      const it = items[k]; if (it.hd) continue;
      if (it.ty === 'gr') {
        const tr = it.it.find(x => x.ty === 'tr');
        const T = tr ? trMatrix(tr, f) : { m: new DOMMatrix(), o: 1 };
        renderItems(ctx, it.it, M.multiply(T.m), alpha * T.o, f);
      } else if (it.ty === 'gf') {                // gradient fill (linear / radial)
        const geo = gather(items, k, f);
        if (!geo.length) continue;
        const P = buildPath(geo);
        const o = (val(it.o, f) ?? 100) / 100 * alpha;
        if (o <= 0) continue;
        const sp = val(it.s, f), ep = val(it.e, f), n = it.g.p, raw = val(it.g.k, f);
        let gr;
        if (it.t === 2) gr = ctx.createRadialGradient(sp[0], sp[1], 0, sp[0], sp[1], Math.hypot(ep[0] - sp[0], ep[1] - sp[1]) || 1);
        else gr = ctx.createLinearGradient(sp[0], sp[1], ep[0], ep[1]);
        const aStops = [];
        for (let j = n * 4; j + 1 < raw.length; j += 2) aStops.push([raw[j], raw[j + 1]]);
        const alphaAt = x => {
          if (!aStops.length) return 1;
          if (x <= aStops[0][0]) return aStops[0][1];
          for (let j = 1; j < aStops.length; j++) if (x <= aStops[j][0]) {
            const [x0, a0] = aStops[j - 1], [x1, a1] = aStops[j]; return a0 + (a1 - a0) * ((x - x0) / ((x1 - x0) || 1)); }
          return aStops[aStops.length - 1][1];
        };
        for (let j = 0; j < n; j++) {
          const off = Math.min(1, Math.max(0, raw[j * 4]));
          const r = Math.round(raw[j * 4 + 1] * 255), g = Math.round(raw[j * 4 + 2] * 255), bl = Math.round(raw[j * 4 + 3] * 255);
          gr.addColorStop(off, `rgba(${r},${g},${bl},${alphaAt(off)})`);
        }
        ctx.setTransform(M);
        ctx.globalAlpha = Math.min(1, o);
        ctx.fillStyle = gr;
        ctx.fill(P, it.r === 2 ? 'evenodd' : 'nonzero');
      } else if (it.ty === 'fl' || it.ty === 'st') {
        const geo = gather(items, k, f);
        if (!geo.length) continue;
        const P = buildPath(geo);
        const c = val(it.c, f), o = (val(it.o, f) ?? 100) / 100 * alpha;
        if (o <= 0) continue;
        ctx.setTransform(M);
        ctx.globalAlpha = Math.min(1, o);
        const col = `rgb(${Math.round(c[0] * 255)},${Math.round(c[1] * 255)},${Math.round(c[2] * 255)})`;
        if (it.ty === 'fl') { ctx.fillStyle = col; ctx.fill(P, it.r === 2 ? 'evenodd' : 'nonzero'); }
        else {
          const w = val(it.w, f); if (!w) continue;
          ctx.strokeStyle = col; ctx.lineWidth = w;
          ctx.lineCap = ['butt', 'butt', 'round', 'square'][it.lc || 1];
          ctx.lineJoin = ['miter', 'miter', 'round', 'bevel'][it.lj || 1];
          ctx.miterLimit = it.ml || 4;
          ctx.stroke(P);
        }
      }
    }
  }

  function layerMatrix(layer, byInd, f) {
    let T = trMatrix(layer.ks, f).m;
    let p = layer.parent, guard = 0;
    while (p !== undefined && byInd[p] && guard++ < 50) {
      T = trMatrix(byInd[p].ks, f).m.multiply(T);
      p = byInd[p].parent;
    }
    return T;
  }

  function renderComp(ctx, layers, assets, M, alpha, f) {
    const byInd = {}; layers.forEach(l => byInd[l.ind] = l);
    for (let k = layers.length - 1; k >= 0; k--) {
      const L = layers[k];
      if (L.hd || f < L.ip || f >= L.op) continue;
      if (L.ty !== 4 && L.ty !== 0) continue;
      const LM = M.multiply(layerMatrix(L, byInd, f));
      const o = (val(L.ks.o, f) ?? 100) / 100 * alpha;
      if (o <= 0) continue;
      if (L.ty === 4) renderItems(ctx, L.shapes, LM, o, f);
      else {
        const a = assets.find(x => x.id === L.refId);
        const ft = (f - (L.st || 0)) / (L.sr || 1);
        if (a) {
          ctx.save();
          if (L.w && L.h) { ctx.setTransform(LM); ctx.beginPath(); ctx.rect(0, 0, L.w, L.h); ctx.clip(); }
          renderComp(ctx, a.layers, assets, LM, o, ft);
          ctx.restore();
        }
      }
    }
  }

  window.renderLottie = function (ctx, anim, frame, size) {
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, size, size);
    const M = new DOMMatrix().scaleSelf(size / anim.w, size / anim.h);
    renderComp(ctx, anim.layers, anim.assets || [], M, 1, frame);
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.globalAlpha = 1;
  };
})();
)LOTTIE";
