# Travail du parcours EES actuel

Profil privé sur `4af50207`, Windows GCC13 Release, catalogues physiques Volume
à24 agents, EES/borné1,25 ;caps1000000 contrôles,4096 admissions,64MiB inchangés.
Le moteur publié reste identique. Aucune stratégie nouvelle intégrée par ce lot.

| Retour / mode | Bornes | Conflits | Branches | Autres + racine | États retirés | Sans enfant |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Standard EES | 574282 | 135034 | 168224 | 122460 | 223 | 45 |
| Gabarits EES | 263201 | 27999 | 29884 | 137036 | 39 | 2 |
| Ordre EES | 583251 | 134363 | 159670 | 122716 | 209 | 46 |
| Repère EES | 576084 | 123987 | 177241 | 122688 | 213 | 46 |
| Standard borné | 567902 | 49904 | 84529 | 122336 | 99 | 10 |

Les trois refus restent au million, avec sorties vides et corps stationnaires
sûrs. Gabarits EES et standard borné arrivent. Les cinq contrôles ne constituent
donc pas cinq arrivées. Les trois refus actuels n'apportent aucune qualification
d'exécution dynamique. Toutes les sélections EES observées utilisent FOCAL ;
aucune sélection OPEN/CLEANUP sur ces quatre retours. Les estimations restent
figées et les portes d'admission inchangées ;ce profil ne démontre pas que la
famille FOCAL serait inutile ou qu'une autre sélection garantirait le progrès.

« Sans enfant » exclut le but et l'expansion interrompue :expansions complètes
sans enfant effectivement inséré. Leur travail est9941/11330/15377 sur les
trois refus, soit0,99/1,13/1,54% du million. Leurs parents et leurs contraintes
peuvent avoir contribué à la certification ;ces charges ne sont pas une économie
prédite. Bornes57–58%, conflits12–14%, branches16–18% :le nombre d'états et le
choix des partitions restent à examiner. Le mode borné arrive avec99 retraits.

Trois catégories validées :

- **Comptage indépendant** :six cas, trois échelles et expansion terminée/refusée ;
  phases exclusives imbriquées, restauration sur exception, enfants réellement
  insérés et expansion sans enfant. GCC13 strict et Clang22 ASan/UBSan passent.
- **Replays historiques** :cinq contrôles,50 métriques catalogue exactement
  égales au binaire actuel ;mêmes coûts, sorties, admissions, pics et quotas.
  Le total des phases rejoint le compteur natif ;les charges des bornes, retraits
  et insertions rejoignent indépendamment le précédent profil de rétention.
- **Isolation et revue** :un objet sur384 diffère dans l'archive privée ;hashes
  source/archive/binaire main inchangés. Le diagnostic observe les calculs payés,
  sans oracle additionnel, mutation de clés ni modification d'ABI. Figure native
  rendue via `tools/visualization` et inspectée.

![Phases exclusives](phase-work.png)

Légende :bornes = préparation admissible ;conflits = évaluation complète ;branches
= partition du domaine ;racine = préparation hors bornes ;autres = prévalidation,
captures et travail restant. La rétention ne charge aucun contrôle ici. Les axes
restent communs, configuration réelle affichée. Aucun gain CPU/process memory.

`measurements.json` conserve les observations par expansion et les résumés.
`inputs.json` identifie les sources et en-têtes privés ;snapshots `.txt` exclus du
produit. Les compteurs thread-local, vectors et I/O de diagnostic restent hors
PMR natif :aucune qualification mémoire transversale, parallèle ou réentrante.
Les logs bruts sont conservés. Le producteur retire uniquement la ligne exacte
du statut CLI, parfois intercalée entre deux flush des streams Windows, avant
de parser le JSON ;les octets mesurés sont conservés sans interpolation.

Les producteurs réutilisent les entrées historiques sous
`build/cbs-ees-20261009/history-inputs`, les arbres configurés et un seul objet
privé ;ce sont des inputs de validation, pas des entrypoints du produit.
Le premier lancement borné sans runtime GCC dans PATH n'a pas démarré ;il reste
sous `build/.../phases-bounded`, hors des cinq contrôles qualifiés. Aucun refus
historique, test, seuil ou référence supprimé pour obtenir ces résultats.

Référence de recherche relue :[EECBS, §2.2 et §4](https://jiaoyangli.me/files/2021-AAAI-1.pdf)
sur la priorisation des conflits et ses limites d'adaptation. Prochaine expérience :
prioriser avec les certificats de paire déjà calculés, sans nouvelle résolution,
avec lectures chargées et inconnus explicites. Ni une cardinalité complète ni un
port public nouveau n'est présumé disponible. PLAN-001 et ARCH-001 restent ouverts.
