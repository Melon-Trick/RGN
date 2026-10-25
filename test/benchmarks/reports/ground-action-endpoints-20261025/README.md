# Actions Ground : endpoints sur leur surface avant publication

STREAM-001/ARCH-001/REG-002, 25 octobre 2026, rÃ©fÃ©rence `d224f2cb`.
L'attachement des liens pouvait arrondir une projection hors du triangle dÃ©taillÃ©.
L'extracteur rÃ©parait ensuite ses points de surface, mais devait garder l'endpoint
d'action exact dÃ©jÃ  publiÃ© : 33 refus de support restaient dans l'audit historique.

Le calcul de rÃ©paration existant appartient maintenant au contrat Query
`rgnGroundQueryNavMesh::roundSurfacePoint`, partagÃ© par l'extraction et l'attachement des deux
endpoints. Le noyau l'applique **avant le contrÃ´le de rayon et la publication**.
Une reprÃ©sentation non admise suit le refus d'attachement existant. Le calcul
gÃ©omÃ©trique est conservÃ©, avec sa borne de quatre pas binary32 dÃ©sormais nommÃ©e ;
aucune tolÃ©rance spatiale, recherche d'Ã©tage ou configuration mÃ©tier ajoutÃ©e.
Les actions gardent leurs identitÃ©s/endpoints publiÃ©s, sans correction tardive.

L'implÃ©mentation commune est dans le fichier gÃ©omÃ©trique Query existant, avec
dÃ©pendance explicite vers les primitives pures Foundation. L'ancien `.cpp` et
son en-tÃªte sont retirÃ©s avec l'entrÃ©e CMake. L'adaptateur XYZ/Y-up reste privÃ©
Ã  l'extraction. Les vues de liens attachÃ©s lisent les mÃªmes vertices que les
actions ; les diagnostics non attachÃ©s conservent la cible de gÃ©nÃ©ration.
ABI 1.139, schÃ©ma, baseline 164, modes, budgets et autoritÃ©s restent inchangÃ©s.

Le contrat prÃ©cise O(d) temps pour d triangles dÃ©taillÃ©s et O(1) espace
auxiliaire/retenu, borne de recherche constante incluse, sans allocation/callback.
Le coÃ»t de construction/capture/publication reste celui de ses propriÃ©taires.
Ce correctif ne revendique ni gain asymptotique ni accÃ©lÃ©ration CPU.

## Cinq catÃ©gories de validation

1. **RÃ©gression causale** : deux triangles et un lien reproduisent 512 refus
   sur 2 304 contrÃ´les avant correction, sans prÃ©misse refusÃ©e. Trois Ã©chelles,
   trois translations dontÂ±5000m, deux axes, deux sens et 64 projections par cas.
   Le test permanent passe aprÃ¨s correction. Les 26 contrats Ground par OS,
   dont les anciennes actions/capacitÃ©s/publications, passent ; trois contrats
   finaux puis le test d'attachement sont rejouÃ©s aprÃ¨s rÃ©paration des imports.
2. **Corpus externe complet** : les trois corpus stricts Windows passent,
   anciens deux refus Undulating liensâ†’zÃ©ro. Les six audits historiques Linux
   passent aussi : **1 536 comparaisons / 281 073 points, zÃ©ro refus de support**,
   avant/aprÃ¨s Ã©dition, marche/liens et deux sens. L'observateur gÃ©omÃ©trique,
   qui omet explicitement la fixture physique, donne les mÃªmes douze rÃ©sumÃ©s
   que le rejeu complet conservant cette fixture. Six extras et45diffÃ©rences
   de nombre d'actions restent prÃ©sents : ce n'est pas une Ã©quivalence des routes.
