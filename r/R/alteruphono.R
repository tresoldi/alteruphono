alteruphono_version <- function() {
  .Call("r_ap_version", PACKAGE = "alteruphono")
}

alteruphono_build_info <- function() {
  .Call("r_ap_build_info", PACKAGE = "alteruphono")
}

validate_rule <- function(rule) {
  .Call("r_ap_validate", as.character(rule), PACKAGE = "alteruphono")
}

grapheme_features <- function(grapheme) {
  .Call("r_ap_features", as.character(grapheme), PACKAGE = "alteruphono")
}

segment_distance <- function(a, b) {
  .Call("r_ap_distance", as.character(a), as.character(b), PACKAGE = "alteruphono")
}

apply_forward <- function(rule, sequence) {
  .Call("r_ap_forward", as.character(rule), as.character(sequence), PACKAGE = "alteruphono")
}

apply_backward <- function(rule, sequence) {
  .Call("r_ap_backward", as.character(rule), as.character(sequence), PACKAGE = "alteruphono")
}

derive_cascade <- function(rules, form) {
  .Call("r_ap_derive", as.character(rules), as.character(form), PACKAGE = "alteruphono")
}

cascade_antecedents <- function(rules, reflex, limit = 64L, max_latents = 0L) {
  .Call("r_ap_antecedents", as.character(rules), as.character(reflex),
        as.integer(limit), as.integer(max_latents), PACKAGE = "alteruphono")
}

check_cascade <- function(rules, proto, attested) {
  .Call("r_ap_check", as.character(rules), as.character(proto), as.character(attested),
        PACKAGE = "alteruphono")
}

replay_window <- function(rule, input_tokens, expected_tokens = NULL) {
  exp_arg <- if (is.null(expected_tokens)) NULL else as.character(expected_tokens)
  .Call("r_ap_replay_window", as.character(rule), as.character(input_tokens), exp_arg,
        PACKAGE = "alteruphono")
}
