import { createAlteruPhono } from './alteruphono.js';

const $ = (id) => document.getElementById(id);

const PRESETS = {
  ppn: {
    rules: [
      '[id=h-loss] h > :null:',
      '[id=glot-loss] ʔ > :null:',
      '[id=k-glottal] k > ʔ',
      '[id=t-velar] t > k',
      '[id=ng-merge] ŋ > n',
      '[id=fs-debucc] f|s > h',
      '[id=r-lateral] r > l',
    ].join('\n'),
    form: 'k u t u',
    tags: '',
    reflex: 'h a l a',
    latents: 0,
    proto: 't a ŋ a t a',
    attested: 'k a n a k a',
    pairs: [
      'path\th a l a\ta l a',
      'rain\tʔ u h a\tu a',
      'eat\tk a i\tʔ a i',
      'person\tt a ŋ a t a\tk a n a k a',
      'house\tf a l e\th a l e',
      'wrong\ts a l a\th a l a',
      'hear\tr o ŋ o\tl o n o',
      'eye\tm a t a\tm a k a',
      'sacred\tt a p u\tk a p u',
      'louse\tk u t u\tʔ u k u',
    ].join('\n'),
  },
  ptg: {
    rules: [
      '[id=affr] ts > s',
      '[id=coda-drop] C[-nasal] > :null: / _ #',
      '[id=nas-harm] V > @1[+nasal] / _ C[+nasal]',
      '[id=p-len] p > m / V[+nasal] _',
      '[id=t-len] t > n / V[+nasal] _',
    ].join('\n'),
    form: 'p o t i r',
    tags: '',
    reflex: 'p o t i',
    latents: 0,
    proto: 't s a t a',
    attested: 's a t a',
    pairs: [
      'fire\tt s a t a\ts a t a',
      'flower\tp o t i r\tp o t i',
      'eye\tt s e s a\ts e s a',
    ].join('\n'),
  },
  quechua: {
    rules: ['@max_onset 1', '[id=coda-p] p > ɸ / _.coda', '[id=coda-k] k > x / _.coda'].join('\n'),
    form: 'a p j a',
    tags: '',
    reflex: 'a ɸ j a',
    latents: 0,
    proto: 'a p j a',
    attested: 'a ɸ j a',
    pairs: 'soft\ta p j a\ta ɸ j a\none\ts u k\ts u x',
  },
  italian: {
    rules: '[id=open-diph] ˈɛ > j ˈɛ / _.open.stressed',
    form: 'p ˈɛ d e',
    tags: '',
    reflex: 'p j ˈɛ d e',
    latents: 0,
    proto: 'p ˈɛ d e',
    attested: 'p j ˈɛ d e',
    pairs: 'foot\tp ˈɛ d e\tp j ˈɛ d e\niron\tf ˈɛ r r o\tf ˈɛ r r o\npedestrian\tp e d ˈo n e\tp e d ˈo n e',
  },
  kikuyu: {
    rules: '[id=dahl] k > ɣ / _ V C[-voiced]',
    form: 'k o t ɛ m a',
    tags: '',
    reflex: 'ɣ o t ɛ m a',
    latents: 0,
    proto: 'k o t ɛ m a',
    attested: 'ɣ o t ɛ m a',
    pairs: [
      'chair\tk e t e\tɣ e t e',
      'to_cut\tk o t ɛ m a\tɣ o t ɛ m a',
      'fat_oil\tk u t a\tɣ u t a',
      'to_teach\tk o ɾ o t a\tk o ɾ o t a',
      'to_buy\tk o ɣ o ɾ a\tk o ɣ o ɾ a',
    ].join('\n'),
  },
  sinitic: {
    rules: [
      '[id=glottal-rise] V > @1[+rising] / _ ʔ',
      '[id=fric-fall] V > @1[+falling] / _ h',
      '[id=coda-loss] ʔ|h > :null:',
      '[id=yang-reg] V[+tone_55] > @1[+tone_21] / C[+voiced] _',
      '[id=devoice] {b|d|g} > {p|t|k}',
      '[id=labiodent-opt][optional][prob=0.6] p > f / _ j u',
    ].join('\n'),
    form: 'p j u',
    tags: '',
    reflex: 'p ǎ',
    latents: 1,
    proto: 'b a⁵⁵',
    attested: 'p a²¹',
    pairs: 'yang\tb a⁵⁵\tp a²¹\nyin\tp a⁵⁵\tp a⁵⁵\nrise\tp a ʔ\tp ǎ\nfall\tp a h\tp â',
  },
  pie: {
    rules: [
      '[id=col2] e > a / h₂ _',
      '[id=col3] e > o / h₃ _',
      '[id=comp-len] V > @1[+long] / _ h₁|h₂|h₃ C',
      '[id=loss] h₁|h₂|h₃ > :null:',
    ].join('\n'),
    form: 'h₂ e k',
    tags: '',
    reflex: 'a k',
    latents: 1,
    proto: 'h₂ e k',
    attested: 'a k',
    pairs: 'sharp\th₂ e k\ta k\nbone\th₃ e s t\to s t',
  },
  morpheme: {
    rules: [
      '[id=lenition][block-morpheme] p > b / V _ V',
      '[id=fuse] + > :null:',
    ].join('\n'),
    form: 'r e + p u t a',
    tags: '',
    reflex: 'r e p u t a',
    latents: 1,
    proto: 'r e + p u t a',
    attested: 'r e p u t a',
    pairs: 'prefixed\tr e + p u t a\tr e p u t a\nplain\ta p a\ta b a',
  },
};

