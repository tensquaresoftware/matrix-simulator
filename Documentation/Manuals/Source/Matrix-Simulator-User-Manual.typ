// Matrix-Simulator — User Manual (Typst source)
// Compile: ../compile-en.sh

#import "theme.typ": apply-theme, callout, cover, sommaire

#show: apply-theme.with(lang: "en")

#cover(
  product: "MATRIX-SIMULATOR",
  subtitle: "User Manual",
)

#pagebreak()

#callout[
  #strong[Lexicon.] Technical terms and acronyms used in this manual
  are explained at the end of the document, in the #link(<lexicon>)[lexicon].
  You can return to it at any time.
]

#v(1.1em)
#sommaire(title: "Contents")

#pagebreak()

#include "en.typ"
