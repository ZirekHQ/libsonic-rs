# libsonic

Safe Rust port of Sonic, the pitch-synchronous speech speed, pitch and volume changer. Published as the `libsonic` crate and a Python wheel.

# Layout
- `src/lib.rs`: the whole library; `unsafe_code = "forbid"` comes from `[workspace.lints.rust]`.
- `tests/sonic_parity.rs` and `tests/sonic_golden.tsv`: output must stay sample-exact with the C reference pinned in `tests/c/SONIC_REF`. Never regenerate the goldens to make a test pass.
- `tests/c/`, `scripts/check-c-golden.sh`: rebuild the C reference and compare against the goldens.
- `python/`: the PyO3 wheel (`python/README.md`). `benches/`: `divan` benchmarks.

# Verification
- `cargo fmt --all -- --check`
- `cargo clippy --workspace --all-targets -- -D warnings`
- `cargo test --workspace --locked --no-fail-fast`
- `cargo deny --workspace check licenses bans sources` (config in `deny.toml`). The crate's MSRV is `rust-version` in `Cargo.toml`; CI runs `cargo +1.88.0 check --locked --workspace`.
- CI needs 80% line coverage (`cargo llvm-cov`) and runs `cargo semver-checks`, so a public API change needs a matching version decision.
- Never edit a test to make it pass.

# Docs
- Update `README.md` and `python/README.md` in the same change as the code, and claim only what the code does.

# Git
- PRs are squash-merged; the PR title is the commit on `main`. Use a Conventional Commit title ending in `(#issue)` or `NO_ISSUE`.
- Name branches `<type>/<issue>_<snake_case_description>` (`<issue>` is the bare number, e.g. `12`), or `<type>/NO_ISSUE_<snake_case_description>` when no issue exists. The one exception is the release branch `chore/bump-<version>`: `release.yaml` accepts a release only from that exact name, so never rename it.
- Keep pre-existing issues out of the change; file an issue instead.
- Releases go through the `Prepare release` workflow; never tag by hand or edit the version by hand.

# Org rules
These hold in every ZirekHQ repository. The reasons are in the [decision records](https://github.com/ZirekHQ/.github/blob/main/docs/decisions/README.md); the full list is [`ZirekHQ/.github/AGENTS.md`](https://github.com/ZirekHQ/.github/blob/main/AGENTS.md). If a rule here and a rule above disagree, open an issue in `ZirekHQ/.github` instead of choosing one.
- Nothing derived from eSpeak NG outside espeak-ng-oxide and the current Kurmanji data in eDeng's `edeng-kmr`: no code, data files, rules or recorded output.
- espeak-ng-oxide is a bridge for languages eDeng lacks: only dengjen's `espeak` feature reaches it, App Store builds leave it out, and it retires one language at a time.
- Text-to-phoneme rules, lexicons and normalization belong in eDeng. dengjen picks a language's phonemizer only in `dengjen-phonemizer`.
- eDeng is MPL-2.0 (`edeng-kmr` GPL until the clean pack). App Store builds use only permissive or MPL-2.0 dependencies.
- Every language data file names its real source and licence.
- A language moves to eDeng only with voices trained on its sound set.
- Each feature has one owning repository; check the [ownership table](https://github.com/ZirekHQ/.github/blob/main/docs/architecture.md#who-owns-what) before adding one.