let ap = null;
let lastFocused = $('rules');

function esc(s) {
  return String(s ?? '')
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

function renderError(el, res) {
  el.innerHTML = `<div class="result-error">${esc(res.code || 'error')}: ${esc(res.error || 'unknown error')}</div>`;
}

function renderStages(el, res) {
  if (!res.ok) return renderError(el, res);
  const stages = res.stages || [];
  const finalForm = stages.length ? stages[stages.length - 1].form : '';
  const fired = stages.filter((s) => s.changed).length;
  let html = `<div class="summary-bar">
    <span>output: <b>${esc(finalForm)}</b></span>
    <span>laws applied: <b>${fired}</b> / ${Math.max(0, stages.length - 1)}</span>
  </div>`;
  html += `<div class="scroll"><table class="data"><thead><tr>
    <th>#</th><th>Law ID</th><th>Rule</th><th>Form</th><th>Applied</th>
  </tr></thead><tbody>`;
  stages.forEach((st, idx) => {
    const cls = st.changed ? ' class="changed"' : '';
    html += `<tr${cls}>
      <td class="num">${idx}</td>
      <td>${idx === 0 ? 'input' : esc(st.id || `L${idx}`)}</td>
      <td>${idx === 0 ? '—' : esc(st.rule)}</td>
      <td>${esc(st.form)}</td>
      <td>${idx === 0 ? '—' : st.changed ? '<span class="badge-ok">yes</span>' : 'no'}</td>
    </tr>`;
  });
  html += '</tbody></table></div>';
  el.innerHTML = html;
}

function renderDist(el, res, showComplete = false) {
  if (!res.ok) return renderError(el, res);
  const entries = res.entries || [];
  const compHtml = showComplete
    ? `<span>search: <b class="${res.complete ? 'badge-ok' : 'badge-warn'}">${res.complete ? 'exhaustive' : 'truncated at limit'}</b></span>`
    : '';
  let html = `<div class="summary-bar">
    <span>candidates: <b>${entries.length}</b></span>
    <span>Shannon entropy H: <b>${Number(res.entropy_bits).toFixed(3)} bits</b></span>
    <span>total mass: <b>${Number(res.total_mass).toFixed(4)}</b></span>
    ${compHtml}
  </div>`;
  html += `<div class="scroll"><table class="data"><thead><tr>
    <th>#</th><th>Form</th><th class="num">Probability</th><th class="num">log P</th>
  </tr></thead><tbody>`;
  entries.forEach((e, idx) => {
    const pct = Math.max(0, Math.min(100, e.prob * 100));
    html += `<tr>
      <td class="num">${idx + 1}</td>
      <td>${esc(e.form)}</td>
      <td class="num">${Number(e.prob).toFixed(4)}<span class="prob-bar-wrap"><span class="prob-bar-fill" style="width:${pct.toFixed(1)}%"></span></span></td>
      <td class="num">${Number(e.log_prob).toFixed(3)}</td>
    </tr>`;
  });
  html += '</tbody></table></div>';
  el.innerHTML = html;
}

function renderCheck(el, res) {
  if (!res.ok) return renderError(el, res);
  const badge = res.regular
    ? '<span class="badge-ok">regular</span>'
    : `<span class="badge-err">irregular (${res.residue.length} residue)</span>`;
  let html = `<div class="summary-bar">
    <span>status: ${badge}</span>
    <span>derived: <b>${esc(res.derived)}</b></span>
    <span>gap cost: <b>${Number(res.gap ?? 0.55).toFixed(2)}</b></span>
  </div>`;
  if (res.residue && res.residue.length > 0) {
    html += `<div class="scroll"><table class="data"><thead><tr>
      <th>Position</th><th>Derived</th><th>Attested</th>
    </tr></thead><tbody>`;
    res.residue.forEach((r) => {
      html += `<tr><td class="num">${r.position}</td><td>${esc(r.derived)}</td><td>${esc(r.attested)}</td></tr>`;
    });
    html += '</tbody></table></div>';
  }
  el.innerHTML = html;
}

function renderAudit(el, res) {
  if (!res.ok) return renderError(el, res);
  const pct = res.total > 0 ? ((res.regular / res.total) * 100).toFixed(1) : '0.0';
  let html = `<div class="summary-bar">
    <span>regular: <b class="${res.irregular === 0 ? 'badge-ok' : 'badge-warn'}">${res.regular} / ${res.total} (${pct}%)</b></span>
    <span>irregular: <b>${res.irregular}</b></span>
  </div>`;
  html += `<div class="scroll"><table class="data"><thead><tr>
    <th>Law ID</th><th>Rule</th><th class="num">Forms changed</th><th>Status</th>
  </tr></thead><tbody>`;
  (res.laws || []).forEach((l) => {
    html += `<tr${l.idle ? ' class="idle"' : ''}>
      <td>${esc(l.id)}</td><td>${esc(l.rule)}</td><td class="num">${l.applied}</td>
      <td>${l.idle ? '<span class="badge-warn">idle</span>' : 'active'}</td>
    </tr>`;
  });
  html += '</tbody></table></div>';
  if (res.entries && res.entries.length > 0) {
    html += `<div class="scroll" style="margin-top:10px"><table class="data"><thead><tr>
      <th>Set ID</th><th>Status</th><th class="num">Residue count</th>
    </tr></thead><tbody>`;
    res.entries.forEach((e) => {
      html += `<tr>
        <td>${esc(e.id)}</td>
        <td>${e.regular ? '<span class="badge-ok">regular</span>' : '<span class="badge-err">irregular</span>'}</td>
        <td class="num">${e.residue_count}</td>
      </tr>`;
    });
    html += '</tbody></table></div>';
  }
  el.innerHTML = html;
}

function renderChronology(el, res) {
  if (!res.ok) return renderError(el, res);
  const orderStr = (res.best_order || []).map((o) => o.id).join(' → ');
  let html = `<div class="summary-bar">
    <span>given score: <b>${res.given_score} / ${res.total}</b></span>
    <span>best score: <b class="badge-ok">${res.best_score} / ${res.total}</b></span>
    <span>optimal orders: <b>${res.optimal_orders}</b> (${res.orders_evaluated} evaluated, ${res.exhaustive ? 'exhaustive' : 'local search'})</span>
  </div>
  <p class="cascade-hint">Best order: <code>${esc(orderStr)}</code></p>`;
  html += `<div class="scroll"><table class="data"><thead><tr>
    <th>Earlier</th><th>Later</th><th>Status</th><th class="num">Margin</th><th>Interactions (F/B/CF/CB)</th><th>Supporting</th>
  </tr></thead><tbody>`;
  (res.precedences || []).forEach((pr) => {
    const inter = pr.interactions || {};
    const status = pr.established
      ? '<span class="badge-ok">established</span>'
      : '<span class="badge-warn">undetermined</span>';
    html += `<tr${pr.established ? ' class="changed"' : ''}>
      <td>${esc(pr.earlier_id)} (<code>${esc(pr.earlier_rule)}</code>)</td>
      <td>${esc(pr.later_id)} (<code>${esc(pr.later_rule)}</code>)</td>
      <td>${status}</td>
      <td class="num">${pr.margin}</td>
      <td>${inter.feeding || 0} / ${inter.bleeding || 0} / ${inter.counterfeeding || 0} / ${inter.counterbleeding || 0}</td>
      <td>${esc((pr.supporting || []).join(', '))}</td>
    </tr>`;
  });
  html += '</tbody></table></div>';
  el.innerHTML = html;
}

function renderDiagnosis(el, res) {
  if (!res.ok) return renderError(el, res);
  const dirLabel = res.direction > 0 ? '+1 (natural)' : res.direction < 0 ? '-1 (unnatural)' : '0 (neutral)';
  const tele = res.likely_telescoped
    ? `<span class="badge-warn">yes</span> (${esc(res.suggested_intermediate || 'multi-step')})`
    : '<span class="badge-ok">no</span>';
  const distStr = res.merkmal_distance === null || res.merkmal_distance === undefined
    ? 'n/a'
    : Number(res.merkmal_distance).toFixed(4);
  el.innerHTML = `<div class="summary-bar">
    <span>P(natural): <b>${Number(res.naturalness_prob).toFixed(3)}</b></span>
    <span>uncertainty H: <b>${Number(res.uncertainty).toFixed(3)} bits</b></span>
    <span>direction: <b>${dirLabel}</b></span>
    <span>telescoped: ${tele}</span>
  </div>
  <div class="scroll"><table class="data"><tbody>
    <tr><th>Source → Target</th><td>${esc(res.source_seg || '—')} → ${esc(res.target_seg || '—')}</td></tr>
    <tr><th>merkmal distance</th><td>${distStr}</td></tr>
    <tr><th>Feature delta</th><td>${res.feature_delta}</td></tr>
    <tr><th>Summary</th><td>${esc(res.summary)}</td></tr>
  </tbody></table></div>`;
}

function renderFeatures(el, fa, fb, dist) {
  if (!fa.ok) return renderError(el, fa);
  let html = `<div class="summary-bar">
    <span>segment A: <b>${esc(fa.grapheme)}</b> (${fa.features.length} features${fa.partial ? ', partial' : ''})</span>`;
  if (dist && dist.ok) {
    html += `<span>merkmal distance(${esc(fa.grapheme)}, ${esc(fb.grapheme)}): <b>${Number(dist.distance).toFixed(4)}</b> (${dist.comparable ? 'comparable' : 'incomparable'})</span>`;
  }
  html += '</div>';
  html += `<div class="chip-list">${fa.features.map((f) => `<span class="chip">${esc(f)}</span>`).join('')}</div>`;
  if (fb && fb.ok) {
    html += `<p class="cascade-hint">Features of <code>${esc(fb.grapheme)}</code>:</p>`;
    html += `<div class="chip-list">${fb.features.map((f) => `<span class="chip">${esc(f)}</span>`).join('')}</div>`;
  }
  el.innerHTML = html;
}

function setupUI() {
  // Track last focused input for IPA keyboard
  document.addEventListener('focusin', (ev) => {
    if (ev.target && (ev.target.tagName === 'TEXTAREA' || (ev.target.tagName === 'INPUT' && ev.target.type === 'text'))) {
      lastFocused = ev.target;
    }
  });

  // IPA keyboard insertion
  $('ipa-grid').addEventListener('click', (ev) => {
    const btn = ev.target.closest('button');
    if (!btn || !lastFocused) return;
    const ch = btn.dataset.char !== undefined ? btn.dataset.char : btn.textContent;
    const start = lastFocused.selectionStart ?? lastFocused.value.length;
    const end = lastFocused.selectionEnd ?? lastFocused.value.length;
    lastFocused.value = lastFocused.value.slice(0, start) + ch + lastFocused.value.slice(end);
    lastFocused.focus();
    const pos = start + ch.length;
    lastFocused.setSelectionRange(pos, pos);
  });

  // Tabs
  $('tabs').addEventListener('click', (ev) => {
    const tab = ev.target.closest('.tab');
    if (!tab) return;
    document.querySelectorAll('.tab').forEach((t) => t.classList.toggle('on', t === tab));
    document.querySelectorAll('.tab-content').forEach((c) => {
      c.hidden = c.id !== `tab-${tab.dataset.tab}`;
    });
  });

  // Presets
  document.querySelectorAll('[data-preset]').forEach((btn) => {
    btn.addEventListener('click', () => {
      const p = PRESETS[btn.dataset.preset];
      if (!p) return;
      $('rules').value = p.rules;
      $('der-form').value = p.form;
      $('der-tags').value = p.tags;
      $('ant-reflex').value = p.reflex;
      $('ant-latents').value = String(p.latents);
      $('chk-proto').value = p.proto;
      $('chk-attested').value = p.attested;
      $('aud-pairs').value = p.pairs;
      $('chr-pairs').value = p.pairs;
    });
  });

  // Rule diagnosis presets
  document.querySelectorAll('[data-diag]').forEach((btn) => {
    btn.addEventListener('click', () => {
      $('diag-rule').value = btn.dataset.diag;
      if (ap) renderDiagnosis($('diag-result'), ap.diagnoseRule($('diag-rule').value));
    });
  });

  // Provenance toggle
  $('fp-toggle').addEventListener('click', () => {
    $('fp-panel').hidden = !$('fp-panel').hidden;
  });
}

async function boot() {
  setupUI();
  try {
    const mod = await import('./alteruphono_em.js');
    ap = await createAlteruPhono(mod.default || globalThis.AlteruPhonoModule);
    const info = ap.buildInfo();
    $('version').textContent = `v${info.version}`;
    $('status-text').textContent =
      'Running locally in WebAssembly from the C99 libalteruphono core (merkmal CC-BY tables). No input leaves your browser.';
    $('fp-short').textContent = info.merkmal_fingerprint
      ? info.merkmal_fingerprint.slice(0, 12)
      : info.version;
    $('fp-payload').textContent = JSON.stringify(info, null, 2);

    document.querySelectorAll('button:disabled').forEach((b) => {
      b.disabled = false;
    });

    $('btn-derive').onclick = () =>
      renderStages($('der-result'), ap.deriveTagged($('rules').value, $('der-form').value, $('der-tags').value));
    $('btn-derive-prob').onclick = () =>
      renderDist($('der-result'), ap.deriveProb($('rules').value, $('der-form').value, $('der-tags').value, 256));
    $('btn-derive-dist').onclick = () =>
      renderDist($('der-dist-result'), ap.deriveDist($('rules').value, $('der-dist-input').value, $('der-tags').value, 256));
    $('btn-ant-prob').onclick = () =>
      renderDist(
        $('ant-result'),
        ap.antecedentsProb(
          $('rules').value,
          $('ant-reflex').value,
          $('ant-tags').value,
          Number($('ant-latents').value) || 0,
          Number($('ant-limit').value) || 64,
        ),
        true,
      );
    $('btn-check').onclick = () =>
      renderCheck(
        $('chk-result'),
        ap.checkTagged($('rules').value, $('chk-proto').value, $('chk-attested').value, $('chk-tags').value),
      );
    $('btn-audit').onclick = () =>
      renderAudit($('aud-result'), ap.audit($('rules').value, $('aud-pairs').value));
    $('btn-chron').onclick = () =>
      renderChronology($('chr-result'), ap.inferChronology($('rules').value, $('chr-pairs').value, 8));
    $('btn-diag').onclick = () =>
      renderDiagnosis($('diag-result'), ap.diagnoseRule($('diag-rule').value));
    $('btn-feat').onclick = () => {
      const a = $('feat-a').value.trim();
      const b = $('feat-b').value.trim();
      const fa = ap.features(a);
      const fb = b ? ap.features(b) : null;
      const dist = b ? ap.distance(a, b) : null;
      renderFeatures($('feat-result'), fa, fb, dist);
    };

    // Run initial derivation so the page shows live output immediately
    $('btn-derive').click();
  } catch (err) {
    $('status-banner').classList.add('warn');
    $('status-text').innerHTML =
      `WASM bundle not compiled yet (<code>${esc(err.message)}</code>). Build locally with <code>bash web/build-wasm.sh</code> (requires Emscripten). Presets and rule syntax remain browsable below.`;
  }
}

boot();
