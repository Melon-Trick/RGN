# Rétention des campagnes Studio — 30 septembre 2026

Les campagnes CTest accumulaient une copie brute de tous les rapports à chaque
exécution. Elles conservent désormais un ZIP indépendant, après relecture SHA-256
de chaque fichier et comparaison avec l'original. Aucun résultat antérieur n'est
écrasé. Les échecs et rapports partiels des timeouts sont conservés ; une erreur
d'archivage laisse les originaux dans le répertoire temporaire indiqué.

## Validation conservée

`validation.zip` contient les rapports de `tools/test/development.py`, les logs
et JUnit ciblés, ainsi que le résumé JSON de la dernière campagne native.

- **77 tests Python passent**, dont sept contrats d'archivage : contenu exact,
  refus d'écrasement, destination récursive, mutation pendant la copie, campagne
  échouée, timeout et conservation des originaux si l'archivage échoue.
- **Trois contrats natifs passent** : domaines de vitesse atteignables, enveloppes
  cinématiques et avoidance physique. Les exécutables sont reconstruits depuis
  le code validé `e2319a7d` ; aucun changement natif n'est livré dans ce lot.
- **24/24 scènes Studio passent** avec la sauvegarde ZIP finale. Le test CTest
  dure 39,91 s ; ce n'est pas une comparaison de performances, le nettoyage
  d'archives étant exécuté simultanément.
- Cette campagne conserve **49 fichiers**, de **245 750 969 octets** à
  **28 405 748 octets**, soit environ **88,4 % d'espace économisé**.

Le premier lancement Python a échoué faute d'accès aux répertoires temporaires
Windows dans le bac à sable. Son rapport est conservé ; la relance avec l'accès
nécessaire puis la suite finale passent. Aucune limite de navigation n'est changée.

## Consultation

Les anciens rapports locaux compressés restent à côté de leur ancien répertoire,
avec le suffixe `.zip`. Extraire une archive dans un répertoire de consultation
avant d'utiliser les outils JSON existants :

```sh
python -m zipfile -e <archive.zip> build/evidence-review/<id>
```

Les scènes utilisateur, sources, arbres de compilation et références Git de
validation sont conservés. Les sorties explicites de `headless.py --output`
restent des JSON. Ce lot ne clôture aucun des chantiers de navigation ouverts.

## Nettoyage local terminé

`cleanup.json` inventorie les **212 répertoires** archivés, leurs tailles et les
SHA-256 des ZIP locaux. Toutes les empreintes ont été revérifiées après le
nettoyage ; les copies brutes correspondantes sont absentes.

| Résultats générés | Dossiers | Espace libéré |
| --- | ---: | ---: |
| Anciennes campagnes Studio | 127 | 25,69 Gio |
| Essais de lissage et formations | 62 | 14,49 Gio |
| Autres replays Studio terminés | 23 | 2,47 Gio |
| Total | 212 | **42,64 Gio** |

Les résultats passent de **48,35 à 5,71 Gio**. L'inventaire local du dépôt passe
d'environ **79,52 à 36,94 Gio** ; le disque dispose de **45,98 Gio libres** à la
fin du nettoyage. Ces mesures excluent les liens et fichiers non accessibles
depuis Windows, notamment les liens d'environnements Linux.

Les archives de nettoyage restent dans `build/`, à côté de l'ancien chemin de
chaque dossier ; elles ne sont pas ajoutées à Git. Les preuves suivies existantes
et les scènes utilisateur sont intactes. Les exécutables, objets de compilation,
toolchains et références de benchmark restent disponibles pour la suite.
