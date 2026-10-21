# Construction nommée des membres de cohorte C++/Java

Référence `21f094554829dade84fbc7df1ab74c5d3f9f716a`, 21 octobre 2026.
PLAN-001 / ARCH-001 : ergonomie dans le pipeline actif, aucun cas Ground clos.

## Contrat et consommateurs

Le membre de cohorte réunissait seize arguments positionnels, dont plusieurs
entiers, flottants et vecteurs voisins. Les appels réels indiquent maintenant
leurs noms : initialisation désignée C++20 dans Studio, le transport C et la
fixture native ; `StationaryCohortMember.builder()` dans le client Java FFM.
Le type C++ public et son layout restent inchangés. Le builder Java est imbriqué
dans son type valeur propriétaire ; il ne possède ni algorithme ni ressource native.

Six marqueurs privés distinguent l'omission de chaque champ numérique d'un zéro
explicite. Ils servent uniquement à la construction ; le membre construit ne les
retient pas. Les références sont validées par le constructeur canonique, avec le
nom du champ dans les refus de null. Ce même constructeur conserve la validation
du quota et l'unique copie immuable de la liste des modes. Il reste public pour
la compatibilité des clients existants et sert le builder : aucun chemin obsolète
concurrent n'est introduit.

Construire un membre n'invoque ni oracle, ni préparation, ni publication. Le
builder réutilisable conserve exactement les valeurs explicites, y compris les
zéros ; les contraintes métier natives et permissions restent contrôlées lors de
la préparation. Les durées de vie empruntées demeurent celles du contrat public.
ABI 1.137, schéma Studio 10 et défauts inchangés. Le builder ajoute un objet de
construction Java temporaire, hors ledger natif ; aucun gain CPU/mémoire revendiqué.

## Quatre catégories

1. **Construction et compatibilité Java.** Six omissions numériques doivent
   identifier leur champ ; constructeur historique et builder donnent les mêmes
   valeurs. Copie de modes, réutilisation, zéro explicite et null nommé testés.
   Le compteur d'oracle et le ledger restent inchangés pendant la construction.
   Les 96 variantes de cohorte FFM utilisent désormais le builder et passent
   sur Windows et Linux, avec styles, Javadoc et publication Maven locale.
2. **Contrats des consommateurs.** Windows : 17 CTests passent, dont propriétaire
   C++/C, transaction Studio, préparation, continuation et gardes. Desktop compilé.
   Linux : les mêmes 17 contrats passent. Gradle `check`, `nativeTest`, `build`,
   `verifyPublication` passent sur chaque OS dans un unique graphe par hôte.
3. **Identité native.** Les trois objets reconstruits par OS sont identiques
   octet par octet à la référence. Les deux archives SDK natifs complètes sont
   également identiques avant/après ; aucun objet du SDK n'est substitué.
   Les anciens benchmarks natifs du [lot parent](../prepared-initial-admission-20261021/README.md)
   portent donc sur les mêmes SDK ; ils ne sont pas remesurés pour cette
   transformation de construction. Objets avant/après et empreintes conservés.
4. **Revue.** Format C++ et Spotless appliqués, garde des imports Java passant.
   Trois unités, référence/candidat : 18 étapes Clang/tidy strict/cognition passent.
   Les complexités cognitives restent identiques, maximum 23 dans les relevés.
   Le premier essai de référence
   déplacée en `/tmp` ne trouvait pas un include relatif Studio ; recette réparée
   avec `-iquote` sur le répertoire d'origine, sans modifier le source de production.

## Preuves et reprise

`manifest.json` épingle sources normalisées LF et entrées de `evidence.zip`.
Les recettes gardent les chemins de la machine mesurée ; les builds configurés
et binaires complets restent locaux. Aucun objet interne du SDK n'est remplacé.
Le [guide développeur](../../../../docs/sdk_development.md) relie les trois
consommateurs réels et précise la présence des champs et leur ownership.

```sh
python test/benchmarks/reports/cohort-named-inputs-20261021/verify.py --current
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --publication
```

La seconde commande est le parcours développeur ; la recette conservée ajoute
les deux contrats de propriétaire C++/C et les gardes numériques/de packages,
et construit aussi le desktop sous Windows. Sous Linux : arbre headless existant.
Les benchmarks et corps des algorithmes natifs ne sont pas changés par ce lot.
Les neuf grands refus Ground, l'orchestration de capture cognitive 47 et les
coûts Git/WSL restent ouverts ; ce lot ne constitue pas une qualification globale.
