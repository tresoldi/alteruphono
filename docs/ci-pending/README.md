# CI workflows waiting to be installed

This environment's token cannot push files under `.github/workflows/`
(no `workflow` scope). The workflows here are kept so they are not lost.
To install one, the maintainer moves it into place and pushes with their
own credentials:

    git mv docs/ci-pending/pip-install.yml .github/workflows/pip-install.yml

- `pip-install.yml`: installs alteruphono with pip from a fresh clone,
  beside a pinned merkmal 1.0.0 checkout, editable and in place, and runs
  the Python tests against each install (`scripts/check_pip_install.sh`).
  Written for probatio's install report (2026-12-24).
