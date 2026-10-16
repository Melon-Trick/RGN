# Capsules Ground : qualification du mode réservé existant

PLAN-001 / ARCH-001, **16 octobre 2026**, parent
`b51edae58de8f94987d9703c75734fc7e38b462e`. **37/37 scènes, 296 arrivées par
plateforme Windows/Linux.** Ce lot ajoute des régressions et clarifie les
paramètres ; aucun algorithme, défaut, seuil, ABI ou code natif ne change.
Le mode réactif seul reste **9/18**, à entrées historiques identiques.

## Quatre catégories vérifiées

| Catégorie | Résultat | Périmètre |
| --- | --- | --- |
| Oracle indépendant | Cinq méthodes de contrôles négatifs passent sur Windows/Linux ; collision entre frames détectée, absence de mutation, modèles non supportés et observations invalides refusés | Capsules égales, verticales, marche native, Ground plat ; recouvrement des axes prouvé avant toute projection |
| Exécution native | **37 scènes / 296 arrivées par plateforme**, entrées identiques par SHA-256 ; deux hauteurs, trois dynamiques, deux transformations et trois ordres, puis un départ long | Huit participants par scène, buts/régions demandés et limites cinématiques conservés ; **74 relectures** de l’oracle final passent |
| Consommateurs historiques | Scope Windows **6/6** sur 419 enregistrés : nouveaux gardes, ancien oracle sphérique, codec natif, 20 replays de cadence et contrats Studio ; Ninja ne recompile aucun objet natif | Le runner partagé conserve son défaut de 1 800 pas ; les nouvelles scènes demandent explicitement 3 600 pas. Aucun ancien timeout modifié |
| Diagnostic et provenance | **18 anciennes scènes de capsules rejouées**, mêmes hashes, résultat 9/18 ; 15/18 sous réservation et fenêtre 5 s ; fenêtres/horizons distincts conservés avec leurs résultats partiels | Pas de nouveau comparatif CPU : les 21 anciens benchmarks, bindings et huit profils restent ceux du [lot natif inchangé](../assignment-zero-potentials-20261016/README.md) |

La qualification élargie Windows précède l’ajout de deux refus explicites à
l’oracle : actions et modèles hôtes personnalisés. Les cinq méthodes finales
sont rejouées sur les deux plateformes, puis **toutes les 74 observations
retenues** sont relues par cet oracle final. Les fixtures exécutées utilisaient
déjà exclusivement le modèle de marche natif sans actions.
[Relecture finale](receipts/oracle-recheck.json).

Routes choisies, objectifs, nœuds, conflits et travail catalogue sont identiques
sur les deux plateformes. Quatre cas comptent quatre octets de recherche de
plus sous Linux. La sonde du workspace retrouve exactement cet écart : ses cinq
buffers scalaires occupent chacun 72 octets sur les deux plateformes ; le
sixième, `vector<bool>`, alloue 4 octets sous Windows et 8 sous Linux, suivant
la largeur de `unsigned long`. Les journaux de cette sonde sont conservés ;
aucune égalité fictive des empreintes mémoire entre ABI n’est imposée.

## Contrat de l’oracle et architecture

Les capsules ont un rayon commun `r` et une hauteur commune `h`. Le segment
vertical central va de `p.z + r` à `p.z + h − r`. Si l’étendue globale des
hauteurs de pieds reste ≤ `h − 2r`, tous ces segments se recouvrent en hauteur,
y compris entre deux frames interpolées linéairement. Leur distance est alors
exactement la distance XY des pieds. L’audit sphérique indépendant existant
calcule ce minimum balayé après projection, puis soustrait les rayons.

La projection concerne uniquement des **copies pour l’audit après exécution**.
Le natif reçoit les capsules de hauteur 0,8/1,2 m ; le test vérifie les dimensions
effectivement consommées dans le rapport. Les sources et observations originales
restent intactes. Contrôles de vitesse, accélération, jerk et échantillons de
corps natifs restent partagés. L’ancien oracle sphérique refuse toujours les
capsules non sphériques ; aucun contrôle existant n’est affaibli.

