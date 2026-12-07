# Contributing

Thank you for helping. Reviews of the measurement code by people who know the standards are
especially welcome.

## Ground rules

* **Measurement changes need evidence.** Any change under `libs/loudness` must keep all tests
  green and, when it changes behaviour, add a test that cites the clause of the standard it
  implements.
* **Real-time safety.** No allocation, locks, I/O or logging on the audio thread
  (`processBlock`, `LoudnessMeter::process`, `StepListener` callbacks).
* **Portability.** No platform-specific code outside JUCE and the build files unless it is
  guarded and has an equivalent for the other platforms.
* **Privacy.** No telemetry, analytics, update checks or any other network access.
* **Neutral content.** Do not add third-party product or company names to code, UI or
  documentation, except where a licence notice requires it. Standards are cited by their
  official designation.
* **No confidential material.** Do not commit documents you are not allowed to publish
  (paid standards, internal specifications, customer material, recordings you do not own).

## Workflow

1. Open an issue describing the problem or proposal.
2. Fork, create a branch, keep commits focused.
3. Build and run the tests (`ctest --preset windows` or `ctest --preset core-only`).
4. Format with `clang-format` (the repository's `.clang-format`).
5. Open a pull request using the template; the tests of step 3 must pass.

## Translations

UI strings are written in English in the code (`TRANS("...")`) and translated in
`resources/translations/pt-BR.txt` and `es-ES.txt`. When you add or change a string, update
both files. New languages are welcome: add a file, register it in `src/app/Localisation.cpp`
and in `src/app/CMakeLists.txt`.

## Licence of contributions

By contributing you agree that your contribution is licensed under the
AGPL-3.0-or-later, the licence of this project.
