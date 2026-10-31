# Faisabilité couplée des contrôles — 31 octobre 2026

ARCH-001/KIN-001. Parent `6531ea2a`, mêmes builds/outils Windows et Linux.
Un contre-exemple analytique échoue sur les deux OS avant correction :
`(x-y)² + ε(x+y-c)²` possède un témoin admissible indépendant, mais les passes
par axes ne le trouvent pas. Ce constat ne prouve pas que tout refus physique
vient du fitter, ni qu’une recherche locale résout toute contrainte opaque.

## Correctif et architecture

Le propriétaire reste `motion/models/motion_driver_search.h`, derrière le contrat
statique `MotionControlEvaluator`. Après toutes les passes originales, seulement
pour un fit contraint encore refusé avec violation finie, un modèle quadratique
inclut les dérivées mixtes. Les cinq rayons techniques existants sont réutilisés ;
aucun réglage/default/budget/mode public ou fichier de production n’est ajouté.
Les décalages réellement représentables sont employés pour l’interpolation.
Le pivotage symétrique conserve les directions exactement inactives ; modèle
indéfini, nul non résolu ou calcul non fini : proposition déclinée, sans seuil
numérique, régularisation ou tolérance métier ajoutés.

Le modèle produit uniquement une commande bornée à évaluer. Il ne certifie ni
faisabilité, collision ou support ; chaque proposition repasse par les mêmes
portes et la réponse immédiate finale reste évaluée indépendamment. Les fits
historiquement réussis n’entrent jamais dans cette phase. Aucun échec publié n’est
relancé : toutes les propositions appartiennent à la même préparation bornée,
avec évaluateur/source empruntés et crédits cumulatifs d’origine.

Revue SOLID : calcul numérique local dans le propriétaire de recherche existant,
adaptateurs/World absents du noyau, substitution par le contrat statique, aucun
nouveau port ou cycle de vie. Intent reste au sélecteur avant fit ; Candidate est
préparé sans publication ; Certificate/Admission gardent leurs portes natives et
support ; ExecutionAuthority reste l’hôte physique après publication réussie.
Pas d’état global, allocation retenue ou événement par calcul pur.

Avec D=7 champs, R=5 rayons, S=1..4 sweeps et B=12 backtracks existants :

- Ancien préfixe entièrement refusé : au plus `2+DS(4R+9)` évaluations, sans
  backtrack puisqu’aucun meilleur candidat n’est admissible.
- Restauration : au plus `R(2D+D(D-1)/2+1)=180` évaluations ; arrêt immédiat à
  la première admissibilité. S=1 : au plus205+180=385, sous l’ancienne borne
  conservatrice contrainte2233. Chaque appel consomme le ledger réel du caller.
- Calcul scalaire additionnel `O(RD³)`, pile `O(D²)`, aucune allocation dynamique
  propre ou mémoire retenue. Coûts d’intégration, callbacks, verrous, allocation
  et destruction des fournisseurs exclus. La correction ne promet aucun gain CPU.

## Validation ciblée

Cinq seuls consommateurs avant/après sur chaque OS via `development.py` :
`motion-model-api`, `driven-motion`, `driven-motion-api`, `movement-controller`,
`lab-physics-branch`. Les cinq passent. Après correction des includes directs et
d’une conversion de fixture signalés par la revue, le contrat enrichi passe :

| Catégorie nouvelle par OS | Variantes |
| --- | ---: |
| Témoins admissibles, paires et chaînes de3/5/7 axes | 1 260 |
| Domaines impossibles à plancher positif | 21 |
| Évaluations locales non finies | 21 |
| Exception d’origine pendant la nouvelle phase | 3 |
| Crédits cumulatifs épuisés pendant la nouvelle phase | 3 |

