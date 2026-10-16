# Placement réactif : progrès mesuré, deux refus conservés

Qualification des16–17octobre2026 — PLAN-001 / ARCH-001. **Mode Studio explicite,
désactivé par défaut**, ABI1.127 conservée. La préparation utilise le service
géométrique natif C++/C/Java, relance les routes et conserve les buts/rayons du
document. Les départs restent réactifs, sans activation de CBS.

**107/109 scènes par plateforme, 109/109 audits balayés**. La comparaison des
72 anciennes topologies passe de48 à70 succès : **23 gains et une ancienne
réussite perdue avec cette option**. Le mode historique reste disponible ;
ce lot ne clôt ni la congestion Ground ni `remaining`.

## 1. Cause commune, requêtes et contrats

Les agents poursuivaient une grande région commune et pouvaient se garer devant
les suivants. Studio attribue maintenant des sous-régions persistantes avant
l’évitement, via l’unique grille native. Chaque route est recherchée à nouveau ;
ses contraintes, corridor et plan proviennent de cette recherche. Les régions
originales sont vérifiées avant et après projection. La précision d’exécution
vient de la tolérance de waypoint utilisateur ; la configuration reste intacte.

La fabrique de contrôleur et le contrôle de capacité Ground fixe sont partagés
dans Motion, hors Engine ; l’ancien source est retiré. L’enveloppe corporelle
commune `bodyEnclosingRadius` sert aux formations, réservations et placements.
Les contrôles Studio, snapshots, JSON, diagnostics de progression, viewport et
rapports consomment la même politique. [Configuration et limites](../../../../docs/reactive_arrival_placement.md).

L’orchestration initiale de complexité cognitive40 est remplacée par une
transaction propriétaire du stockage, un contrat statique de requête et une
publication sans exception : orchestration9, capture14, préparation11,
admission mémoire4, publication1 ; adaptateur de route8, fabrique6/capacité2.
Les vecteurs utilisent `SharedBudgetVector`, les chemins un lease du même
ledger. Le budget couvre ces records/tableaux, pas toute la mémoire du monde,
des requêtes, courbes et aperçus. La plage mesurée est **275888–576928octets**
sous le plafond choisi de2Mio. Défauts issus du schéma, baseline164 conservé.

## 2. Régression avant/après sans réécriture des buts

Le reporter de référence `5ea79381` est conservé et vérifié par empreinte. Les
scènes sont identiques hormis la nouvelle politique explicitement choisie,
ignorée par l’ancien consommateur. Pas de tolérance, seuil de stagnation,
plafond de1800pas ou quota physique élargi.

| Seize sphères | Référence : arrivées / pas | Placement : arrivées / pas |
| --- | --- | --- |
| Porte, lissage2 | 15 /807, échec | 16 /790 |
| Porte, lissage3 | 16 /756 | 16 /791 |
| Flux opposés, lissage3 | 16 /787 | 16 /953 |
| Flux opposés tournés, lissage3 | 0 /478, échec | 16 /953 |

**2/4→4/4**, 64arrivées avec les demandes originales conservées. Les deux cas
déjà positifs sont des contrôles de non-régression, pas deux nouveaux blocages
corrigés. Aucune baisse générale du temps de trajet ou du CPU n’est revendiquée.

![Flux opposés avant et après](counterflow.png)

Bleu : trajectoires natives ; sombre : positions finales ; rouge : échec ;
pointillés : régions demandées ; vert : sous-régions exécutées. Échelles x/y
identiques dans les deux vues. Il s’agit d’observations cinématiques et d’audits
Jolt, sans simulation des forces de contact d’un hôte externe.

## 3. Variations et limites de progression

La matrice comprend trois topologies,8/16participants, trois dynamiques,
deux poses et trois ordres, en lissage3, plus la porte originale en lissage2 :
**109 scènes Windows et109 Linux**, dont107cohortes passantes/1280arrivées par
plateforme. Les109paires de trajectoires, premiers échecs et temps d’arrivée
sont identiques, écart de position maximal0m. Tous les audits balayés passent.

Les72scènes porte/flux opposés sont comparées aux entrées archivées : égalité
exacte après retrait du seul choix de placement. Résultat48→70,23gains et
une perte ; les36scènes de l’îlot passent aussi. [Comparaison complète](historical-topology-comparison.json).

