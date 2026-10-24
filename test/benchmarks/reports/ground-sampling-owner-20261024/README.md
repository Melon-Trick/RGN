# Propriétaire des calculs d’échantillonnage Ground — 24 octobre 2026

ARCH-001/LINT-002, base `3ec6d18d`. La régénération CMake déclenchée par le lot
de diagnostics C a révélé un défaut antérieur : le correctif de contour sans
échantillons avait porté le builder de détail à 1335 lignes pour un plafond
de migration de 1321. Les anciens builds incrémentaux passaient sans rejouer
ce garde. Les deux erreurs de configuration et les sources identiques à HEAD
avant extraction sont retenues ; le nouveau test C n'est pas la cause du dépassement.

Les deux calculs purs `getJitterX/Y` appartiennent maintenant au header privé
de géométrie de détail déjà existant. Le builder importe leur contrat ; les
anciennes définitions sont retirées. Aucun nouveau fichier de production,
algorithme, mode, défaut ou type public. Les facteurs entiers, le masque et
l'ordre des calculs restent identiques. Le plafond de source est **resserré
à 1319**, sans changer le budget technique des autres fichiers ni les quotas
de navigation. Le builder reste un kernel historique de plus de 600 lignes ;
cette extraction ne clôt pas sa décomposition globale.

Cinq catégories de qualification :

- **Configuration.** Le garde indépendant refuse les sources de référence sur
  chaque OS, 1335 > 1321. La configuration complète et la compilation passent
  après extraction sur Windows/Linux ; la régénération Linux prend 605,33 s.
  Le plafond après extraction correspond au comptage CMake, pas à un seuil élargi.
- **Contrat et architecture.** Les deux corps sont déplacés sans changement
  dans le propriétaire géométrique existant. Entrée entière, sorties normalisées
  déterministes ; O(1) en temps et espace auxiliaire, aucun état, allocation ou
  callback. Les candidats de maillage restent privés ; certification et
  publication appartiennent toujours aux propriétaires Ground existants.
- **Valeurs.** 131 094 comparaisons de bits par OS : période basse complète
  de 65 536 indices sur chaque axe, plus onze frontières signées. Les anciens
  corps sont compilés comme référence privée. La comparaison est interne à chaque
  plateforme ; aucune portabilité vers des formats de float non pris en charge
  n'est annoncée.
- **Code compilé.** Les archives brutes diffèrent. Le désassemblage montre trois
  immédiats de ligne source dans les appels d'assertion existants : 1102→1086
  et deux occurrences de 869→853. Ces valeurs sont vérifiées contre les positions
  réelles des deux expressions dans les sources. Remettre seulement ces trois
  arguments à leurs anciennes valeurs reconstruit chaque objet puis l'archive
  native entière octet par octet. Les archives de référence compressées et les
  deux objets sont retenus pour une vérification indépendante. Aucun calcul,
  branchement ou accès mémoire n'est ignoré. Les 82 objets FFI par OS restent
  identiques ; l'objet géométrique consommateur reste identique. Les callbacks
  d'assertion reçoivent réellement les nouvelles lignes correctes : les binaires
  livrés ne sont pas normalisés.
- **Contrats et gardes.** Quatre contrats Ground avant/après par OS : général
  (dont la matrice de 720 constructions/1440 routes/144 refus), partitions,
  ownership de build et LoD C. Les références avant sont explicitement des
  binaires existants figés ; elles ne constituent pas un build frais réussi.
  Deux revues Clang strictes avant/après et un consommateur du header avec `-I`
  passent ; ses définitions ne sont donc pas seulement couvertes par `-isystem`.
  Configuration, baseline164 et frontières de packages passent sous Windows.

Les premiers contrôles d'identité brute sont conservés en échec. Leur résultat
n'est pas transformé en identité binaire : la qualification finale borne
exactement les trois données de localisation. Le premier probe Windows termine
ses comparaisons mais son contrôle de sortie oublie CRLF ; le texte brut et ce
rejet sont conservés. Le premier consommateur Clang du header signale les deux
fonctions de référence privées à linkage externe ; leur placement dans un
namespace anonyme corrige seulement le probe. Le conflit de copie de son résultat
Linux est réparé en récupérant le processus déjà terminé, sans relancer sa comparaison.

ABI1.139, schéma, limites de travail et choix utilisateur conservés. Le code de
navigation étant identique hors ces arguments diagnostiques, la
[qualification des corpus, ports et benchmarks](../ground-zero-sampling-20261024/README.md)
reste sa preuve datée ; aucune nouvelle campagne Java/Recast/CPU/GUI ni gain de
performance n'est revendiqué. Les modifications du helper C en attente ne sont
pas intégrées à ce commit ; elles seront qualifiées dans leur propre lot.
120 cases cochées/102 ouvertes, 11 tickets actifs ; ARCH-001/PLAN-001/LINT-002
et les neuf grands refus Ground restent ouverts.

[Qualification](qualification.json) · [Preuves et archives reconstructibles](evidence.zip) ·
[Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/ground-sampling-owner-20261024/verify.py --check-source
```
