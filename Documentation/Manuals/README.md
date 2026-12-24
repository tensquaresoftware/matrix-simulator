# Matrix-Simulator — User manuals (Typst)

## Layout

| Path | Role |
|------|------|
| `Source/theme.typ` | Shared layout / typography (`lang: "fr"` \| `"en"`) |
| `Source/Matrix-Simulator-Manuel-Utilisateur.typ` | French entry point |
| `Source/fr.typ` | French body |
| `Source/Matrix-Simulator-User-Manual.typ` | English entry point |
| `Source/en.typ` | English body (structure synced with `fr.typ`) |
| `Fonts/` | Font files (PT Sans, Lato, Source Code Pro, Orbitron) |
| `Screenshots/` | Manual screenshots |
| `PDF/` | Compiled manuals (generated; gitignored) |
| `compile-fr.sh` / `compile-en.sh` | Typst → PDF (version from CMake) |

## Compile

```bash
Documentation/Manuals/compile-fr.sh
Documentation/Manuals/compile-en.sh
```

Requires [Typst](https://typst.app/docs/) (`brew install typst`). Outputs:

- `PDF/Matrix-Simulator-Manuel-Utilisateur.pdf`
- `PDF/Matrix-Simulator-User-Manual.pdf`

## Notes

- French thin spaces before `; ! ? : »` apply only when `lang: "fr"`.
- Column widths live in the language body files (`fr.typ` / `en.typ`).
- Keep `en.typ` structurally aligned with `fr.typ` when editing content.
- GitHub Release ZIPs include both PDFs under `Documentation/`.