Deux échecs restent ouverts sous les paramètres sélectionnés :

- Flux opposés, seize, ordre inversé, dynamique originale :15arrivées/918pas.
  Un agent vise encore une place située derrière des voisins déjà garés ;
  ses deux voisins les plus proches sont à environ0,6005 et0,6010m pour un
  diamètre corporel0,6m. Les sous-régions distinctes ne prouvent pas leur accès.
  Cette scène réussissait avec le mode historique.
- Flux opposés tournés, seize, ordre initial, dynamique lente :0arrivée/713pas.
  Le premier refus de progression survient à environ18m de sa place, avec un
  pair à0,6006m : c’est une coordination en trajet, avant le stationnement.

Les deux verdicts `stalled`, leurs traces et les seuils originaux sont conservés.
Un placement fini peut refuser ou bloquer une demande réalisable autrement.
Actions, modèles pilotés, programmes répétés, politiques externes et combinaisons
trafic/formations/réservations non qualifiées sont explicitement refusés.

Un contrôle causal supplémentaire conserve les buts, rayons, dynamiques et
budgets mais choisit explicitement une marge de placement plus large :
`rayon corporel maximal + 2 × marge initiale`, soit environ0,4m dans ces scènes.
Les quatre contrôles et les deux contre-exemples donnent **6/6 succès**.
Ce changement de configuration n’est pas un correctif de production : le
défaut0,05m reste inchangé et les deux échecs de la matrice sont conservés.
Il motive une stratégie partagée d’accès aux places, dérivée des dimensions
plutôt qu’une hausse arbitraire du défaut ; cette stratégie n’est pas encore
intégrée ni qualifiée par le présent lot.

## 4. Anciens consommateurs, frontières et ressources

**43/43 contrats Windows**, puis Gradle `check nativeTest`, Javadoc et publication
locale. **43/43 Linux**, avec reconstruction du SDK et des consommateurs depuis
une copie vérifiée des sources. La bibliothèque de référence reste figée ; aucun
mélange d’anciens objets Studio malgré l’extension interne d’`ActorState`.
Ces passages incluent contrôleurs, capsules, réservations, formations, anciens
consommateurs Studio et corpus Recast édités aller/retour. Desktop Windows
compilé ; aucune qualification interactive du GUI.

Contrats dédiés : configuration/snapshots/persistance, refus de modes incompatibles,
publication atomique après échec tardif, plafond d’acteurs et admission un octet
sous le staging mesuré. Les25gardes de frontières, dont le nouveau contrat de
valeurs sans UI/physique, passent. GCC13 et Clang22 passent ASan/UBSan sur quatre
unités de production et la fixture ; les autres bibliothèques restent Release.
Ce passage partiel ne vaut pas qualification globale sous sanitizers.

Les **21 contrats et21 comparaisons de benchmarks** passent avec les anciens
harnesses, entrées et seuils protégés. Les changements de route/mémoire de la
nouvelle option restent des données de la campagne ; aucun gain CPU global.
Les ports du service géométrique restent partagés et testés. L’orchestration
réactive complète des hôtes C/Java reste non qualifiée sous ARCH-001.

## 5. Profils et prochaine action

![Profil du blocage derrière des agents garés](profile-2.png)

Largeur : CPU échantillonné ; hauteur : pile d’appels ; couleurs sans sémantique
métier. Trois profils499Hz/DWARF64K couvrent une réussite et les deux refus.
Zéro perte/inconnu, faits d’exécution et budgets exactement conservés avec/sans
instrumentation. Prévisions d’arrêt49,67–65,68%, support9,28–16,78%, préparation
du placement0,11–0,94% inclusifs. Zéro échantillon de grille ne signifie coût nul.
[Profils et commandes](profiles.json), [SVG1](profile-1.svg), [SVG2](profile-2.svg), [SVG3](profile-3.svg).

La prochaine action traite les causes générales restantes : accès aux places
occupées et ordre de passage face à face, en réutilisant les services communs.
Ne pas ajouter d’exception par scène, déplacer les buts publics, désactiver les
stagnations ou gonfler les budgets pour masquer les deux contre-exemples.

[Résultats](validation.json) · [Parité des traces](cross-platform.json) ·
[Identités des sources](source-identity.json) · [Archive](evidence.zip) ·
[Manifeste](archive-manifest.json).
