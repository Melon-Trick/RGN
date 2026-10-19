# Refus de préparation Ground : quota de points — 19 octobre 2026

Les trois grilles Ground à 64 refusent parce que le quota logique de 65536 points
borne la prévision suivante avant sa fin. CBS n'est pas atteint. Le pic admis de
préparation reste inférieur à 4 Mo, sous le plafond configuré de 64 Mio. Il ne
s'agit donc pas d'un épuisement de ce plafond mémoire ni du travail de recherche.
Les trois périmètres à 64 refusent plus tôt au placement ; les trois grilles à
seize atteignent leur quota de travail CBS après préparation complète.

Aucun comportement, réglage, quota, schéma ou ABI de production n'a changé.
Les 18 scènes et leurs rapports initiaux conservent tous les faits hors temps,
compteurs mémoire et zéros signés inclus. Aucun refus n'est devenu un succès.

## Mesures observées sur les trois grilles à 64

| Variante | Prévisions admises | Points déjà retenus | Points disponibles | Pas autorisés à la suivante | Pic admis (octets) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Origine | 80 | 65398 | 138 | 136 | 3777408 |
| Rotation | 83 | 64896 | 640 | 638 | 3856928 |
| Ordre inversé | 87 | 65424 | 112 | 110 | 3926112 |

Le plafond initial de chaque prévision est 16384 pas. Le propriétaire réserve
deux points pour l'observation initiale et le hold final : la limite devient
`min(maximumSteps, remainingPoints > 2 ? remainingPoints - 2 : 1)`.
Les trois prévisions refusées exécutent exactement les 136, 638 et 110 pas
autorisés, puis renvoient `budgetExceeded`. Aucun point de résultat partiel n'est
publié. Les pics sont des octets admis dans la préparation, pas le RSS global.

Le contrat public de `previewCbsReservationCatalog` impute **toutes les prévisions
fournies**, y compris les alternatives non sélectionnées. La validation commune
additionne leurs points ; les producteurs Studio et Engine bornent les forecasts
avec le reliquat. Le rollout commun refuse à la fin de son horizon si l'état
terminal n'est pas atteint. Stocker les records plus compactement ou accélérer
les lectures ne modifie pas ce quota logique. Les traces de ce lot portent sur
Studio et les contrôleurs ordinaires ; la règle source commune ne constitue pas
un nouveau rejeu complet des orchestrations Engine, actions ou modèles pilotés.

## Quatre catégories de vérification

1. **Contrats et sources.** Header public, validation des candidats, rollout,
   producteur Studio et identités de statuts sont retenus avec leurs SHA-256.
   Les configurations restent celles des scènes : 65536 points, 16384 pas,
   quatre routes maximales, préparation 64 Mio et un million de contrôles CBS.
2. **Instrumentation et équivalence.** Une copie privée du producteur trace
   toutes les tentatives, sans branche de scène ni modification du dépôt.
   Le reporter ordinaire est d'abord relié à l'identique par SHA-256 au binaire
   qualifié ; seule la copie de diagnostic ajoute les logs. Les 18 rapports
   complets hors temps sont comparés à la référence actuelle, zéros signés
   compris. Les logs instrumentés ne servent à aucune revendication de vitesse.
3. **Invariants et contrastes.** Pour chaque paire requête/résultat : somme des
   points et compte des routes admises, limites configurées, clamp exact,
   pas observés et ledger vérifiés. Dans ce corpus ordinaire avec hold positif,
   une prévision réussie émet `steps + 2` points. Neuf catalogues restent admis,
   trois grilles à seize refusent après le million de contrôles, trois grilles
   à 64 refusent avant CBS et trois périmètres à 64 refusent au placement.
   Les tailles huit/seize/64, les deux placements et poses/ordres historiques
   sont conservés ; cette campagne finie n'établit pas de progrès universel.
4. **Consommateurs et profils hérités identifiés.** Le commit de référence
   `6693591a` possède sa qualification Windows/Linux 107 contrats, Java,
   replays, benchmarks et sanitaires dans
   [le lot de lecture sélective](../trajectory-position-read-20261019/README.md).
   Elle n'est pas réannoncée comme une nouvelle campagne de ce diagnostic.
   Ses quatre profils sont conservés par référence : la préparation à 64 attribue
   environ 87,5 % des périodes aux prévisions, sans recherche CBS observée.
   Les pourcentages inclusifs se recouvrent et ne s'additionnent pas.

## Décision et suite

Conserver ces refus de capacité. Aucun plafond relevé, pas de coarsening
silencieux, de préfixe publié, de route optionnelle omise ou de substitution de
solveur. Une éventuelle préparation progressive d'alternatives devra avoir un
contrat et une politique publique explicites, un objectif défini sur son catalogue
et la parité C++/C/Java/Studio ; ce diagnostic ne l'implémente ni ne la qualifie.
Le gain CPU n'est pas une solution à une limite logique restée identique.

La suite de Ground porte sur les deux refus lents des capsules et sur les
limites de placement/exécution déjà ouvertes. Les grands catalogues ne sont pas
déclarés résolus. PLAN-001/PUB-001/ARCH-001 restent partiels et aucune case globale
de `remaining.md` n'est fermée par ce diagnostic.

`qualification.json` donne les identités et les 18 classifications ;
`manifest.json` liste les membres de `validation.tar.xz`. Tous les membres ont
été rouverts et vérifiés par taille/SHA-256. Sources, recettes, entrées natives,
rapports attendus/observés et logs sont conservés. Les exécutables privés restent
sous le `/tmp` décrit par les commandes archivées ; ce n'est pas une dépendance
de production ni une modification des tests historiques.
