# Initialiseurs de cohorte C : bornes explicites

Qualification ciblée du **24 octobre 2026**, référence `0d6a7e14`, sous LINT-002.
Les quatre constructeurs inline publics initialisent un objet local vivant par
`memset(&value, 0, sizeof(value))`. La destination est non nulle, son étendue est
celle de ce même objet et aucune longueur extérieure n'intervient. Les appels et
les affectations suivantes sont conservés. Quatre commentaires justifient une
annotation locale du seul diagnostic d'API, sans désactiver de contrôle global.
Ce lot qualifie ces appels bornés ; il ne corrige pas quatre débordements constatés.

Le [diagnostic Clang officiel](https://clang.llvm.org/extra/clang-tidy/checks/clang-analyzer/security.insecureAPI.DeprecatedOrUnsafeBufferHandling.html)
est évalué avec la configuration du dépôt et Clang22 installé. Les journaux
complets avant/après sont conservés. Aucun changement de politique d'analyse,
réglage utilisateur, schéma, disposition ABI1.139 ou baseline164.

## Cinq catégories vérifiées

1. **Revue des quatre bornes.** Une vérification retire uniquement les huit lignes
   de commentaires ajoutées et retrouve exactement le header initial. Les
   opérations d'initialisation, y compris leurs copies de représentation, restent
   intactes. Aucun wrapper mémoire ou nouvel owner n'est introduit pour masquer
   les appels ; ces constructeurs restent des contrats de données du port C.
2. **Analyse statique.** Les trois consommateurs préparation, continuation et
   cohorte ont chacun quatre alertes publiques avant, zéro diagnostic strict après.
   Les quatre sites uniques sont annotés après revue ; aucune propreté de
   l'ensemble des sources natives n'est déduite de ces trois unités.
3. **Identité du code.** Quatre unités prétraitées par plateforme sont identiques
   octet par octet, ainsi que les objets des sondes C11/C++20. Les82 objets de
   production du transport C et les archives natives sont identiques par OS.
   La bibliothèque C Linux est identique ; l'identité brute de la DLL Windows
   après réédition des liens n'est pas un critère de cette qualification.
4. **Consommateurs ABI historiques.** Huit contrats avant et huit après par OS,
   soit32 exécutions : cohorte, préparation, continuation, signatures C++, ancien
   consommateur V1, layout Java, layout V1.7 et exports. Retour de développement
   via `tools/test/development.py`, arbres configurés réutilisés. Aucun parcours
   Java FFM, Studio GUI, Recast ou campagne CPU relancé pour ces commentaires.
5. **Bornes mémoire.** Quatre constructeurs × trois placements de préfixe donnent
   12cas par langage et par OS, avant/après :96cas. Les octets extérieurs à
   l'objet destination gardent leur sentinelle et size/version sont vérifiés.
   Quatre replays Linux C11/C++20 sous ASan/UBSan et Memcheck ajoutent48cas ;
   zéro erreur/fuite, deux allocations et deux libérations Memcheck au total.
   Ces gardes ne créent aucune garantie universelle sur le padding d'une valeur
   retournée puis affectée ; les opérations historiques restent préservées.

`evidence.zip` conserve sources avant/après, sondes, objets, code prétraité,
commandes, reçus, inventaires SHA256 et journaux. Vérification autonome :

```sh
python test/benchmarks/reports/c-cohort-initializers-20261024/verify.py --check-source
```

La première collecte privée des objets Windows rencontrait une recette sans
`-o` avant la sélection des objets CAPI ; le filtre a été corrigé avant toute
compilation Windows du candidat. Aucun échec de contrat n'en est déduit.

LINT-002 reste ouvert : copies C11 restantes, format du callback piloté et autres
constats de l'inventaire daté. Aucun nouveau comptage global ; remaining reste
à120 cases cochées/102 ouvertes et11 tickets actifs.
