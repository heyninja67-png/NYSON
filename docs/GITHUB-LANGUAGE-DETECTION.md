# GitHub language detection

The repository's source files use the `.nys` extension and contain Nyson code.

GitHub currently reports this repository as Shell because GitHub Linguist recognizes the Bash test harness at `tests/v3/check-source-contract.sh`, while it does not yet have a Nyson language definition for `.nys`. Unknown language names in `.gitattributes` are ignored for language statistics.

The root `.gitattributes` now records the intended mapping:

```gitattributes
*.nys linguist-language=Nyson
tests/v3/check-source-contract.sh linguist-detectable=false
```

This is preparatory, not a claim that GitHub already recognizes Nyson. The Bash test harness is excluded from the language breakdown so it cannot make the repository appear to be a Shell project. Nyson files remain unchanged and are not relabeled as another language.

## What is required for the GitHub language bar to show Nyson

GitHub uses the upstream [Linguist](https://github.com/github-linguist/linguist) registry. Nyson must be added there as a programming language, including:
- a language entry in `lib/linguist/languages.yml` with the `.nys` extension;
- sample source files under `samples/Nyson/`;
- a TextMate grammar (or an accepted grammar reference) for syntax highlighting;
- generated language ID and passing Linguist tests.

After that support is merged and deployed by GitHub, the `.gitattributes` mapping can classify the repository's `.nys` files as Nyson. Until then, the language bar may be empty rather than showing Nyson. A repository-local setting cannot register a brand-new language in GitHub's global Linguist database.
