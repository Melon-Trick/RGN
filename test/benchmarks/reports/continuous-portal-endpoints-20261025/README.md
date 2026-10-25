# Portails continus : composer les endpoints du provider

STREAM-001/REG-002/ARCH-001, 25 octobre 2026, référence `8f547558`.
L'assembleur multidomaine réinsérait le représentant théorique d'un portail
après projection des routes locales. Un arrondi suffisait pour laisser ce point
supplémentaire hors de toutes les plages déclarées. Le producteur commun retient
maintenant les endpoints natifs et leurs métadonnées. Les liens/actions explicites
conservent leurs endpoints exacts ; aucune fusion par proximité ou attribution
de support inventée. Une route locale manquante refuse la composition du portail.

La sélection de deux valeurs prend O(1) temps/état sans allocation ni callback.
Le compositeur et les propriétaires existants restent seuls responsables de leurs
buffers, diagnostics et publication. Aucun mode, réglage, défaut, retry, ABI ou
algorithme Java ajouté. Le certificat de mouvement reste distinct : une ouverture
entre surfaces ne certifie pas sa corde, son corps ou sa dynamique.

## Cinq catégories de validation

1. **Régression causale** : huit configurations d'arrondi, seize parcours dans
   les deux sens, deux axes, deux signes et budget activé/désactivé. L'ancienne
   implémentation échoue sur l'attribution ; la correction conserve trois points
   et leurs propriétaires. Les réponses partielles, plus coûteuses, projetées loin,
   interruptions, libérations et actions explicites gardent leurs contrôles.
   Dix contrats natifs passent sur Windows et Linux.
2. **Corpus et classement exhaustif** : les mêmes 368 comparaisons Windows
   passent de **269 points refusés à 2** : Dungeon 7→0, Undulating marche 144→0,
   liens 118→2. Le rejeu Linux des six audits historiques à 64 paires conserve
   **1 536 comparaisons / 281 158 points**, zéro route perdue et zéro point
   orphelin. Les **33 refus géométriques restent présents**, tous attribués à une
   action : 6 départs, 27 réceptions. Cinq audits stricts passent, Undulating liens
   refuse encore 16 puis 17 points. Six extras et 45 différences de nombre d'actions
   restent des constats ouverts ; les anciens relevés ne sont pas réécrits.
3. **Consommateurs et ports** : les 29 captures streaming sont identiques à
   l'octet au lot précédent, par OS ; vingt routes trouvées gardent **20/20
   admissions** linéaires. Dix contrats bindings/provider, Gradle check/nativeTest
   et publication passent par OS. ABI1.139 inchangée. Ce lot ne requalifie pas
   globalement Studio ou l'arrivée physique de toutes ces routes.
4. **Revue et mémoire** : les deux unités C++ modifiées passent Clang-tidy22
   sans diagnostic. Memcheck SDK complet sur portails, composition et multidomaine :
   **3 636 allocations = libérations, zéro erreur et zéro octet vivant**.
5. **Non-régression mesurée** : objets des vingt benchmarks identiques ; seuls
   navigation-engine, ground-streaming et multi-domain changent d'ELF. Les 21
   gardes absolus passent, ainsi que les comparaisons fonctionnelles strictes et
   les huit triplets de temps relatif des trois binaires. **Le garde interne
   streaming échoue** : candidat382,254ms et contrôle564,932ms dépassent320ms.
   Médianes207,6245→197,271ms ; aucune accélération CPU n'est revendiquée avec
   ces pics. Seuils/workloads inchangés, aucune relance jusqu'au vert.

![Compteurs natifs et classification des refus](support.png)

À gauche, mêmes workloads Windows avant/après, rouge/vert. À droite, les 33
refus Linux classifiés individuellement ; zéro point sans propriétaire ne signifie
pas zéro défaut géométrique. Les axes sont propres aux deux mesures indiquées.

## Limites, prochaine action et preuve conservée

Le classement indépendant omet explicitement la fixture de simulation physique ;
il reprend les mêmes builds, requêtes et contrôles de support. Ses douze résumés
sont identiques au rejeu complet, qui conserve la fixture physique. L'observateur
n'est donc pas présenté comme une seconde qualification physique.

Deux témoins Windows sont des réceptions d'action à environ5000m : les prédicats
XY rationnels les placent hors de tous les triangles retenus. Distances à l'arête
la plus proche : environ0,148mm et0,071mm. Les points natifs suivants sont projetés
sur la surface ; déplacer l'endpoint après publication casserait son identité.
Prochaine action : vérifier l'attachement/publication des endpoints chez le
producteur de liens, avec régression minimisée et variation des coordonnées.
Le contrat amont distingue également la projection sur détail et sur bordure :
[documentation officielle Detour](https://recastnav.com/classdtNavMeshQuery.html).
Cela guide l'investigation, sans attribuer à l'amont notre défaut par supposition.

L'attribution des jonctions est qualifiée dans ce corpus ; STREAM-001, les actions,
les corps, les cordes et REG-002 restent ouverts. Les 33 refus ne sont ni supprimés
ni convertis en succès. L'audit historique complet reste non passant.

```text
python test/benchmarks/reports/continuous-portal-endpoints-20261025/verify.py --check-source
```

`evidence.zip` conserve commandes, sources avant/après, captures, résultats et
manifeste SHA-256. Chaque audit Linux a été archivé/vérifié avant retrait de ses
sorties brutes. Les premiers lancements d'outillage mal sélectionnés et l'absence
de runtime MinGW dans PATH restent documentés, hors des passages fonctionnels.
Les SDK courants et références actives sont réutilisés ; aucun SDK copié.
Le lot retire295,670Mo logiques de produits générés, y compris les captures
Linux compactées au fil des cas ; reçus et script borné dans `retirement.zip`.
L'archive finale occupe21,837Mo. Les ELF actifs restent en place ; aucun retrait
de données utilisateur ni contraction du VHD n'est déduit de ces compteurs.
