# Admission collective après lecture d’autorité

Sous ARCH-001/EDIT-001, le propriétaire Studio commun vérifie désormais les
contrôles **après** le read-set complet, qui inspecte aussi l’autorité héritée.
Une annulation émise pendant ce callback refusait trop tard : l’ancienne porte
avait déjà effectué son dernier contrôle. La régression échoue avec les sources
de production de `fc3e9a17458059e60ce3e5d3cacc8e5e1635a651`, sous les deux OS.

`CohortPublicationWorkspace::admitPublication` est partagé par les publications
stationnaire et freinée. Il conserve l’ordre des refus natifs, contrôle précoce,
source périmée, puis effectue le dernier contrôle avant les swaps sans callback.
Le contrat statique `CohortPublicationReadSet` emprunte un contrôle synchrone :
inspection/annulation autorisées, aucune mutation des acteurs/tables, aucune
référence échappée. Les anciennes portes concurrentes sont remplacées ; aucun
nouveau propriétaire, bus ou état retenu. Le mapping pur des statuts de réservation
est extrait dans ce même propriétaire pour satisfaire la limite cognitive25,
sans changer ses correspondances ni relever le seuil.

## Périmètre et résultats

Seul le scope `initial-braking` est exécuté : trois contrats Studio directs
(`initial-braking`, `cohort-publication`, `actor-continuation`) et deux gardes de
frontière. Avant :5/5 ; rouge :4/5, avec échec de la nouvelle assertion de
non-publication ; candidat puis final :5/5, **sur chaque OS**. La recompilation
finale des trois unités de production et du consommateur est conservée.

| Catégorie | Variantes/OS | Résultat |
| --- | ---: | --- |
| Cohorte intacte | 6 | 36 arrivées, six membres par parcours |
| Annulation racine pendant la lecture parent | 6 | `cancelled`, aucune publication |
| Annulation du dernier membre pendant cette lecture | 6 | `cancelled`, aucune publication |
| Callback de source changeant une autre révision | 6 | `staleSource`, aucune publication |
| Callback de source levant `bad_alloc` | 6 | Exception conservée, aucune publication |

La catégorie de révision croisée est un test défensif d’entrée hostile ; elle
n’autorise pas les callbacks à muter les participants. Le parent de test ne
modifie ni acteur, ni table, ni autorité : il retourne le reçu de repos observé
puis rend visible la commande d’annulation. Son débit hérité reste unique et
inchangé après publication/refus ; aucune révocation de l’ancienne autorité,
aucun crédit rendu. Les leases du candidat/exécuteur sont toutes libérées.

Trois échelles (0,5/1/2), rotation et ordre inversé ; mêmes grants explicites
de fixture, marges et plafonds qu’avant, aucun défaut production modifié.
Les parcours utilisent les vrais contrôleurs/continuations natifs contraints,
puis `advance → publishActorMotionFrame → applied`. Les drapeaux d’arrivée suivent
la pose et le repos effectivement publiés. L’oracle indépendant C++ vérifie les
balayages linéaires de sphères **à chaque frame, premier intervalle inclus**.

| Mesure | Windows | Linux |
| --- | ---: | ---: |
| Cas / catégories | 30 / 5 | 30 / 5 |
| Frames physiques collectives | 10 531 | 10 532 |
| Arrivées / tentatives sans publication | 36 / 24 | 36 / 24 |
| CSV natif brut (octets) | 5 949 511 | 5 883 554 |
| Séparation balayée minimale recalculée (m) | 0,322932 | 0,322932 |

