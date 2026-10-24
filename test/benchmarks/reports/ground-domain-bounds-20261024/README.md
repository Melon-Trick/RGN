# Ground : bornes Java et catalogue sous contrat natif

Qualification du24octobre2026, référence `1b0e8c65e93f97d33ff1f28638e1939b52386d4c`,
sous ARCH-001/LINT-002. Trois écarts identifiés sont corrigés ;les autres champs,
les neuf grands refus Ground et les tickets globaux restent ouverts.

## Contrat et correction

Java acceptait90° et un budget d'un point dans ses trois constructeurs,tandis que
le contrat natif impose un angle strictement inférieur à90° et au moins deux
points. Les51 cas avant correctif reproduisent six acceptations invalides.
Les contrôles Java sont alignés ;la constante privée2 décrit la représentation
départ/arrivée exigée par le natif, pas un nouveau défaut ou budget utilisateur.
Les valeurs acceptées sont transportées sans écrasement par un défaut.

Le catalogue annonçait12 sommets par polygone alors que le backend en accepte6.
La métadonnée revient à6 ;Java ne reçoit aucune liste locale de capacités du
backend et conserve le refus natif explicite au-delà. L'angle n'est plus arrondi
à une borne fermée89,999 :`exclusiveMaximum:90.0` décrit l'extrémité ouverte déjà
native. Aucun défaut,identifiant,version de schéma ou ABI1.139 modifié.

Le générateur propriétaire valide cette borne et un défaut numérique fini
strictement inférieur ;il rejette les formes supérieure fermée/ouverte simultanées,
NaN/infinis,booléens,valeurs non numériques ou non représentables. Ses sorties
C/C++/Java de constantes restent identiques ;seules deux lignes de documentation
de plages et une fixture CSV de test changent. La fixture est générée depuis le
catalogue puis rejouée contre le natif, jamais consommée par la production Java.
La découverte des lecteurs du catalogue est conservée dans les preuves.

Les propriétaires restent ceux de la pipeline existante :Intent possède les
réglages immuables ;Candidate est construit par le provider natif ;ses contrôles
scalaires/capacités contribuent au Certificate ;Admission publie ou refuse dans
le propriétaire Engine existant ;aucune ExecutionAuthority n'est transférée ici.
Pas d'algorithme,mode,façade ou bus ajouté dans les bindings.

## Cinq catégories de validation

1. **Valeurs Java** :51 cas sur trois constructeurs par OS ;six échecs avant,
   zéro après. Bornes d'angle,voisins flottants,zéros signés,NaN/infinis et budgets
   inférieurs/exacts/supérieurs à la représentation minimale.58 anciens cas
   de polygonisation et leur transport conservés.
2. **Capacités natives/catalogue** :sonde C++ liée au SDK complet,Windows/Linux.
   Deux désaccords de métadonnées avant,trois comparaisons concordantes après :
   sommets,triplet flottant autour de la borne angulaire,paire de budgets1/2.
   Les capacités ne sont pas déduites d'une allowlist copiée dans Java.
3. **Parcours FFM/Engine** :par OS,24 constructions/48 routes courtes,six refus
   natifs pour la capacité suivante,six publications Engine et24 contrôles de
   transport exact. Trois partitions,deux échelles,origines décalées et deux sens.
  48 longues routes restent refusées avec BUDGET_EXCEEDED :portails et échantillons
   obligatoires consomment toujours le budget. La destination positive est située
   dans un intervalle d'échantillonnage,sans promesse pour une route arbitraire.
4. **Générateur et intégration** :208 tests Python par OS,dont12 nouveaux tests
   de catalogue ;quatre skips Windows/trois Linux existants restent explicites.
   Les mêmes comptes de skips sont conservés avant/après sur chaque OS. Avant :16 échecs et
   deux erreurs attendues,après :passage. Sept CTests finaux par OS,Gradle
   check/nativeTest/build/verifyPublication dans un seul graphe par OS. La nouvelle
   régression native/FFM de capacité exacte et les48 constructions/48 publications/
   96 directions des bornes nulles restent passantes.
5. **Conservation et limites** :193 headers publics,quatre binaires natifs,
   trois sorties de constantes et baseline164 identiques. Le lot ne change pas
   le noyau natif ;les campagnes mémoire,208 paires Recast et21 benchmarks du
   [prérequis](../ground-straight-capacity-20261024/README.md) restent des preuves
   datées de ce SDK, sans nouvelle campagne native ni nouveau verdict CPU déduit.

## Preuves et suite

`qualification.json` sélectionne les reçus ;`manifest.json` chiffre chaque
fichier de `evidence.zip` (un tar.xz interne). Rejeu :`python verify.py --check-source`.
Les fins de ligne LF des producteurs chiffrés sont explicites dans les attributs
Git ;aucune conversion globale des autres fichiers Python.

La première tentative figée du lot est retenue séparément dans les preuves :
son parcours long supposé représentable en deux points était incorrect et le
refus natif de capacité exacte nécessitait le correctif préalable1b0e8c65.
Elle ne devient pas un passage. Le nouveau lot reprend une référence complète
après ce correctif et conserve les vrais refus ;pas de hausse de budget,défaut
ou tolérance,ni de saut des passages obligatoires.

Le lot Java/catalogue figé est intégré ;ne pas restaurer ses anciennes copies
par-dessus les régressions récentes. Reprendre rasterisation verticale,
conversions,identités régionales,autres bornes/parités et constats C++ sous les
propriétaires existants. Aucune qualification universelle de terrain ou de
composition et aucune case/ticket global supplémentaire clos.
