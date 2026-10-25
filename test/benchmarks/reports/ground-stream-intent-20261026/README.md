# Intention de construction streaming figée avant les callbacks

STREAM-001 / ARCH-001 / REG-002, 26 octobre 2026, référence `3eb65697`.
`GroundNavigationStream::synchronize` relisait les réglages de build appelants
après les callbacks de géométrie. Ceux-ci pouvaient rendre l'intention acceptée
invalide, changer son maillage ou relever son grant pendant la tentative.

Le propriétaire capture désormais une valeur `GroundBuildSettings` avant tout
appel virtuel de géométrie. Partitionnement, builds, refinement, fingerprint et
publication utilisent cette même intention. La politique streaming était déjà
capturée par `effectiveSettings`. Les changements appelants restent visibles et
peuvent servir à une **nouvelle demande explicite**. Aucun nouveau mode, défaut,
quota, état global, type public ou chemin de publication n'est ajouté.

Le contrat existant remplit Intent/Candidate : valeur privée cohérente et candidats
préparés sous leurs limites d'entrée. Les sources/certificats et l'admission
atomique restent chez leurs propriétaires ; aucune autorité de mouvement ne change.
La copie scalaire fixe prend O(1) temps/espace auxiliaire, sans allocation/callback.
Les captures, calculs et réclamations des propriétaires restent hors de ce coût.

## Cinq catégories de preuve

1. **Rouge/vert causal.** Le développement Windows construit puis refuse les
   72 variantes originales : 72 erreurs de capture et 72 routes/maillages erronés,
   aucun échec de baseline. La fixture finale ajoute 24 cas de grant : un seul
   objet compilé depuis l'ancien propriétaire, lié avec le reste du SDK actuel et
   le même objet de fixture finale, reproduit ces erreurs et les 24 renouvellements
   interdits. Le SDK corrigé passe les 96 scénarios par OS. Trois partitions,
   bulk/visitor, résolutions 1/1,5, translations 0/5 000 et trois mutations sont
   couverts. La génération admise reste intacte après refus ; une demande ultérieure
   explicite peut utiliser le grant modifié. La fixture commune existante est réutilisée.
2. **Anciens consommateurs et ports.** Les 24 contrats Ground passent par OS,
   puis le contrat final renforcé est rejoué seul. Les neuf contrats bindings
   passent par OS, puis Gradle check/nativeTest/publication. Windows conserve
   séparément les neuf passages natifs et le graphe Gradle préparé réussi.
   ABI 1.139, schéma, constantes et baseline numérique sont conservés.
3. **Corpus externe.** Les six configurations Recast à 64 paires, deux sens,
   avant/après édition, donnent **1 536 comparaisons / 281 073 points**.
   Les douze résumés sont identiques à la référence conservée, sans refus de
   support ni point orphelin. L'observateur omet explicitement la fixture physique ;
   aucune nouvelle qualification d'exécution corporelle n'est déduite.
4. **Revue et mémoire.** Deux unités Clang-tidy22 propres, puis la fixture finale
   seule propre après renforcement. Memcheck SDK complet : configuration 154 175,
   ownership 695 et publication 285 361 allocations/libérations ; **440 231** au
   total, zéro erreur et zéro octet vivant. Les 559 814 175 octets cumulés alloués
   ne décrivent ni RSS ni mémoire retenue. La configuration réutilise le runtime
   normal ; les deux fixtures qui remplacent new/delete utilisent le
   [protocole déjà qualifié](../allocation-fixtures-20261025/README.md).
5. **Non-régression.** Les objets des vingt workloads sont identiques ; dix-neuf
   exécutables sont identiques. Seul `ground-streaming` change. Les 21 gardes
   absolus et ses huit triplets stricts/temps/contrôle passent. Maximum interne
   candidat 213,995 ms, référence 258,647 ms et contrôle 220,712 ms sous 320 ms.
   Médianes internes : candidat 199,540 ms / référence 207,271 ms / contrôle
   198,1885 ms. Série unique ; aucun gain CPU ni clôture d'horloge globale revendiqué.

![Contrats natifs avant et après](intent.png)

Rouge : scénarios refusant le contrat avant ; vert : zéro échec après sur les deux
OS. Les 72 erreurs de route secondaires ne sont pas ajoutées aux 72 cas de capture.

## Reproduction, incidents d'outillage et suite

```text
python test/benchmarks/reports/ground-stream-intent-20261026/verify.py --check-source
```

Les sources avant/après, fixture rouge, commandes, sorties, JUnit et manifestes
sont conservés dans `evidence.zip`. Les SDK et caches existants sont réutilisés.
Le replay de l'ancien objet constitue un contrôle causal limité, pas un second
SDK de référence complet. Après ajout des 24 cas, le SDK reste identique à celui
des ports/corpus/benchmarks ; seul le contrat de fixture et son Memcheck sont rejoués.

Le premier garde Java Windows manque de permissions dans TEMP avant ses tests.
Un répertoire temporaire du SDK permet les neuf contrats ; le wrapper Gradle
rencontre ensuite un verrou de cache utilisateur inaccessible. Son même graphe
préparé passe avec l'accès requis, sans copie du cache ou modification du produit.
Les premières commandes Memcheck omettaient le protocole des remplacements
new/delete et interceptaient ces fixtures : erreurs d'appariement conservées,
hors des passages qualifiés. Le protocole documenté préserve les providers de
l'exécutable et le suivi libc ; aucune erreur n'est filtrée ni contrôle désactivé.
Voir le [manuel Valgrind](https://valgrind.org/docs/manual/manual-core.html#opt.soname-synonyms).

Le [repère raster partagé](../ground-raster-frame-20261025/README.md) reste à
intégrer sous ownership stable, captures par résolution, mises à jour partielles,
quotas et publication atomique. Les deux extras de projection, différences
d'actions, corps/physique, autres ports non couverts et horloges globales gardent
leurs critères. Remaining reste **122 cochées / 100 ouvertes**, aucun ticket global clos.

Après vérification, 190 artefacts Windows (5 145 354 octets) et 108 artefacts
WSL (13 891 862 octets) fermés sont retirés. Les reçus et le script borné restent
dans `retirement.zip`. Le nouveau binaire de référence streaming, les SDK, caches
et anciennes références actives sont conservés. Volumes logiques uniquement,
sans revendication de contraction du VHD.
