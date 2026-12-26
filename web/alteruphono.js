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
    antecedents: (rulesText, reflex, limit = 64) =>
      callJson('alteruphono_antecedents', ['string', 'string', 'number'], [rulesText, reflex, limit]),
    antecedentsLatent: (rulesText, reflex, maxLatents = 2, limit = 64) =>
      callJson(
        'alteruphono_antecedents_latent',
        ['string', 'string', 'number', 'number'],
        [rulesText, reflex, maxLatents, limit],
      ),
    check: (rulesText, proto, attested) =>
      callJson('alteruphono_check', ['string', 'string', 'string'], [rulesText, proto, attested]),
    replayWindow: (rule, inputTokens, expectedTokens = '') =>
      callJson(
        'alteruphono_replay_window',
        ['string', 'string', 'string'],
        [rule, inputTokens, expectedTokens],
      ),
  };
}
