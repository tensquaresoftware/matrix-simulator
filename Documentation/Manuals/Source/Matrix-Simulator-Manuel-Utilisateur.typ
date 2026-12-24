// Matrix-Simulator — Manuel utilisateur (source Typst)
// Compile: ../compile-fr.sh

#import "theme.typ": apply-theme, callout, cover, sommaire

#show: apply-theme

#cover(
  product: "MATRIX-SIMULATOR",
  subtitle: "Manuel Utilisateur",
)

#pagebreak()

#callout[
  #strong[Lexique.] Les termes techniques et acronymes utilisés dans ce manuel
  sont expliqués en fin de document, dans le #link(<lexique>)[lexique].
  Vous pouvez y revenir à tout moment.
]

#v(1.1em)
#sommaire()

#pagebreak()

#include "fr.typ"
