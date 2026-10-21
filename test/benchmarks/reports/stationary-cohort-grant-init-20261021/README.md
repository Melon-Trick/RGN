# Plafonds collectifs explicitement non accordés

PLAN-001, parent `35aa39d7`, 21 octobre 2026.

Une déclaration C++ `StationaryCohortGrant grant;` laissait ses trois plafonds
requis indéterminés. La déclaration avec `{}` et les initialiseurs C/Java
avaient déjà leurs zéros ; les deux syntaxes C++ doivent garantir le même refus.
Chaque plafond requis reçoit maintenant un initialiseur vide. Zéro est un
sentinel structurel de permission absente, aucun budget comportemental n'est
ajouté. L'agrégat, les champs publics, l'ABI1.137, les choix explicites et les
constantes de configuration restent identiques.

## Quatre catégories de vérification

1. **Contre-exemple déterministe.** Le nouveau test déclare un grant constexpr
   sans `{}` : compilation refusée sur le parent parce que les plafonds sont
   indéterminés, puis compilation réussie et assertions à zéro après correction.
   Aucun contenu de pile aléatoire ni lecture runtime indéfinie ne sert de témoin.
2. **Permission partielle.** Les sept combinaisons omettant au moins un des trois
   plafonds refusent `invalidRequest`, avant callback, ordre, pas physique ou
   contrôle de certification ; chaque admission est libérée. Les 192 variantes
   antérieures avec grant explicite restent dans ce même contrat propriétaire.
3. **Parité et consommateurs.** Quatre contrats Windows courts puis 13 contrats
   ciblés Windows et 13 Linux passent, avec la suite Java FFM/Spotless/Javadoc
   par plateforme. C11, layout/exports, identité Java, transport, paquets et
   baseline numérique restent vérifiés. Aucune source C/Java ni structure de
   transport n'est modifiée. Pas de nouvelle campagne globale ou Recast : ce
   correctif d'initialisation ne change aucun algorithme pour les grants valides.
4. **Revue et mémoire.** Contrat renforcé compilé Clang, tidy et revue cognitive
   ciblée passent ; diagnostics hérités hors unité restent supprimés comme dans
   le lot précédent, sans qualification globale. Memcheck : 18 127 allocations,
   18 127 libérations, zéro erreur/fuite. Formatage des deux fichiers contrôlé.

Le coût ajouté est l'initialisation de trois scalaires par grant : O(1) temps et
stockage inchangé, sans callback, recherche ou allocation. Il s'agit de définir
le contrat d'initialisation, pas d'une optimisation ni d'un gain CPU.
Le [profil et les campagnes étendues du lot propriétaire](../stationary-cohort-owner-20261021/README.md)
restent des preuves datées de leur périmètre, sans nouvelle mesure revendiquée ici.

## Preuve autonome et suite

```sh
python test/benchmarks/reports/stationary-cohort-grant-init-20261021/verify.py
python test/benchmarks/reports/stationary-cohort-grant-init-20261021/verify.py --current
```

Le manifeste SHA-256 et `evidence.zip` conservent sélection/JUnit, logs complets,
recettes, sources figées, déclaration du parent et contre-exemple rouge. Les
recettes réutilisent `tools/test/development.py --policy` et les arbres configurés ;
les rapports Linux ont été écrits sous `/tmp` puis copiés après achèvement.
Le vérificateur vérifie la preuve, sans recompilation. `--current` contrôle en plus
les sources normalisées et le binaire Memcheck actuels.

Prochaine action inchangée : permission/grant et persistance Studio, revalidation
hôte puis publication/exécution collective. Les neuf grands refus Ground, les
104 cases ouvertes et PLAN-001/ARCH-001 restent ouverts. Aucune case n'est close.
