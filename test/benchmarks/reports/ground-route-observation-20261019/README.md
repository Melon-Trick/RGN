# Studio — observation de route sans corridor dupliqué

Qualification du **19 octobre 2026**, PLAN-001/PUB-001 ; référence documentaire
`9093661a`, noyau livré `9904cedf` et télémétrie `87137a8a`.
Ce lot réduit une rétention Studio après préparation. Il ne clôt ni Ground,
ni PLAN-001, ni ARCH-001, ni le budget mémoire transversal.

## Correction et contrat

Le résultat brut de requête conservait ses samples de corridor alors que le plan
de mouvement/action possédait déjà sa copie indépendante. Après construction
réussie et capture du preview, `ActorState::finishRouteObservation()` libère
uniquement ce tableau brut. Points, topologie, révisions et diagnostics restent
ceux de la requête. Les points corrigés du contrôleur ne les remplacent pas.
Une préparation échouée garde son résultat complet. Une future replanification
utilise son propriétaire `RetainedActorRouting`, jamais cette observation.

Pour C samples, le swap et la mémoire auxiliaire sont O(1), la réclamation a une
borne O(C), hors coût propre de désallocation. Le payload retenu baisse de
`capacity * sizeof(NavigationPathCorridorSample)` ; aucune allocation ni callback
hôte ajouté. C'est une réduction de coefficient de stockage, sans changement de
complexité de recherche, fitting ou scratch. Le ledger continue à compter les
capacités effectivement retenues.

La revue couvre rendu, rapports, timeline, éditeur, réservations, trafic,
formations, modèles/actions et routing retenu. Les consommateurs d'observation
utilisent points/topologie/diagnostics ; les consommateurs d'exécution utilisent
le plan complet. Les contrats de données sont documentés chez ces propriétaires
et dans `docs/frameworks.md`. Aucun algorithme natif, mode, réglage public, défaut,
quota, ABI ou implémentation Java ajouté.

## Cinq catégories de validation

1. **Régression, frontières mémoire et contrats.** Le client maintenu échoue sur
   la simulation de référence et passe après correction. `arrival-storage` :
   cinq contrats par plateforme, quatre variantes et refus à l'octet conservés.
   Clang 22 et clang-tidy 22 passent sur les deux unités avec filtre du header.
   Huit gardes bindings et Gradle complet FFM/Javadoc/publication locale passent
   sur Windows et Linux, sans second runner Java.
2. **Consommateurs Studio et corpus externe.** Windows : architecture23 et
   acteurs6 passent ; Linux : lecteurs20 passent. La première recette Linux
   échoue sur des cibles GUI absentes de ce build headless : preuve conservée,
   recette corrigée en retirant les trois cibles/tests protégés par
   `RGN_BUILD_EDITOR`, déjà couverts sous Windows. Neuf contrats supplémentaires
   par plateforme couvrent actions, route possédée, Recast, replanification,
   trafic/réservations/formations et prévision sur escalier. Le corpus de
   replanification inclut mondes édités et sens inversés. Desktop Windows compilé,
   aucune session GUI interactive qualifiée.
3. **Comportements historiques complets.** 108 replays/768 arrivées par
   plateforme, audits sûrs. Les 24 variations de pic mémoire sont des baisses
   prévues ; tous les autres faits natifs hors durées sont identiques, flottants
   comparés bit à bit. Les premiers comparatifs exigeant aussi le même pic
   restent conservés négatifs ; aucun replay, seuil physique ou test supprimé.
   Ground : 18 scènes/27 rapports par plateforme, neuf admises, 96 arrivées et
   82 296 checks natifs des tubes ; seuls les deux compteurs de préparation
   baissent. Les refus initiaux restent conservés. Les huit catalogues CBS bornés
   gardent 192 arrivées par plateforme, leurs caps originaux et tous les faits
   hors durées, sauf la baisse de préparation du catalogue. La durée de calcul
   formation est enregistrée séparément, sans conclusion de performance CPU.
