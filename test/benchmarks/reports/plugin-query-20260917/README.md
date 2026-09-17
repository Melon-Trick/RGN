# ARCH-001 — Contrat des requêtes de plugins

Windows ARM64, Release, LLVM-MinGW 20260826. Référence `f442e073`, candidat
`c5ec978a36a183a2f11a842299df95440e3ac436`. L'API de plugins passe à 1.2 ;
l'ABI hôte reste 1.39. [Contrat et limites](../../../../docs/plugin_query_contract.md).

| Validation | Résultat |
| --- | --- |
| CTest complet, corpus externe Recast et éditeur | 143/143 |
| CTest minimal | 83/83 |
| Bindings Java FFM complet/minimal | Passent |
| clang-tidy, cinq unités modifiées | Aucun diagnostic |
| jscpd, 723 fichiers, seuils inchangés | Aucun clone |
| Inventaire AST, 956 fichiers / 5 373 méthodes | Aucun nouveau groupe substantiel de production, exact ou normalisé ; 108 fichiers avec erreurs de parsing |
| Comparatif historique, 21 benchmarks | 20 concluants, 1 indéterminé |

## Régressions établies

Le même exécutable de test, lié à l'ancienne bibliothèque statique, échoue sur
quatre assertions : refus du writer ignoré, longueur infinie issue de points
finis, configuration invalide et politique native silencieusement ignorée.
L'option `--legacy-only` utilise une vraie structure de provider antérieure à
1.2, plus courte. Le candidat refuse ces quatre demandes sans publier de trajet.

Le callback C vérifie aussi les 32 valeurs de la politique native. Les tests
couvrent les capacités, changements de révision, rollback, anciens descripteurs
et propriétaires conservés après retrait des registres. Ils ne prouvent pas
la création d'un provider personnalisé depuis Java, encore absente.

Le premier rejeu complet conserve 142/143 et le minimal 82/83 : le nouveau test
de rollback attendait `registrationFailed`, alors que le contrat existant
renvoie `initializationFailed` avec le diagnostic précis. L'assertion vérifie
désormais ce code, ce diagnostic et l'absence de toute inscription résiduelle.

## Performance : campagne non acceptée globalement

Politique `native-common.json` inchangée, huit séries alternées avec contrôle
référence/référence. Toutes les valeurs fonctionnelles et ressources comparées
passent. Le contrôle temporel `multi-domain` reste indéterminé :

| Mesure médiane | Référence | Candidat | Contrôle, même référence |
| --- | ---: | ---: | ---: |
| Processus | 33,98 ms | 33,59 ms | 39,63 ms |
| Requêtes, compteur natif | 15,97 ms | 16,24 ms | 16,16 ms |

La limite du contrôle est 38,98 ms. Le dépassement se trouve dans la mesure
globale du processus ; sa cause n'est pas établie par les compteurs natifs.
Les quatre contrôles en première position de série sont plus lents ; ce constat
n'explique pas à lui seul le mécanisme. Aucun seuil modifié, aucune relance pour
obtenir un résultat vert et aucun gain de performance revendiqué. REG-002 reste
ouvert. Le candidat sous la limite ne suffit pas à accepter la campagne.

## Preuves conservées

[evidence.zip](evidence.zip) contient 654 artefacts : patch et empreintes des
sources, manifeste des exécutables de référence, résultats initiaux/finals,
régressions avant correctif, FFM, lint, audits, mesures brutes et données des
images natives. CRC et manifeste SHA-256 vérifiés.

SHA-256 de l'archive :
`77ed1ccb29ff2c7ed445aa5827d8bac8c467911a2818cab955ef422075da5c27`.

Ces images régénérées par le rejeu natif ont été inspectées. Elles vérifient le
maintien du scénario d'obstacle ; elles ne représentent pas les callbacks de plugins.

![Maillage, obstacles et corridors](obstacle-3d.png)
![Cycle de la marge et de l'obstacle](obstacle-margin.png)

ARCH-001 reste ouvert : ports de création et d'invocation C/Java pour
providers/planners, résultat complet, loaders/archives et consommateur éditeur.
