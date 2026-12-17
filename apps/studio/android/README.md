# Nyson Studio Android host

This is the thin Android platform adapter for the Nyson-authored Studio application.

- Studio state, project actions, editor state and file workflow live in `apps/studio/app.nys`.
- The declarative view tree lives in `apps/studio/view_tree.nys`.
- `apps/studio/runner.nys` loads the Nyson modules, executes the world runtime and exchanges tab-delimited events/effects with the native host.
- `MainActivity.kt` only maps generic Nyson view nodes to Android Views, forwards input/keyboard events, and implements Android Storage Access Framework operations. It does not own compiler or project state.
- CI compiles the Stage 0 executable for `arm64-v8a` and `x86_64`, packages it with the Nyson source modules as APK assets, and builds the debug APK using Gradle.

Build and emulator smoke tests are defined in `.github/workflows/nyson-studio-apk.yml`. The generated APK is published as the `nyson-studio-android-apk` workflow artifact.