`upright_capsule_audit.py` porte ce contrat et ses refus ; le harnais possède
fixtures, exécution et vérification de configuration ; `crowd_matrix.run` garde
transformation, permutation et contrôle des régions originales. Boîtes,
inclinaisons, dimensions mixtes, axes disjoints, modèles personnalisés et actions
ne reçoivent pas de certificat de cet oracle.

## Trois durées distinctes

| Réglage des nouvelles scènes | Valeur choisie | Fonction |
| --- | --- | --- |
| Fenêtre des départs | 0,05 s × 200 = **10 s**, puis 400 = **20 s** pour un cas | Options temporelles disponibles dans le catalogue |
| Budget de recherche | **1 s / 64 Mio**, facteur **1,25**, quotas travail/nœuds automatiques | Ressources de calcul CBS |
| Observation | Jusqu’à **3 600 pas**, soit environ **60 s simulées** | Temps physique observé par le test headless |

Les 37 scènes arrivent en ≤ **31,69 s simulées**. Le pic de recherche observé est
**7 492 856 octets**, sous le plafond choisi. Les dimensions sont écrites sous
leur représentation float publique et le rapport vérifie leur consommation,
les réglages CBS et la fenêtre effective. Aucun réglage produit n’est augmenté.

Les trois cas lents non transformés retournent `noPath` sous fenêtre 5 s, sur le
catalogue fini préparé ; ils ne sont pas arrêtés par le budget de calcul. Avec
10 s de départs, ils obtiennent un plan. Deux replays à seulement 30 s observées
restaient à 6/8 ; les captures partielles restent dans l’archive.

Le cas à fenêtre 20 s donne **7/8 à 30 s**, sans erreur d’agent ; la dernière
arrivée est planifiée à **31,65 s**. En prolongeant uniquement l’observation, il
donne **8/8**, avec le même catalogue sélectionné, les mêmes ressources et le même
objectif. Cela distingue un plan encore exécuté d’un refus ou d’une stagnation.
Les réservations continuent d’envelopper les capsules par leurs sphères : cette
géométrie conservatrice peut nécessiter davantage de décalage que le seul rayon
horizontal. [Paramètres et contrat public](../../../../docs/arrival_subregions.md).

Les blocages d’évitement local motivent aussi la composition ORCA/MAPF local
étudiée par [Dergachev et Yakovlev](https://arxiv.org/abs/2107.00246). Cette source
éclaire la séparation des responsabilités ; nos résultats viennent des replays
retenus, sans import de leur code ni transfert de leurs garanties.

## Limites et rejeu

Le mode réservé était déjà disponible : les gains 9→15 et les arrivées sous
fenêtre 10 s proviennent de sa **sélection et configuration explicites**, pas
d’un nouveau correctif CBS. Le mode spatial historique reste le défaut.
Les grandes foules à seize, le réactif seul, les autres corps/topologies et la
physique hôte externe restent ouverts. Les preuves C/Java du lot natif précédent
sont conservées ; ces nouvelles combinaisons de capsules ne constituent pas
une qualification C/Java de bout en bout.

```powershell
python tools/test/development.py --scope editor-capsule-reservations --build build/Windows/editor --configuration Release --jobs 2
```

`campaigns.tar.xz` conserve les scènes, régions originales, rapports, échecs et
observations partielles ; `validation.tar.xz` conserve le scope Windows. Tous
les membres sont relus par SHA-256 et les JSON parsés après compression CRC64.
Recettes, identités des runners, sources normalisées et manifeste sont conservés.
Les rapports WSL vivants restent sous `/tmp`, puis sont copiés une fois terminés.
[Identités](identity.json), [Windows](summaries/windows-37.json),
[Linux](summaries/linux-37.json), [manifeste](manifest.json).

![Capsules : mêmes régions finales](images/capsule-coordination.png)
![Horizon d’observation](images/simulation-horizon.png)
