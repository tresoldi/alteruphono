import { createAlteruPhono } from './alteruphono.js';

const $ = (id) => document.getElementById(id);
const show = (obj) => { $('out').textContent = JSON.stringify(obj, null, 2); };

async function boot() {
  try {
    const mod = await import('./alteruphono_em.js');
    const ap = await createAlteruPhono(mod.default || globalThis.AlteruPhonoModule);
    show(ap.buildInfo());
    $('btn-derive').onclick = () => show(ap.derive($('rules').value, $('form').value));
    $('btn-antecedents').onclick = () => show(ap.antecedents($('rules').value, $('form').value, 64));
    $('btn-check').onclick = () => show(ap.check($('rules').value, $('form').value, $('attested').value));
    $('btn-validate').onclick = () => {
      const first = $('rules').value.split('\n').map((s) => s.trim()).find((s) => s && !s.startsWith('#')) || '';
      show(ap.validate(first));
    };
  } catch (err) {
    $('out').textContent = `WASM bundle not built yet: ${err.message}\nRun: bash web/build-wasm.sh`;
  }
}

boot();
