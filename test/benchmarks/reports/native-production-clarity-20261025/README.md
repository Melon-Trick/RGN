# Contrats privés et contrôle de flux natifs

Qualification ciblée du 25 octobre 2026, référence `5f0b45a3`, sous LINT-002/ARCH-001.
Quatre sources de production, huit diagnostics de la base statique conservée,
sans changement de seuil, défaut, mode ou contrat public.

Le filtre Ground importe son propriétaire de rasterisation et utilise `nullptr`.
Les deux branches de rejet identiques deviennent une disjonction avec le même
ordre court-circuité ; les expressions sont pures. L'indentation du retrait de
sommet est corrigée sans changer ses tokens. Le collecteur de polygones devient
local à son unité : il implémente toujours `rgnGroundQueryPolyQuery`, emprunte
les tampons pendant l'appel synchrone et ne possède aucune publication.
La validation de connectivité parcourt directement les portails de sa copie
privée immuable, dans le même ordre, avant publication atomique inchangée.
Ces helpers restent dans leurs propriétaires existants ; aucune autorité,
API parallèle ou hiérarchie supplémentaire n'est introduite.

| Catégorie | Résultat conservé |
| --- | --- |
| Sources et diagnostics | Huit diagnostics initiaux archivés ; les quatre sources passent Clang strict sans nouvelle suppression. Les transformations exactes sont vérifiées, avec normalisation CRLF/LF explicite. |
| Consommateurs et frontières | `ground-build` + `incremental` + `bindings` : 50 contrats CTest puis Gradle FFM/publication par OS. 193 headers publics et trois fichiers de configuration inchangés. Trois membres SDK changent sur 427 par OS ; 424 restent identiques, dont le retrait de sommet. |
| Corpus historiques | Trois mondes Recast, originaux/édités et deux directions : 104 paires JSON et 12 paires CSV Linux concordantes hors quatre timers et bijection contrôlée des identités opaques. Les 29 routes sérialisées sont exactement identiques. |
| Mémoire | Trois unités modifiées et deux consommateurs existants instrumentés ASan/UBSan/float-cast-overflow ; deux consommateurs du SDK complet sous Memcheck : 171 850 allocations/libérations, zéro erreur et zéro bloc vivant en sortie. Le reste du SDK n'est pas instrumenté. |
| Benchmarks | 21 contrats originaux passent : huit entrées binaires identiques et treize comparaisons appariées, avec métriques, préchauffage, huit tours et contrôles de référence stables. Aucun échec ni résultat inconclusif. |

Streaming : médianes référence/candidat **179,8475 / 175,9195 ms**, contrôle
**178,9315 ms**, sous la limite relative de 197,83225 ms et le plafond original
de **320 ms**, inchangés. Ces mesures établissent la non-régression dans cette
campagne ; aucun gain CPU n'est revendiqué. Les trois membres modifiés interdisent
de déclarer les deux SDK entiers identiques.

![Requête native Ground](ground-query.png)

Exemple candidat inspecté : orange = route monolithique, cyan = route streamée,
1 612 triangles, 13,37 m, 48 points et sept polygones pour les deux routes,
zéro action. Le relief est amplifié ×4 et indiqué sur l'image. Ce visuel compare
deux modes du candidat, pas deux versions du code ; aucune qualification GUI
ou physique globale n'en est déduite.

Les 777 fichiers de preuve, soit 135 984 808 octets décodés, sont conservés dans
`evidence.tar.xz` (**733 812 octets**). Le ZIP initial de 22 853 271 octets a été
recompressé sans perte puis retiré après vérification de chaque membre ;
`evidence.json` conserve tous les hashes. Le writer partagé
`tools/editor/campaign/evidence.py` produit les preuves ; le propriétaire local
de recompression déjà utilisé par le nettoyage vérifie le remplacement.
`qualification.json` conserve commandes, identités et limites ; l'archive contient
les scripts de campagne, sources avant/après et sorties brutes.

Après vérification, **291 660 186 octets Windows** de stage/doublons, huit anciens
objets et l'unique archive statique de comparaison devenue inutile sont retirés.
Les **six scratchs WSL fermés**, soit **206 075 399 octets Linux logiques**, sont
également retirés. Les reçus `retirement-*.json.xz` conservent chemins et hashes,
sans doublonner les SDK courants. Sept sorties ELF de mémoire/sérialisation ont
leur hash enregistré au retrait, pas avant les tests : leurs commandes réussies
et résultats restent archivés. Aucun fichier extérieur aux racines inventoriées
n'est supprimé ; aucune réduction du VHD Windows n'est revendiquée.

Le relevé `storage-after.json` mesure environ **31,990 Go dans le checkout**,
dont **21,145 Go dans build**, avec **170,273 Go libres** à cet instant ; tailles
logiques, liens non suivis. Deux liens de bibliothèque WSL non lisibles par le
scanner Windows sont explicitement recensés, sans masquer cette limite.
La politique permanente reste dans [le cycle de vie](../../../../docs/storage_lifecycle.md).

Rejouer le vérificateur sans extraction ni reconstruction :

```sh
python test/benchmarks/reports/native-production-clarity-20261025/verify.py --check-source --check-build
```

Il relit les membres, refait les comparaisons JSON/CSV, les contrôles métriques
et temporels avec les propriétaires partagés et vérifie les reçus. Son cache
temporaire utilise O(T) mémoire pour T octets décodés ; aucun cache disque n'est
créé. Les deux erreurs de préparation des lecteurs sont décrites explicitement
dans `qualification.json` ; elles précèdent leur validation finale réussie et
n'affectent pas les résultats natifs.

Les 26 sources de production en refus au relevé `c42ccf5b` sont maintenant
couvertes par les lots ciblés de dépendances, Vulkan conditionnel et ce lot.
**Les 39 fixtures de cette base restent à qualifier**, ainsi que les 11 sources
non configurées et les portées plateformes/headers/Studio/Java non couvertes.
Ce n'est pas un nouveau scan global. SDK Vulkan-ON complet, C/Java GPU,
architecture globale et neuf grands refus Ground restent ouverts.
Remaining reste à **120 cochées / 102 ouvertes**, 11 tickets actifs ; aucune
case ou dette globale n'est fermée par cette qualification ciblée.
