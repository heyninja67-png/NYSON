# Nyson Ecosystem — Proposal

All items below are proposals for future versions; none are included in runtime 0.1.0.

## Design principle

A small language core with consistent, discoverable modules. A beginner should be able to follow short examples, while advanced users can access lower-level APIs when needed.

## Proposed module families

- **nyson.web:** HTTP client/server, routes, JSON and templates.
- **nyson.discord:** bot events, commands, interactions and permissions, built on the official Discord API.
- **nyson.apps:** desktop and Android UI integrations.
- **nyson.games:** input, scenes, sprites, audio and 2D/3D engine adapters.
- **nyson.data:** JSON, databases, serialization and migrations.
- **nyson.system:** filesystem, processes and automation with explicit capability boundaries.

## Package manager requirements

The future package manager should support version constraints, lockfiles, checksums, reproducible installs, clear publisher metadata and safe lifecycle behavior.

## Credentials

API keys and bot tokens must be read from environment variables or a secure credential store. Documentation must never encourage committing secrets to source control.

## Compatibility

Each module needs a versioned API contract, examples, tests and platform support declarations before being called stable.