Les58 anciennes lignes des trois exécutables natifs sont exactes avant/final
dans chaque OS. Le garde de frontière garde sa ligne exacte ; les cinq lignes
du garde Python restent identiques après remplacement du **seul temps écoulé**.
Aucun rapport JSON baseline n’a été capturé avant le rouge : aucune identité
JSON avant/après n’est revendiquée. Les tests historiques continuent eux-mêmes
à vérifier leurs rapports. Les CSV candidat/final sont identiques par OS.
Les CSV inter-OS diffèrent : première différence à cas6/frame341/acteur1 ;
le cas16 prend1700 frames Windows/1701 Linux. Aucun déterminisme inter-OS
ni correctif de cette différence n’est revendiqué ; les deux contrats passent.

Dix décisions Clang22 strictes/cognitives sur cinq unités passent, empreintes
LF identiques aux sources finales exécutées. La première revue refusée est
conservée : includes directs et extraction du mapping corrigés ; aucun seuil
ou baseline augmenté. Le câblage du test existant reste deux lignes.

## Architecture et limites

Intent/grant restent ceux du document ; les candidats natifs privés et leurs
certificats ne changent pas. Admission relève du workspace partagé, l’exécution
du propriétaire natif capturé, puis de l’application/acquittement hôte existants.
Le contrat de lecture permet les implémentations substituables sans choix
d’algorithme dans les consommateurs. Pas d’allocation ni champ ajouté par cette
porte : O(C) lectures de contrôles pour C signaux capturés, plus coût existant du
read-set ; O(1) mémoire auxiliaire. Horloge, callbacks et destruction restent
séparés. Ce correctif n’annonce aucun gain de performance.

Ce sont des parcours **cinématiques exacts avec oracle plat fourni** ; aucune
construction Recast nouvelle ni simulation de contacts Jolt dans cette nouvelle
matrice. Les quatre arrivées Runner Recast et douze handoffs de freinage réels
historiques du scope restent vérifiés. Le nouveau rouge vise le chemin stationnaire ;
le chemin freiné consomme la même porte et rejoue ses régressions historiques.
La fenêtre connue du callback est fermée ; une annulation asynchrone après
la dernière lecture n’est pas transformée en transaction atomique externe.
Composer les observations physiques World/Service denses reste l’action suivante.
Pas de nouvelle API/ABI/capacité, replan, renouvellement, budget ou mode physique.
ARCH-001/PLAN-001 restent partiels ; **128/222,94 ouverts,11 tickets** inchangés.

## Preuves et rejeu

![Parcours et séparations mesurés](dense.png)

La figure réutilise `tools/visualization/render_composition_journeys.py::measured`
sur les CSV natifs. Six trajectoires Windows, puis séparations Windows/Linux ;
axes communs. Ronds : premières poses capturées, étoiles : arrivées,
pointillé : contact. Le CSV commence après le premier pas : ce premier intervalle
est vérifié par C++, sans pose initiale inventée dans le recalcul hors ligne.
La figure a été inspectée. Commandes, sources, échec rouge, revues, CSV compressés,
rapport de qualification et script de rendu sont dans `evidence.tar.xz`, dédupliqué
avec index de chaque fichier/empreinte dans `archive.json`.

```text
python -B test/benchmarks/reports/cohort-publication-gate-20261102/verify.py
python -B tools/test/development.py --scope initial-braking --build build/Windows/editor --jobs 4 --output build/cohort-gate-replay --path modules/rgn-studio/src/coordination/cohorts/publication_workspace.h --path modules/rgn-studio/tests/cohort_publication_gate_contract.h
```

Sous Linux, réutiliser `build/Linux/editor-headless` et choisir un output explicite
sous `/tmp`, puis copier le résultat terminé. Ne pas lancer de campagne générale.
Le writer CSV n’existe que dans le test explicitement invoqué, chemin actuel
remplacé à chaque exécution et boucle bornée4096 frames ×6 membres ×6 parcours ;
échec d’ouverture/écriture refusé. Aucun writer ajouté au SDK. Scratch prévu16Mio,
mesures et retrait vérifié dans `storage.json`. Arbres configurés/références et
fichiers utilisateur conservés ; aucun nouveau SDK/worktree.
