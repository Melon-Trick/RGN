# Surcharges typées et accès privés — 10 septembre 2026

Les quatre groupes restants de corps exacts C++ de production d'au moins
30 tokens sont traités, avec leurs seuils de détection inchangés :

- Les bornes quantifiées et flottantes utilisent un même prédicat typé.
- Les cinq surcharges endian partagent l'échange des octets sur deux ou quatre octets.
- Le collecteur de tuiles existant prend aussi en charge la validation et le hash des deux accès.
- La surcharge const privée et inutilisée du lookup de contexte est supprimée.

Les types des interfaces existantes sont conservés. Le helper de tuiles ne
convertit pas un tableau de pointeurs mutables en tableau de pointeurs const :
son type de sortie est déduit et chaque pointeur est affecté normalement.
Le lookup const supprimé n'était pas appelé, même par `state() const`, car
`unique_ptr` conserve un pointeur mutable vers son implémentation. Cette lecture
publique garde exactement le chemin utilisé auparavant.

Base : `9c06f48a`. [Résultats et empreintes](validation.json).

## Contrats avant/après

Les trois tests existants `ground-vectors`, `ground` et `avoidance` ont d'abord
été renforcés, puis exécutés avec succès avant toute modification de production.
Ils passent également après consolidation.

| Vérification | Couverture |
|---|---|
| Bornes | Un million de paires de boîtes, en quantifié et en float à trois échelles : quatre millions de vérifications |
| Oracle des bornes | Intersection de masques d'occupation discrets, indépendante du prédicat par comparaisons |
| Cas float supplémentaires | Contact en un coin, écart d'un flottant adjacent, comportement des comparaisons non ordonnées |
| Endian | 65 536 motifs par type, cinq types : 327 680 motifs avec inversion des octets et retour à l'état initial |
| Tuiles | Trois couches, collisions de hash aux coordonnées 0/8/−8, six capacités, suppression puis réinsertion d'une couche |
| Gardes des tuiles | Mesh non initialisé, sortie nulle, coordonnées absentes, capacité nulle ou négative |
| Évitement | Suppression du premier agent, déplacement du dernier dans le tableau, mises à jour et lectures const des IDs survivants |

Le contact entre bornes reste inclusif. Le prédicat conserve ses comparaisons
historiques en présence de NaN ; ce n'est pas une nouvelle garantie d'admission
de géométrie non finie. Les motifs endian couvrent exhaustivement les valeurs
16 bits, et un sous-ensemble des motifs 32 bits, y compris les bits de signe
et d'exposant. Les échanges ne réalisent aucune conversion numérique des floats.

Le test des couches vérifie 18 requêtes de capacités, l'ordre de la liste,
le filtrage des autres coordonnées et l'absence d'écriture au-delà du résultat.
Le collecteur privé mutable est aussi exercé pendant l'ajout et le retrait
des tuiles ; le test ne contourne pas son niveau d'accès.

## Régressions historiques

Les 84 tests natifs et les 31 intégrations Minecraft passent. Les 21 benchmarks
historiques gardent leurs seuils et leurs
[168 métriques non temporelles](benchmark-results.json) identiques à la base.
Les captures vectorielles précédentes conservent leurs 1 770 472 composantes
bit à bit. Les 54 partitions sur les trois maillages Recast conservent les
3 346 668 IDs de spans du lot précédent.

Les quatre images sont régénérées après les analyses lourdes dans
`build/Windows/typed-helpers-visual-review/` ; la vue obstacle 3D est examinée.
Les durées sont archivées dans `validation.json`, sans revendication de gain
de performance. Les intégrations Minecraft utilisent des observations simulées
et la suite native Linux n'a pas été rejouée.

## Audit et limites

Tree-sitter couvre 918 fichiers et 4 931 corps : aucun groupe de corps exacts
C++ de production d'au moins 30 tokens, et deux groupes Java à ce seuil.
Les [occurrences restantes](duplication.json) sont conservées. Les 73 groupes
C++ courts restent classés séparément, dont les wrappers des interfaces.
CPD exact conserve 22 groupes de blocs partiels C/C++ de production à
100 tokens, et jscpd historique reste à zéro avec ses seuils inchangés.

Ce résultat ne prouve pas zéro duplication globale : les candidats normalisés,
tables, cas courts et 88 fichiers signalés avec erreurs de parse restent ouverts.
Clang-tidy conserve les 94 diagnostics historiques sur 267 fichiers :
249 passent et 18 échouent. Un include direct manquant dans le test ajouté a
été corrigé puis recontrôlé ; ce résultat remplace celui du fichier dans le
balayage global. Les sources de kernel restent soumises aux exclusions
historiques du runner, et demeurent incluses dans les détecteurs de duplication.

## Rejouer

```sh
cmake --build build/Windows/native-dev --parallel 6
ctest --test-dir build/Windows/native-dev -R '^beyond-the-stars.(ground-vectors|ground|avoidance)$' --output-on-failure
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

Rejouer les intégrations navigation/replay avec la DLL reconstruite et
`verifyArchitecture`. Les [détecteurs](../../../../tools/lint/DUPLICATION.md)
conservent leurs versions et scopes. Le dernier changement d'include du test
n'appartient pas au scope jscpd ; CPD et l'inventaire des corps sont actualisés.
Les logs, captures et rapports bruts se trouvent dans `build/typed-helpers-*`.
