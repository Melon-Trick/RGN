# Normes et directions binary32 — KIN-001 / ARCH-001

Le calcul `sqrt(dot(v,v))` pouvait retourner zéro ou l’infini alors que `v`
était fini et non nul. Sa normalisation annulait alors une direction utile.
Un probe physique isolé a retrouvé ce défaut dans un blocage à très petite
distance d’une jonction ; les refus avec gravité ont une autre cause observée.

Le propriétaire reste `Vec3`, dans la fondation native. Lorsque son carré est
normal, les opérations historiques sont conservées. Pour un vecteur fini dans
la plage fragile, la norme est calculée après élargissement en binary64 ; la
normalisation divise avant de rétrécir les composantes. Le seuil comparé reste
la norme float et l’epsilon du consommateur. Aucun réglage, mode ou owner ajouté.
`lengthSquared()` reste un produit scalaire float brut. Une norme qui dépasse
réellement float reste infinie, mais sa direction finie reste normalisable.
Les entrées non finies conservent le chemin IEEE historique, sans garantie de
direction finie. Les preuves utilisent l’environnement IEEE usuel avec sous-normaux,
pas un mode hôte qui les force à zéro.
La garantie de direction suppose des composantes finies et un epsilon fini non négatif.

Le helper est un calcul de valeur pur, partagé par les deux méthodes ; O(D)
temps et O(1) stockage pour D=3, sans allocation ni autorité. SOLID n’impose
aucune interface virtuelle à ce calcul. La revue vérifie son contrat et son
propriétaire existants, l’absence de dépendance hôte et de logique recopiée
dans les adaptateurs. Les conditions physiques restent chez leurs propriétaires.

| Catégorie du noyau isolé | Cas | Échecs avant | Échecs corrigés par OS |
| --- | ---: | ---: | ---: |
| Toutes les puissances binary32, axes et signes | 1 662 | 834 | 0 |
| Vecteurs mixtes, permutations et plages fragiles | 96 | 48 | 0 |
| Normes réellement débordantes et directions finies | 2 | 2 | 0 |
| Zéros et seuil epsilon explicite | 11 | 4 | 0 |
| Conservation des bits ordinaires | 4 096 | 0 | 0 |

Le témoin rouge compile puis échoue sur888 cas. Le premier essai de compilation
du test avait quatre promotions float/double implicites ; elles ont été rendues
explicites, sans retirer d’assertion. Les13 seuls contrats par OS passent :
noyau, suivi, contrôleur/frontières, quatre familles look-ahead, représentation
cinématique, Lab plat/procédural et32 routes Recast. La configuration de test est
vérifiée par neuf seuls tests Python ; l’essai sans TEMP possédé refusait deux
créations de scratch, le même module sous le propriétaire explicite passe.
La première enveloppe Linux expire pendant la recompilation après900s : aucune
qualification de tests déduite. Configuration réussie et échec conservés, descendants
confirmés terminés ; le même build reprend avec ses objets, sans nouvelle copie,
reconfiguration ou changement de toolchain/plafond. Le wrapper privé possède
désormais les groupes de processus avant nettoyage. Les13 contrats passent à la
reprise ; revues stricte/cognitive Clang22 des deux unités propres. Pas de revue
Clang Windows, campagne Java/CBS ou qualification CPU globale.

Les32 scènes/routes/statuts Recast et leurs longueurs d’exécution restent
identiques sur chaque OS :24 arrivées,4 incomplètes,4 indisponibles. Les64 CSV
sont vérifiés sous V/A/J réels sans epsilon ajouté. Les préparateurs7/8 gardent
12/12 allers-retours chacun ; le probe optionnel de couture reste36/72 bloqué.
Les timings des campagnes de compilation concurrentes ne constituent pas un
comparatif de performance.

Le probe hôte garde exactement les12 CSV historiques à gravité normale.
Toutes ses commandes nominales valides passent le support ; les sept refus
surviennent après une observation physique hors de ce support. L’ablation de
gravité seule ne les résout pas tous :

| Variante privée | Allers-retours complets | Refus natifs | Plafonds | Assertions du but original |
| --- | ---: | ---: | ---: | ---: |
| Original, gravité normale | 0 | 7 | 5 | 0 |
| Corrigé, gravité normale | 0 | 7 | 5 | 0 |
| Original, gravité nulle | 3 | 1 | 3 | 5 |
| Corrigé, gravité nulle | 4 | 1 | 1 | 6 |

Ces dernières assertions sont conservées : l’Engine accepte le but résolu par
projection, tandis que le témoin physique impose sa distance au but original.
Les six distances sont recalculées ; aucune assertion n’est affaiblie et ces
cas ne sont pas transformés en qualification physique. Un modèle stateless
`INavigationMotionModel` ne peut pas devenir une mutation du Jolt vivant ;
composition/prédiction, certificat et unique autorité hôte restent séparés.

![Vitesse physique dans le probe sans gravité](norm-speed.png)

Orange : référence jusqu’au plafond, turquoise : correction jusqu’à l’aller-retour
et maintien au repos. Mesures du vrai corps Jolt, sans gravité dans cette seule
ablation ; il ne s’agit ni de la configuration nominale ni d’un benchmark CPU.
Les observations dupliquées à une transition sont dédupliquées par tick,
sans enlever d’intervalle physique. Rendu par l’outil existant de visualisation,
inspecté, avec sa configuration réelle et sa provenance dans les preuves.

Les contacts/mutations et corps supplémentaires restent ouverts. Ce correctif
ne qualifie ni toute l’arithmétique du projet ni la progression sous toute réponse
d’hôte. Le compteur remaining reste128/222.

`qualification.json` identifie sources et reçus ; `evidence.tar.xz` conserve
rouge/vert, échecs d’outillage, commandes, revues, archives Linux et observations
hôtes. Le vérificateur réutilise les lecteurs du rapport parent conservé et
recalcule les bornes des traces. Rejeu en lecture seule :

```powershell
python -X utf8 test/benchmarks/reports/vector-norm-range-20261029/verify.py --check-source
```

Retrait après vérification :128 080 288 octets logiques Windows en fin de lot,
plus22 378 362 pour le prototype fermé et15 402 de bytecode créé par l’import
du vérificateur, soit150 474 052 octets au total. Le vérificateur désactive
désormais cette écriture de bytecode. Archive conservée :14 860 648 octets ;
builds configurés et références physiques/historiques préservés. Aucun scratch
`rgn-vector-norm-*` ou `rgn-norm-plot-*` ne subsiste sous `/tmp` ; aucune réduction
du disque virtuel WSL n’est déduite de ces suppressions.
