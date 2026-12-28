/* Thin JavaScript wrapper around the Emscripten-compiled alteruphono WASM module. */

export async function createAlteruPhono(moduleFactory) {
  const mod = await moduleFactory();
  const callJson = (name, argTypes, args) => {
    const ptr = mod.ccall(name, 'number', argTypes, args);
    if (!ptr) {
      throw new Error(`alteruphono WASM OOM in ${name}`);
    }
    try {
      return JSON.parse(mod.UTF8ToString(ptr));
    } finally {
      mod.ccall('alteruphono_free', null, ['number'], [ptr]);
    }
  };
  return {
    version: () => mod.ccall('alteruphono_version', 'string', [], []),
    buildInfo: () => callJson('alteruphono_build_info', [], []),
    validate: (rule) => callJson('alteruphono_validate', ['string'], [rule]),
    features: (grapheme) => callJson('alteruphono_features', ['string'], [grapheme]),
    distance: (a, b) => callJson('alteruphono_distance', ['string', 'string'], [a, b]),
    forward: (rule, sequence) =>
      callJson('alteruphono_forward', ['string', 'string'], [rule, sequence]),
    backward: (rule, sequence) =>
      callJson('alteruphono_backward', ['string', 'string'], [rule, sequence]),
    derive: (rulesText, form) =>
      callJson('alteruphono_derive', ['string', 'string'], [rulesText, form]),
    deriveTagged: (rulesText, form, tagsText = '') =>
      callJson(
        'alteruphono_derive_tagged',
        ['string', 'string', 'string'],
        [rulesText, form, tagsText],
      ),
    deriveProb: (rulesText, form, tagsText = '', maxStates = 256) =>
      callJson(
        'alteruphono_derive_prob',
        ['string', 'string', 'string', 'number'],
        [rulesText, form, tagsText, maxStates],
      ),
    deriveDist: (rulesText, formsText, tagsText = '', maxStates = 256) =>
      callJson(
        'alteruphono_derive_dist',
        ['string', 'string', 'string', 'number'],
        [rulesText, formsText, tagsText, maxStates],
      ),
    antecedents: (rulesText, reflex, limit = 64) =>
      callJson('alteruphono_antecedents', ['string', 'string', 'number'], [rulesText, reflex, limit]),
    antecedentsLatent: (rulesText, reflex, maxLatents = 2, limit = 64) =>
      callJson(
        'alteruphono_antecedents_latent',
        ['string', 'string', 'number', 'number'],
        [rulesText, reflex, maxLatents, limit],
      ),
    antecedentsProb: (rulesText, reflex, tagsText = '', maxLatents = 0, limit = 64) =>
      callJson(
        'alteruphono_antecedents_prob',
        ['string', 'string', 'string', 'number', 'number'],
        [rulesText, reflex, tagsText, maxLatents, limit],
      ),
    check: (rulesText, proto, attested) =>
      callJson('alteruphono_check', ['string', 'string', 'string'], [rulesText, proto, attested]),
    checkTagged: (rulesText, proto, attested, tagsText = '') =>
      callJson(
        'alteruphono_check_tagged',
        ['string', 'string', 'string', 'string'],
        [rulesText, proto, attested, tagsText],
      ),
    audit: (rulesText, pairsText) =>
      callJson('alteruphono_audit', ['string', 'string'], [rulesText, pairsText]),
    inferChronology: (rulesText, pairsText, maxExhaustive = 8) =>
      callJson(
        'alteruphono_infer_chronology',
        ['string', 'string', 'number'],
        [rulesText, pairsText, maxExhaustive],
      ),
    replayWindow: (rule, inputTokens, expectedTokens = '') =>
      callJson(
        'alteruphono_replay_window',
        ['string', 'string', 'string'],
        [rule, inputTokens, expectedTokens],
      ),
    diagnoseRule: (rule) => callJson('alteruphono_diagnose_rule', ['string'], [rule]),
  };
}