Signes, amplitudes, conditionnements, champs/pivots et sweeps variés. Le témoin
est vérifié indépendamment du résultat de recherche. Les catégories historiques
et non finies restent actives. Les36 anciennes traces d’évaluation/contrôle sont
identiques ; trois autres stdout historiques restent entièrement identiques.
`driven-motion` ne change que deux lignes de travail sur refus fini :1550→2425,
travail réel toujours égal au déclaré. Deux unités finales passent strict et
cognitif, soit quatre revues ; seuils inchangés,386/440 lignes.
Le dernier rejeu Windows a repris les cinq contrats après extension de la fixture,
à cause du sélecteur temporaire ; Linux ne reprend alors que le seul modèle.
Aucune campagne Java/Studio ou benchmark sans dépendance n’est lancée.

Trois meshes Recast épinglés, snapshots édités et deux sens :60 requêtes par OS,
48 candidats contrôlés et12 refus de route avant fit, stdout exactement identique
au rapport `driven-support-selection-20261031`. Ce sont des candidats, sans
application physique ou arrivée Recast déduite.

## Parcours physiques et coût

Même matrice48 situations par OS,2048 updates maximum par jambe et mêmes crédits.

| Résultat par OS | Parent | Candidat |
| --- | ---: | ---: |
| Allers observés | 17/48 | 19/48 |
| Allers-retours observés | 13/48 | 14/48 |
| Réussites précédentes perdues | — | 0 |
| Plafonds de pas | 0 | 0 |
| CSV identiques au parent du même OS | — | 16/48 |

`flat-linear-0` passe d’un refus après67 updates à660 updates avec deux arrivées
réellement observées au repos ; `flat-linear-3` atteint maintenant l’aller, puis
refuse son retour. Les13 anciens allers-retours gardent leur CSV exact.
Les34 parcours incomplets restent27 refus de commande, six refus de support et
un certificat terminal refusé. Parmi les27,14 Windows/13 Linux gardent un témoin
de grille soutenu ;13 Windows/14 Linux n’en ont aucun dans les730 échantillons
finis, sur leurs sources observées respectives. Cette absence ne démontre
aucune impossibilité. Les témoins diagnostiques ne sont jamais appliqués.

![Observations natives et mêmes 48 situations](journeys.png)

Figure inspectée depuis les CSV natifs et acquittements physiques, sans trajectoire
prédite substituée. Couleurs par échelle, axes communs en frames réelles ;
avance/vitesse normalisées par l’échelle. Barres : aller-retour, aller seul,
aucun aller. Les14 parcours complets sont joints sans trou temporel par le lecteur
existant de `tools/visualization` ; repos final réel vérifié pour chacun.

Le travail total de la matrice augmente de8 140 881 à8 405 250 sur Windows et de
8 150 037 à8 414 406 sur Linux ; cette mesure inclut les nouvelles portions
réellement exécutées, elle n’isole pas le coût de recherche.
Callgrind des seuls anciens contrats `driven-motion --legacy-contracts-only` :
5 298 742 556→5 300 012 169 Ir, soit+0,024 %. Les deux lignes de travail sur refus
changent comme ci-dessus ; tout autre stdout reste identique. Temps concurrents
non qualifiés comme performance CPU ; aucun gain annoncé.

## Limites et suite

Traiter le contrat conjoint dynamique/support des refus avec témoin soutenu :
les portes supplémentaires opaques/non lisses ne sont pas un modèle quadratique.
Distinguer les refus sans témoin fini, puis les six refus de support et le
certificat terminal. Aucun nom de scène dans le comportement de production,
hausse de budget, retry hôte implicite, projection ou contrôle affaibli.
Contacts publics, autres corps, mutations et dense restent ouverts. Le timeout
Links Windows600 s n’a pas été rejoué ou clos. ARCH-001/KIN-001/PLAN-001/REG-002
restent ouverts ; compteur128/222 inchangé.

`qualification.json` porte les mesures détaillées ; archive adressée par hashes,
chaque fichier et chaque alias vérifiés avant retrait du scratch borné32 Mio.
Arbres configurés et anciennes preuves conservés, aucune copie SDK/worktree.

Les phases Linux terminées ont été recopiées avant leur fin ; le contrôle final
constate `/tmp/rgn-control-coupling-20261031` déjà absent (zéro fichier vérifié
lors de ce dernier contrôle). Cela ne prouve aucune rétention historique de
`/tmp` ; seules les preuves terminées présentes dans l’archive sont qualifiantes.
