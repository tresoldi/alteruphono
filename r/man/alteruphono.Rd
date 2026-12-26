\name{alteruphono}
\alias{alteruphono_version}
\alias{alteruphono_build_info}
\alias{validate_rule}
\alias{grapheme_features}
\alias{segment_distance}
\alias{apply_forward}
\alias{apply_backward}
\alias{derive_cascade}
\alias{cascade_antecedents}
\alias{check_cascade}
\alias{replay_window}
\title{Sound Change Rules, Derivations, and Checking via libalteruphono}
\description{
Thin R interface to the C99 \code{libalteruphono} engine built on \code{merkmal}'s
CC-BY-4.0 \code{descriptive} feature system.
}
\usage{
alteruphono_version()
alteruphono_build_info()
validate_rule(rule)
grapheme_features(grapheme)
segment_distance(a, b)
apply_forward(rule, sequence)
apply_backward(rule, sequence)
derive_cascade(rules, form)
cascade_antecedents(rules, reflex, limit = 64L)
check_cascade(rules, proto, attested)
replay_window(rule, input_tokens, expected_tokens = NULL)
}
\arguments{
\item{rule}{Single character string containing an alteruphono sound-change rule.}
\item{rules}{Character vector of ordered sound-change rules (a cascade).}
\item{sequence}{Space-separated segment sequence (with \code{#} boundaries).}
\item{form}{Space-separated form without edge boundaries.}
\item{reflex}{Space-separated attested daughter form.}
\item{proto}{Space-separated proto-form.}
\item{attested}{Space-separated attested form.}
\item{grapheme, a, b}{Single IPA segment string.}
\item{limit}{Maximum number of verified antecedents to return per stage.}
\item{input_tokens}{Space-separated local-window tokens.}
\item{expected_tokens}{Optional space-separated expected window output.}
}
\value{
Character vectors, logical flags, numeric distances, or named lists mirroring
the Python, C CLI, and WebAssembly interfaces.
}