3. **Consommateurs et transports** : les 29 captures plates restent identiques
   Ã  l'octet par OS, avec 20/20 admissions linÃ©aires. Douze contrats bindings,
   provider et mouvement, Gradle check/nativeTest et publication passent par OS.
   Un observateur vÃ©rifie60 correspondances exactes entre vues publiques de
   liens et endpoints d'actions sÃ©lectionnÃ©es, sans qualification physique gÃ©nÃ©rale
   ou session GUI Studio dÃ©duite.
4. **Revue et mÃ©moire** : cinq unitÃ©s Clang-tidy 22 propres. Les diagnostics
   initiaux d'imports directs sont conservÃ©s ; les quatre objets gÃ©omÃ©trie/test
   restent identiques Ã  l'octet aprÃ¨s correction. Memcheck SDK complet :
   **677 332 allocations = libÃ©rations, zÃ©ro erreur et zÃ©ro octet vivant**.
   Les 1,588 Go cumulÃ©s allouÃ©s ne sont ni le RSS de pointe ni le budget retenu.
5. **Non-rÃ©gression mesurÃ©e** : les objets des vingt workloads sont identiques,
   17 ELF sont inchangÃ©s ; seuls Ground navigation/streaming/scenarios changent.
   Les 21 gardes absolus, comparaisons fonctionnelles strictes et huit triplets
   contrÃ´lÃ©s de chacun des trois binaires passent. Streaming : mÃ©dianes
   rÃ©fÃ©rence180,866ms/candidat179,407ms ; maximum candidat 184,053 ms et contrÃ´le
   194,603 ms sous 320 ms. SÃ©rie unique, seuils inchangÃ©s, aucun essai jusqu'au vert.
   Cela ne ferme pas les anciens refus d'horloge ou la performance globale.

![RÃ©gression minimale et corpus complet](endpoints.png)

Rouge : refus avant ; vert : aprÃ¨s, zÃ©ro dans les deux panneaux. Les amplitudes
sont propres aux deux mesures indiquÃ©es. L'audit concerne les points discrets ;
il ne certifie pas les cordes, un corps balayÃ© ou toute exÃ©cution hÃ´te.

## Preuves, limites et suite

```text
python test/benchmarks/reports/ground-action-endpoints-20261025/verify.py --check-source
```

L'archive conserve sources avant/aprÃ¨s, suppressions, commandes, sorties, captures,
manifeste SHA-256 et Ã©quivalence du calcul dÃ©placÃ©. La rÃ©duction initiale du
tÃ©moin rÃ©el a Ã©tÃ© bornÃ©e Ã 256 essais plus une confirmation finale par tentative ;
elle reste volumineuse et n'est pas prÃ©sentÃ©e comme la fixture minimale. La
rÃ©gression finale Ã  deux triangles isole directement la mÃªme classe d'erreur.
Les erreurs initiales d'adaptateur/import/sÃ©lection d'outillage restent conservÃ©es
hors des passages fonctionnels. Les SDK et caches configurÃ©s sont rÃ©utilisÃ©s.

Les refus de support Ã©tablis sont corrigÃ©s dans ce corpus. STREAM-001 reste
ouvert pour la connectivitÃ©, les diffÃ©rences d'actions, cordes, corps et physique.
Prochaine action : caractÃ©riser les six extras et45Ã©carts sur les mÃªmes entrÃ©es,
en sÃ©parant projection, connectivitÃ© et choix de route. La case gÃ©nÃ©rale des
contre-exemples/paritÃ© n'est pas fermÃ©e Ã  partir du seul support discret.

Nettoyage vérifié contre les empreintes archivées : 120 277 622 octets Windows
(430 fichiers) et 6 699 756 octets WSL (175 fichiers) retirés, dont les deux
objets de la source supprimée. Les sorties brutes historiques avaient déjà été
compactées puis retirées par cas ; leurs volumes sont consignés séparément.
`retirement.zip` conserve le script borné et les reçus. Les SDK, caches et
références ELF actifs restent disponibles ; ces octets sont logiques, sans
revendication de contraction du VHD. Le renderer ponctuel est conservé dans
ce rapport et retiré du catalogue général des outils.
