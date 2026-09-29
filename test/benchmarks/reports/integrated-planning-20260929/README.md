# Intégration physique, foule, formations, CBS et calcul — 29 septembre

Checkpoint Windows ARM64 Release, ABI **1.117**, **543 fonctions C / 51 familles
de configuration**. Les commandes, configurations, sorties et JUnit sont dans
`validation.tar.xz`, avec leurs SHA-256 dans `validation-manifest.json`.
`validation-summary.json` donne les portées exactes ; `validated-source-hashes.json`
identifie les sources du lot. Aucun ticket PLAN-001 ou ARCH-001 n'est clos ici.

## Validation commune

| Campagne | Résultat et limite |
| --- | --- |
| Fonctionnelle élargie | 303/308 ; quatre échecs GPU dus au chemin Windows du pilote et un garde d'architecture corrigés ensuite |
| Checkpoint suivant | 48/48, 70 tests Python et Java complet |
| Publication finale | 51/51 et Java complet ; contient la correction d'exception des intentions et la première extraction du Runner |
| Priorité du budget explicite | 12/12 et Java ; dernier ajustement du type entier rejoué 1/1 en 1,76 s |
| Grands catalogues CBS | 8/8 ; Dungeon/Undulating, 2/4/8/16 membres, original/édité, deux sens, mêmes quotas |
| Contrats de benchmark | 21/21 |
| ABI/configuration minimal | 10/10, sans Ground/Avoidance/Vulkan |
| Java/publication | `check`, `nativeTest`, Spotless, Javadoc et vérification des artefacts passent |

Ces campagnes se complètent ; elles ne sont pas présentées comme une nouvelle
exécution globale unique sans échec. Le chemin `VK_DRIVER_FILES` doit employer
les séparateurs Windows pour ce pilote Adreno ; les quatre tests GPU repassent
dans les checkpoints suivants. Aucune certification Linux/macOS GPU n'est déduite.

## Non-régression et changement physique

Quatre comparaisons avec `209a4af3` passent huit alternances et leurs contrôles :
runtime-scalability, navigation-engine, registry-pipeline et multi-domain.
`advanced-runtime` refuse la comparaison : checksum **1 642 570 → 66 528**.
La sonde `vehicle-checksum` relie exactement le même benchmark et l'archive actuelle
avec le seul objet du modèle véhicule précédent : elle restitue **1 642 570**.
L'écart provient donc du contact corrigé, qui borne l'impulsion par le cercle
d'adhérence et supprime le gain d'énergie du pas centripète précédent.
[Invariants physiques et régression avant/après](../vehicle-contact-tracking-20260928/README.md).

Le checksum n'est pas neutralisé, la référence n'est pas remplacée et aucun gain
de performance n'est annoncé pour ce benchmark. Les temps bruts sont conservés ;
ils ne suffisent pas à déclarer une équivalence fonctionnelle ou temporelle.

## Qualité et architecture

Clang-tidy couvre 124 unités modifiées : 109 passent au premier scan, les quinze
autres après correction des includes et diagnostics documentés. Les preuves
isolées des extractions du Runner complètent ce scan. Le dernier passage sur cinq
unités détecte un faux `DeadStores` : la garde précédant `prepareForecast` est lue
sur le chemin d’exception, couvert par six variantes avant/après. Une annotation
locale documentée conserve cette garde ; le nouveau passage passe. Les tests négatifs gardent
leurs valeurs volontairement invalides et annotations locales justifiées.

JSCPD conserve les trois fragments d'imports Java déjà présents, aucun nouveau
fragment. L'audit syntaxique examine **1 817 fichiers / 9 912 méthodes** et signale
**207 fichiers avec limites de parsing** ; ce n'est pas une preuve de zéro code mort
ou de zéro duplication sémantique. Les deux groupes substantiels exacts en production
sont des wrappers FFI vers le même adaptateur avec types d'observation distincts,
et des décodeurs d'identités enum ; aucun solveur dupliqué n'en est déduit.

## Suite ouverte

- Prévisions froides d'avoidance encore synchrones, avec pointes proches d'une seconde.
- Formations continues validées sur couloirs compatibles ; déformations de colonnes
  en mouvement et cas Volume étroits restent à traiter sans réduire les corps.
- Foule à plus grande échelle, observations actualisées et couverture des capacités.
- GPU optionnel réellement exécuté mais plus lent que le CPU sur les charges mesurées ;
  construction des terrains et algorithmes incrémentaux restent sur CPU.
- Revue transversale des responsabilités, budgets et durées de vie toujours ouverte.