4. **Mesures mémoire sur les vrais candidats.** Neuf paires 8/16/32 par
   plateforme sur contre-flux, passage et îlot : mêmes faits hors temps et pic,
   premier pas sûr. À32, préparation : contre-flux **1 094 272 → 902 656 octets**
   (−17,51 %), passage **1 068 736 → 888 592** (−16,85 %), îlot
   **1 112 576 → 929 264** (−16,48 %). Massif référence/candidat Linux sur les
   deux scènes32 : heap échantillonné **9 206 452 → 8 823 220** et
   **8 885 203 → 8 518 579 octets**, environ −4 %. Ces samples ne sont ni RSS,
   ni ledger, ni mesure CPU ; le dernier sample n'est pas forcément la sortie.
   Memcheck sur contre-flux8 et îlot32 : zéro erreur, tous les blocs libérés.
5. **Grands flux et contre-exemples conservés.** Dans les trois contre-flux64,
   avec placement `tangent_grid` explicitement activé, 64 routes sont maintenant
   préparées sous le plafond inchangé de 2 Mio : pic **1 805 312 octets**. Les
   trois replays de 1800 pas par plateforme sont sûrs, mais restent `failed`
   (26/15/21 arrivées ; 46/23/28 états terminaux). Aucun épuisement de quota
   local observé. Cette configuration diffère des neuf flux originaux sans
   placement ; ce n'est pas une qualification de leur progression. Les six
   groupes64 dans une seule région restent hors capacité géométrique du mode
   de grille essayé. Le prototype compact privé est exclu, ses sources,
   paramètres et refus conservés, sans mode ni code mort laissé dans le produit.

![Ledger et heap instrumenté](memory.png)

Gris : référence ; vert : copie brute libérée. Axes démarrant à zéro, même
échelle pour les scènes d'un panneau. Les panneaux montrent deux mesures
différentes ; figure générée à partir des rapports natifs, puis inspectée.

## Identités et limites de la qualification

Le noyau Linux `.a` est identique à H par SHA-256 :
`e1c356b4cd45f58179c2fd3af9f0d3ba40188215b937930176db1c9506595dad`.
Les 21 comparatifs natifs et quatre profils CPU de H conservent leur preuve
datée dans [le lot précédent](../ground-rollout-input-20261019/README.md) ; ils
ne sont pas réannoncés comme exécutés par ce lot. Aucun gain CPU global annoncé.
Les mesures/replays courants utilisent les vrais candidats gelés, distincts
de la sonde initiale par substitution d'un objet ; identités dans l'archive.

Deux refus Studio asynchrones sont conservés dans ce lot, sans assertion ni timeout changé :
`rgn.editor-intent-job` échoue sur l'admission initiale primée ; un client neuf
relié à la référence sans correction mémoire reproduit exactement cet échec
d’assertion. Sa [requalification](../studio-prime-decision-20261019/README.md)
établit ensuite une comparaison incorrecte de provenance dans le test,
corrigée sans changer le solveur ni les contrôles physiques.
`rgn.editor-intent-step-stopping` dépassait 180 s sous Windows ; le
[lot de complétion](../studio-intent-completion-20261019/README.md) attribue
ensuite ce délai au polling temporisé et passe sous le seuil inchangé.
Le passage ciblé de ce lot ne qualifie donc
pas toute la suite Studio. Les résultats négatifs initiaux et repris sont gardés.

Le témoin compact antérieur à rayon0,2 ne démontrait pas la faisabilité des
scènes réelles à rayon0,3/hauteur0,6/waypoint0,25. Les neuf grands refus locaux
restent ouverts ; les huit optimums CBS exacts restent hors critères de clôture
selon le périmètre utilisateur accepté. Parité dédiée des scénarios coopératifs,
physique hôte et admission mémoire transversale restent partielles.

## Reproduire et poursuivre

Utiliser `tools/test/development.py` avec les scopes existants `arrival-storage`,
`editor-architecture`, `editor-actors`, `bindings --publication` et les deux
policies de consommateurs conservées dans `evidence.tar.xz`. Les recettes de
campagne, commandes exactes, entrées, rapports, audits, logs négatifs et sources
du lot sont conservés ; `manifest.json` donne taille/SHA-256 de chaque membre,
relu après compression. Les exécutables et archives compilées ne sont pas
versionnés ; leurs identités et celles des références sont conservées.

Prochaine correction indépendante : contrat de prime asynchrone et diagnostic
d'admission, puis guidance/dépendances des agents encore mobiles. Préserver
corps au repos, réussites individuelles, ordres, plafonds et refus explicites.
