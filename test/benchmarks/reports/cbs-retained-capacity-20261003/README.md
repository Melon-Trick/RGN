# ARCH-001 / PLAN-001 — capture de capacité retenue CBS

`cbs/retained_capacity.h` porte la valeur privée `CbsRetainedCapacity` et son
contrat de calcul. Elle possède les identités triées des participants remplacés,
compte les tiers conservés et leurs points, puis calcule la capacité disponible.
Le scheduler conserve verrou, snapshot, resource PMR non réclamante, cache et
indices. Aucun accès privé supplémentaire, copie de trajectoire, callback,
recherche ou publication déplacé dans ce helper.

La valeur est mobile sans allocation et non copiable ; sa resource doit lui
survivre. Les catalogues sont déjà validés et la table garantit un total de
points représentable. Les gardes précèdent les soustractions. Une capacité
résiduelle nulle n'est pas une trajectoire faisable : le contrôle de nœud existant
conserve cette responsabilité. Le quota de récupération borne aussi les points.

Préparation **68 → 62**, calcul cohérent **6**. Croissance du vecteur d'identités,
tri, ordre des contrôles, allocations/cache/indices et durées de vie inchangés.
A11 reste ouvert sur construction des indices, services de paires et admission
de recherche ; aucune conformité globale annoncée.

## Validation Linux Clang 22 Release

- **10/10** CBS ciblés, avec le dernier contrôle d'indépendance des identités
  rejoué après son ajout. Routes fixes et catalogues, deux ordres : propriétaires
  remplacés exclus des tiers, identités triées possédées indépendamment de la
  source, points des tiers conservés, caps table/récupération et libération PMR.
- Trois refus de capacité distincts : nombre de tiers, points retenus et somme
  participants/tiers ; aucun scratch conservé. Frontière de points pleine et
  plafonds `size_t` larges sans sous-dépassement.
- Cinq quotas mémoire : 0/8/16/23 refusent, 24 accepte sur cette ABI uint64.
  Le résultat retient 16 octets mais la croissance doit admettre le chevauchement
  temporaire de 8 + 16. Refus et destruction libèrent le ledger. Cette
  caractérisation conserve l'ordre historique, sans réserver d'avance.
- **17/17** CBS/Recast Dungeon/Undulating, éditions et deux sens ; **35/35**
  coordination et Java FFM/Spotless/Javadoc/publication locale. Refus ordinaires
  d'allocation et annulation/publication atomique historiques conservés.
- **6/6** cartes Studio à deux workers ; Volume isolé **127,033 s**, timeout
  original 240 s. Douze scènes / 36 arrivées, huit refus de capacité au quota
  original 65 536, rapports bruts conservés. Les
  [images des mouvements inchangés](../studio-coordination-maps-20261003/README.md)
  ne prouvent pas les autres cas de foule ou les catalogues à 24.
- Clang-tidy strict propre dans les deux unités ; inventaire AST au seuil zéro,
  pas de nouveau seuil. Gardes identité RGN, imports Java, IDE et diff propres.
- Quatre contrôles lexicaux après adaptation des noms : croissance/tri/comptage/
  calculs/ordre des refus ; préfixe validation/mémoire/temps/extrémités ; suffixe
  cache/indices/oracles/recherche/sortie ; recherche binaire des propriétaires.
  Ces contrôles complètent les contrats, sans preuve universelle de comportement.

## Comparatif contrôlé

Référence **859b4569**, binaire/source préservés avant extraction. Copie WSL
sur c738208c ; quatre sources candidates LF hashées, référence complète à
reconstituer depuis 859b4569, configuration et producteurs retenus.

Huit alternances référence/candidat/contrôle, un warmup, profil conservé
10 % / 5 ms : **41 métriques exactes sur 26 logs**, catalogues physiques
2/16/64/128 dans les deux sens. Processus **1 074,50 → 1 113,16 ms** ;
natif avec lancement **1 024,25 → 1 066,71 ms** (**+4,15 %**), MAD
**18,14 / 62,18 ms**. Gardes et contrôles référence bidirectionnels **passed**.
La médiane native du contrôle référence atteint 1 123,10 ms ; variabilité
marquée conservée, aucun gain ni stabilité de timing générale revendiqué.

Les deux catalogues Volume 24 restent refusés au million de contrôles ; pas de
quota augmenté ni exception de scène. Les [critères CBS](../../../../docs/cbs_scalability.md)
fixent la suite après les frontières restantes de préparation.

`evidence.zip` : **204 entrées**, **2 172 475 octets**,
SHA-256 `4f505102d52a45a7bd55027a168b066a3566b31f8222b711e7c140b4a453476f`.
Tailles/hashes et contenu de l'archive relus. L'essai de compilation refusé puis
corrigé est conservé ; seule la qualification finale est annoncée.
