# PLAN-001 — arrêt collectif, 30 septembre 2026

Le scénario initial de 128 agents atteint **128/128 arrivées** avec la stratégie
optionnelle `stopping`, exposée en C++/C/Java et dans Studio (« Arrêt collectif »).
La stratégie historique `destination` reste le défaut. **Les quatre lots ne sont
pas clos** : en inversant seulement l'ordre du groupe, 118/128 agents arrivent,
puis le mouvement est refusé. Cette trace négative est conservée.

![Trajets observés et arrivées](crowd.png)

## Scénario et résultat

128 corps de rayon 0,30 m convergent depuis un cercle de rayon 20 m vers une
région d'arrivée de rayon 10 m. Le terrain, les profils, le pas de 1/60 s et les
budgets restent identiques ; seule la stratégie de prévision change.

| Mesure | Résultat avec arrêt collectif |
| --- | --- |
| Arrivées | 128/128 en 904 pas, soit 15,066667 s simulées |
| Séparation minimale entre centres, sur tous les segments balayés | 0,600077879 m, diamètre 0,600000024 m |
| Vitesse / accélération / jerk maximaux observés | 3 m/s / 8 m/s² / 64 m/s³ |
| Mémoire retenue maximale | 870 736 octets, budget inchangé de 2 Mio |
| Travail cumulé | 1 701 031 pas prévus ; 7 447 567 contrôles de paires |

La scène compressée de régression est
`tools/editor/tests/fixtures/crowd128-stopping.json.gz`. SHA-256 du JSON décompressé :
`9836188e6accc3b35d2997a5879a7e56126f2125a90b8709b6e506020ffcf3a4`.
Le runner déclare `navigation=succeeded`, `physics=not_simulated` : les contrôles
de dynamique et de corps balayés passent, sans prétendre à une simulation physique
externe. Le code de sortie 3 conserve cette distinction.

## Correction et contrats

La stratégie certifie d'abord le freinage collectif jusqu'au repos exact. Elle
essaie ensuite des premiers pas demandés, chacun suivi d'un freinage, avec les
mêmes contrôles de support, séparation, dynamique et budgets. Une proposition
refusée ne remplace pas le groupe déjà certifié. Sans certificat initial complet,
elle refuse. Annulation et échéance restent des interruptions.

Les acteurs les plus lents ont priorité, puis l'ordre d'entrée départage les
égalités. Ce choix ne garantit pas l'arrivée : les destinations occupées et la
sensibilité à l'ordre restent ouvertes. La publication atomique et le cache sont
partagés avec la stratégie historique, sans second moteur de mouvement.

La projection continue reste bornée au voisinage de progression de la courbe et
s'applique à l'approche des régions d'arrivée explicitement configurées. Un échec
d'allocation pendant la prévision conserve les observations originales pour le
repli réactif ; la régression échoue sur l'implémentation intermédiaire fautive.

ABI **1.121**, 551 fonctions et 51 configurations contrôlées. L'ancienne structure
C de 56 octets utilise `destination` ; le nouveau champ sélectionne la stratégie,
et les valeurs inconnues sont refusées. Java conserve son ancien constructeur.

## Validation conservée dans validation.zip

- `stopping-coordination-final/20260930-161008-eae540e6` : 32 contrats natifs,
  Java FFM, Spotless et Javadoc passent.
- `stopping-minimal/20260930-160746-2cfd9431` : bindings et Java contre la
  bibliothèque minimale passent.
- `stopping-session/20260930-160146-22e04df5` : sept contrôles de session,
  actions et corpus Recast, avec terrains édités, passent.
- `stopping-editor-final/20260930-160553-4f28f51a` : sept tests ; 16 replays
  Ground/Volume, originales/éditées, aller/retour, deux stratégies, exactement
  équivalents entre pas synchrone et asynchrone. Persistance et préparation des
  jobs couvertes aussi.
- `stopping-crowd-final/20260930-161616-60b5c733` : rejeu natif et audit indépendant
  de toutes les paires balayées passent, en 26,60 s compilation comprise.
- `stopping-timing-final` : avoidance, path-following et trajectory passent les
  seuils historiques de `native-common.json`, avec huit alternances et contrôles.
  Référence `209a4af3` ; **campagne ciblée de trois benchmarks**, pas une validation
  de tous les benchmarks du dépôt.
- `stopping-tidy-final` : 14 unités sans diagnostic ; `delivery-tidy-final.log`
  conserve le dernier contrôle des deux unités encore modifiées.
- `duplication.json` : 12 fichiers, 51 méthodes, aucune duplication exacte et
  aucune erreur de parsing. Une similarité normalisée concerne des petits setters
  Java écrivant des champs distincts ; ce contrôle ne couvre pas tout le dépôt.
- `allocation-before.log` et `allocation-after.log` : régression négative puis
  réussite du repli après refus mémoire.

Rejeu :

```text
python tools/test/development.py --scope editor-crowd
python tools/test/development.py --scope coordination
python tools/test/development.py --scope editor-intents
```

`validation.zip` conserve aussi les essais infructueux et leur configuration :
le mode destination courant refuse à 2,50 s ; `variants/reverse-order.report.json`
s'arrête après 118 arrivées ; `variants/outward.report.json` est une **fixture
invalide** dont les corps se recouvrent au départ. Les prototypes `safety*`,
`strategy*` ne sont pas des résultats de la version livrée. Un regroupement des
16 replays dans un seul test avait dépassé 180 s : les deux stratégies ont désormais
chacune leur test, avec le même plafond de 180 s. Le timeout initial est conservé.

## Suite ouverte

Résoudre l'occupation des destinations et les priorités de groupe, puis terminer
les observations/actions composées de congestion, la progression des foules
incrémentales, les formations/CBS plus grandes et les validations GPU. Voir
`remaining.md`, `tickets.md`, `debt.md` et `strat.md`.
