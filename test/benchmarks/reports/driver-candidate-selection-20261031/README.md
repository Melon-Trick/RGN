# Décisions observées du driver physique

31 octobre 2026 — ARCH-001/KIN-001 ; noyau Native intégré séparément dans
`cb1123e4`, après référence `38f4c416`.

L’observateur privé `DriverSelectionObservation` enveloppe le contrat de rollout
existant : même requête, même référence de travail, même ordre et même exception.
Il ne recherche pas, ne simule pas de pas supplémentaire et n’applique aucune
commande. Il conserve seulement des statistiques O(1) pendant la tentative.
Le calcul de violation réutilise le helper natif et les mêmes limites/accélération.
Son arithmétique et ses écritures de diagnostic ne sont pas des crédits d’intégration.
L’emprunt du rollout/profil reste synchrone, sans World ou contrôle de curseur.

Les observations de destination lisent la dernière ancre de la feuille déjà
installée. L’état au plafond vient du vrai World et de la dernière commande
réellement envoyée. Ces getters n’ajoutent ni nouvelle évaluation de modèle, ni
mutation, support projeté, arrêt artificiel, retry ou crédit de travail.

## Quatre familles conservées

Même fixture que le [lot précédent](../ground-attempt-journeys-20261031/README.md),
avec12 variantes par famille/OS : plat linéaire et obstacle modes0/7/8.
Les96 CSV sont **identiques octet par octet**, chacun à son historique du même OS.
35400 applications réelles par OS restent exactement égales à leur prévision.
Les48 allers-retours par OS demeurent incomplets, avec code1 ; aucun échec reclassé.

| Décision terminale, par OS | Cas | Observation nouvelle |
| --- | ---: | --- |
| Ajustement refusé | 25 | Aucun des sondages réellement évalués n’est admissible ; aucune finalisation |
| Support refusé | 8 | La recherche a trouvé un candidat dynamique admissible et finalisé une fois ; le contrôle spatial le refuse |
| Plafond de pas | 15 | Observation physique et destination de la feuille conservées |

Pour les66 refus des deux OS, la violation du premier contrôle effectivement
évalué est exactement reproduite par le sondage ultérieur de ce même contrôle.
Cela contrôle directement la cohérence de cette lecture de capture ; ce n’est
pas une garantie universelle de déterminisme de tout backend.

Le sondage indépendant conserve des témoins dynamiques et spatiaux pour15 des25
refus d’ajustement, ainsi que les huit refus de support par OS. Il n’en trouve
pas dans les dix autres refus d’ajustement ; l’absence d’un témoin sur ce stencil
fini ne prouve pas l’infaisabilité. Un témoin d’un pas ne prouve pas un trajet.
Aucune de ces alternatives n’est appliquée par la fixture.

Les trois témoins pilotes lisent notamment :

- Plat0 :170 évaluations, zéro finalisation, violation minimale1,8219335655e-9 ;
  le sondage séparé trouve415 contrôles admissibles/supportés.
- Obstacle mode7/cas4 :166 évaluations, minimum0,031609615954246009 ; le stencil
  indépendant ne trouve aucun témoin dans cette capture.
- Obstacle mode7/cas1 :163 évaluations, minimum0,0045161877904569374 ; deux
  témoins admissibles/supportés sur la même capture.

Ces chiffres sont les sondages **effectivement demandés au rollout**, sans
instrumenter ni recopier le calcul de coût/recherche de production.

## Destination et arrêt observés

Sur les15 plafonds par OS, douze dernières commandes signalent la fin de chemin :

- Dix corps sont encore hors du rayon mesuré autour du but demandé brut.
- Deux sont dans ce rayon, avec une vitesse réelle non nulle.
- Trois autres plafonnent avant la fin de chemin, sans arriver au but.

Dans ces15 dernières observations, aucune vitesse n’est exactement nulle.
Le test n’efface pas ce résidu ni n’invente un sommeil. Le parking est désactivé ;
aucune capacité d’arrêt instantané n’a été promise par le modèle.

Cas plat4 : demande `(4,0,0)`, endpoint de feuille `(4,0,0.05)`, écart0,05m.
Au plafond, corps actif, ancre vers `(3.80349,0.00000621528,0.0456674)`, distance
au but brut0,201748m pour un rayon0,2m ; fin de chemin signalée et vitesse
verticale vers−6,34e-11m/s. La consigne physique verticale reste vers0,152802m/s.
La provenance du but admis/projeté, la consigne, la réponse observée et l’arrêt
physique sont donc des faits distincts. Le graphe brut et la shape physique ne
suffisent pas à déduire un contact courant depuis un compteur cumulé de contacts.

Le probe choisit explicitement **une sweep**, un horizon d’un pas et aucune
anticipation récursive. Ses refus ne qualifient pas toutes les configurations
publiques du driver. Les défauts de production, autres modes et critères publics
ne sont pas changés pour faire passer ces cas expérimentaux.

## Qualification et suite

Après les seuls helpers Lab changés, seul `lab-physics-branch` est compilé/rejoué
par OS. Son stdout historique reste identique à celui du lot Native séparé ;
les deux headers finaux passent strict/cognitif au seuil25 inchangé. Le rendu
antérieur reste représentatif des décisions conservées ; aucune campagne
Java, Studio, Recast, benchmark ou qualification physique globale déduite.
Les phases Native et leurs cinq catégories sont dans leur
[rapport propre](../motion-control-search-20261031/README.md).

L’ancien comparateur initial de la campagne utilise les vraies traces et conserve
les premières versions de l’observateur. Les logs des wrappers de campagne
invalides et des conversions de fixture corrigées sont archivés comme échecs,
sans les compter comme tests passants. Aucun linter n’est désactivé ni seuil élargi.

Prochaine action : reprendre le contrat de but effectivement admis et de l’arrêt
physique du consommateur ; séparer ensuite l’admissibilité dynamique et spatiale
avant toute amélioration de la sélection. Réutiliser les propriétaires Native et
World existants, les cas d’origine et leurs variations ; aucun traitement par nom
ou coordonnée, nouvelle façade, téléportation, tolérance cachée ou retry implicite.
Perturbations complètes, composition dense et raccord service/ports restent ouverts.
Compteur128/222,11 tickets actifs ; aucune case close ou capacité de contact SDK.

## Stockage clos

735 fichiers logiques,20287029 octets de scratch Windows, vérifiés avant retrait ;
archive dédupliquée769288 octets. Scratch Linux final absent, aucune revendication
de retrait de données historiques déjà disparues de `/tmp`. Builds configurés et
références existantes conservés ; aucun objet, exécutable, SDK ou worktree nouveau.
