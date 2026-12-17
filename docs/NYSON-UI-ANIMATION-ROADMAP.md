# Nyson UI and 2D Motion — product direction

## Product goal

Nyson is intended to be a first-class language for building native interfaces, 2D motion graphics, and interactive visual experiences. Nyson Studio is the first flagship application built with that same language.

The Studio visual direction is a professional, editor-first workspace inspired by the usability patterns of VS Code, not a copy of its branding:
- top command/title bar;
- activity rail and project explorer;
- tabbed code editor with Nyson syntax colors;
- integrated problems/output/terminal panel;
- status bar, command palette, settings and search;
- compact spacing and readable code typography;
- landscape-first layout on Android, adapting to available viewport size.

The supplied Nyson artwork establishes the dark-violet background and electric blue, cyan, magenta and violet accents. It is intended as the Studio brand artwork/splash reference. A clean transparent wordmark asset is still needed for small toolbar/icon placements.

## Nyson-owned implementation rule

All product behavior, component composition, layout decisions, editor behavior, animation timelines, visual effects and interaction state must be implemented in Nyson source modules.

The Android host is restricted to:
- lifecycle and window/surface creation;
- touch/key/IME event forwarding;
- low-level frame presentation;
- file-picker permissions and OS file access;
- low-level platform intrinsics that Nyson cannot implement itself.

The host must not own the Studio's panels, buttons, editor buffer, cursor, selection, syntax coloring, animation logic or visual layout.

## Language capabilities to build

### UI composition
- declarative component tree and reusable components;
- row/column/stack/grid layout;
- constraints, padding, gaps, alignment and responsive breakpoints;
- themes, typography, colors, borders, gradients and shadows;
- focus, accessibility semantics and input routing.

### 2D graphics
- paths, rectangles, rounded rectangles, circles, lines and text;
- transforms, clipping, opacity and blend modes;
- linear/radial gradients and strokes;
- deterministic draw-command buffers.

### Animation
- timelines, tracks, keyframes and property binding;
- linear, quadratic, cubic, spring and bezier easing;
- looping, delays, sequencing and parallel groups;
- frame-time based updates and reduced-motion controls.

### Effects
- particles and emitters;
- glow, blur, shadow and color effects;
- trails, parallax and shader-backed effects where supported;
- deterministic fallbacks for devices without advanced GPU support.

## Current implementation truth

- `src/stdlib/ui2d.nys` defines the initial Nyson data vocabulary for 2D geometry, paint, component styles and effects.
- `src/stdlib/animation2d.nys` defines initial animation data structures and easing/interpolation functions.
- `apps/studio/theme.nys` defines the new Studio palette and editor dimensions in Nyson.
- These are language-side foundations, not a finished graphics engine. The VM still needs the runtime support, the renderer must consume draw commands, and Android must become a thin surface/input adapter.
- The current Android host still owns substantial rendering and editor interaction. That is known unfinished migration work, not an accepted final architecture.

## Acceptance tests

1. Headless Nyson tests validate easing endpoints, interpolation, hit-testing and layout.
2. A Nyson program creates a component tree and produces deterministic draw commands.
3. Animation sampling produces stable values for fixed timestamps.
4. Android receives draw commands/frames and forwards input without implementing product UI.
5. Nyson Studio can edit and save `.nys` files, render diagnostics, and run a real Nyson program on ARM64.
