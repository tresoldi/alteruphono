#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>

extern SEXP r_ap_version(void);
extern SEXP r_ap_build_info(void);
extern SEXP r_ap_validate(SEXP rule_sexp);
extern SEXP r_ap_features(SEXP grapheme_sexp);
extern SEXP r_ap_distance(SEXP a_sexp, SEXP b_sexp);
extern SEXP r_ap_forward(SEXP rule_sexp, SEXP seq_sexp);
extern SEXP r_ap_backward(SEXP rule_sexp, SEXP seq_sexp);
extern SEXP r_ap_derive(SEXP rules_sexp, SEXP form_sexp);
extern SEXP r_ap_antecedents(SEXP rules_sexp, SEXP reflex_sexp, SEXP limit_sexp, SEXP max_latents_sexp);
extern SEXP r_ap_check(SEXP rules_sexp, SEXP proto_sexp, SEXP attested_sexp);
extern SEXP r_ap_replay_window(SEXP rule_sexp, SEXP input_sexp, SEXP expected_sexp);

static const R_CallMethodDef CallEntries[] = {
    {"r_ap_version",       (DL_FUNC) &r_ap_version,       0},
    {"r_ap_build_info",    (DL_FUNC) &r_ap_build_info,    0},
    {"r_ap_validate",      (DL_FUNC) &r_ap_validate,      1},
    {"r_ap_features",      (DL_FUNC) &r_ap_features,      1},
    {"r_ap_distance",      (DL_FUNC) &r_ap_distance,      2},
    {"r_ap_forward",       (DL_FUNC) &r_ap_forward,       2},
    {"r_ap_backward",      (DL_FUNC) &r_ap_backward,      2},
    {"r_ap_derive",        (DL_FUNC) &r_ap_derive,        2},
    {"r_ap_antecedents",   (DL_FUNC) &r_ap_antecedents,   4},
    {"r_ap_check",         (DL_FUNC) &r_ap_check,         3},
    {"r_ap_replay_window", (DL_FUNC) &r_ap_replay_window, 3},
    {NULL, NULL, 0}
};

void R_init_alteruphono(DllInfo *dll)
{
    R_registerRoutines(dll, NULL, CallEntries, NULL, NULL);
    R_useDynamicSymbols(dll, FALSE);
}
