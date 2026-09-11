# Contrôles de référence — 11 septembre 2026

Base native : `22556a5a`. Ce lot change uniquement le framework Python, ses profils
et sa documentation. Les seuils restent de 10 % / 5 ms pour les durées de processus,
10 % et 320 ms pour la série de requêtes streaming.

## Protocole

Chaque paire mesure `référence, candidat, contrôle`, puis l'ordre inverse à la
paire suivante. Le contrôle exécute exactement la commande de la référence.
La comparaison référence/candidat garde son plafond ; deux comparaisons des
médianes référence/contrôle, dans les deux sens, détectent une incohérence.
Elle produit `inconclusive`, toujours bloquant. Un dépassement du candidat avec
un contrôle conforme produit `limit_exceeded`, sans attribuer une cause au code.

Le protocole reste borné : huit paires, une chauffe par version, aucun échantillon
retiré, aucune relance automatique. Les contrôles fonctionnels précèdent le
verdict de temps. L'identité d'un exécutable ne permet pas d'ignorer un échec.
Les médianes stables ne garantissent pas l'absence de bruit.

## Calibration réelle

WSL Ubuntu ARM64, GCC 13.3, Release sans instrumentation. Les trois rôles pointent
vers le même exécutable et les mêmes arguments pour chacune des 21 entrées de
l'inventaire natif, y compris `link-publication`. Les **546 exécutions**, chauffes
comprises, passent les contrôles de résultats et de temps. Les 21 contrôles de
référence sont conformes. Le cas `world-state`, qui avait exposé REG-002, mesure
ici 36,39 / 35,03 ms pour les rôles référence/candidat ; ce résultat ne supprime
pas l'échec historique conservé dans le rapport Morton.

`calibration.json.gz` conserve mesures brutes, ordre, médianes, min/max, dispersion,
limites, empreintes des exécutables, configuration et environnement. Le champ
`purpose: timing-calibration` distingue cette mesure d'une approbation du candidat.
La calibration ne modifie aucun seuil et ne lance pas les extensions spécialisées.

Deux arrêts d'infrastructure sont également conservés :

- `preflight-timeout.json.gz` : l'inventaire Git initial dépasse 30 secondes avant
  la première mesure ; cet inventaire a été retiré de la commande finale.
- `report-write-failure.json.gz` : remplacement atomique du JSON refusé sur
  `/mnt/c`, pendant les mesures Ground. Une lecture Windows concomitante est
  compatible avec ce verrouillage. Les douze benchmarks terminés et toutes les
  mesures disponibles sont conservés ; cette tentative n'est pas approuvée.

La campagne complète de calibration utilise ensuite `/tmp/bts-timing-controls`
pour ses rapports actifs, toujours avec les exécutables du même build sur
`/mnt/c`. Seuls les rapports terminés sont recopiés dans le dépôt. Il s'agit d'une
correction du stockage des preuves, sans sélection de mesures favorables.

## Validation

Le profil complet passe contre la référence `22556a5a` : **87/87 tests sur chaque
version, 21/21 contrats et 21 benchmarks en huit paires avec contrôles**. Les
168 métriques hors temps par paire restent conformes. Les 29 variantes streaming
produisent les mêmes 2 199 278 octets, SHA-256
`6596a27dba420b76942331a0b5681816378568999815660d6606d1087efcbcdd`.
La série de 32 requêtes mesure 286,681 ms de médiane côté candidat, maximum
300,205 ms, soit 8/8 mesures sous le plafond de 320 ms. Les 20 scénarios des
catalogues passent leur rejeu et leur comparaison. Quatre PNG de preuve sont
régénérés par les tests visuels et relus visuellement : axes, légendes et métriques
lisibles, sans texte tronqué observé. Leurs empreintes figurent dans `validation.json`.

`full-regression.json.gz` conserve cette campagne, avec les JUnit compressés
correspondants. Les empreintes Git indiquent la base native ; les empreintes des
scripts dans `validation.json` identifient le framework testé avant son commit.

Le profil minimal, Ground/avoidance/visuels désactivés, passe également :
**66/66 tests par version, 17/17 contrats, 17 benchmarks et 136 métriques hors
temps par paire**, avec les mêmes huit paires et contrôles de référence.
`core-regression.json.gz` et ses JUnit conservent ce rejeu.

Les deux copies fautives du véritable benchmark de 250 000 triangles sont
recompilées et rejetées pour le motif attendu : résultat incorrect et ajout de
400 ms dans la série de requêtes. `mutations.json.gz` conserve ces refus.

**31/31 tests passent sous Windows ARM64 et WSL ARM64.** Ils couvrent les profils
stricts et hérités, les vrais processus en erreur, les contrats CMake, les échecs
de preuve, les contrôles instables dans les deux sens, les résultats incorrects,
les ressources divergentes, l'absence de contrôle requis, le nombre fixe d'appels
et la conservation de tous les refus de calibration. L'échec historique REG-002
reste rejeté avec son seuil initial ; aucun contrôle ne lui est inventé après coup.

[Fonctionnement et commandes](../../../../tools/test/NATIVE_REGRESSION.md#reference-controls-and-machine-calibration).
REG-002 reste ouverte pour caractériser les machines de référence et la cause
système du bruit ; les contrôles internes streaming/catalogues gardent leur
protocole existant.
