# ARCH-001 / PLAN-001 — matérialisation de sortie CBS

Le scheduler compose maintenant trois contrats distincts : création du scratch
de trajectoires, admission du payload, copie dans les schedules retournés.
`cbs/output_payload.h` possède son scratch PMR et emprunte sa resource ; les
vecteurs standard retournés possèdent leurs données. Le contrôle final et la
publication atomique restent dans leurs orchestrateurs existants.

Préparation **102 → 97** ; conversion de trajectoire **3**, construction du
scratch **1**, copie standard **4**. Cette séparation n'ajoute pas de stratégie
sélectionnable ni de callback : ce sont des conversions sous contrats de valeur,
sans changement de recherche, objectif, quotas, géométrie, ABI ou modes publics.
Les préconditions sont documentées et vérifiées par assertions ; le témoin
d'admission est emprunté pendant la copie. Le scheduler garde scratch et leases
vivants jusqu'au dernier contrôle d'exécution.

## Validation Linux Clang 22 Release

- **10/10** CBS ciblés ; nouveaux contrats catalogue/fixe, hold initial retardé,
  horizon commun, métadonnées de la route sélectionnée, identités et données
  retournées indépendantes des entrées et du scratch détruit. Injection des
  trois refus d'allocation du scratch : aucune allocation partielle conservée.
- **17/17** CBS/Recast Dungeon/Undulating, éditions et deux sens ; **35/35**
  coordination et Java FFM/Spotless/Javadoc/publication locale. La campagne
  historique de onze refus d'allocation ordinaire vérifie zéro publication et
  diagnostics cohérents. Contrôles finaux d'annulation historiques conservés.
- **6/6** contrats des cartes Studio, deux workers, Volume isolé
  **130,914 s** sous le timeout original 240 s. Douze scènes / 36 arrivées,
  huit refus distincts du graphe fin au quota 65 536 ; rapports/scènes conservés.
  La [preuve visuelle précédente](../studio-coordination-maps-20261003/README.md)
  décrit ces trajectoires inchangées ; aucune image supplémentaire n'est
  présentée comme preuve d'un nouveau comportement.
- Clang-tidy strict propre sur les deux unités ; AST au seuil d'inventaire zéro.
  Équivalence lexicale des holds, parcours des knots, allocations PMR et
  standard, copies de métadonnées ; préfixe capture/search et contrôle final
  inchangés après adaptation des paramètres. Ownership relu séparément.
- Gardes produit, imports Java, IDE et diff du checkout principal conservés.

## Comparatif contrôlé

Référence `54d604ef`, binaire préservé avant l'extraction. Copie WSL sur
`c738208c` avec les changements de source du lot d'admission ; la source
référence et les quatre sources candidates LF sont conservées/hashées.
Les dépendances inchangées sont celles de la référence ; reconstruire avec
les sources candidates de l'archive, puis utiliser les producteurs conservés.

Huit alternances référence/candidat/contrôle, un warmup, profil historique
10 % / 5 ms : **41 métriques exactes sur 26 logs**, catalogues physiques
2/16/64/128 dans les deux sens. Processus **1 114,42 → 1 111,53 ms** ;
natif avec lancement **1 069,75 → 1 066,70 ms**, MAD **10,03 / 13,98 ms**.
Gardes et contrôles référence bidirectionnels **passed** ; variation compatible
avec le bruit, aucun gain général revendiqué.

A11 reste ouvert sur capture/admission de recherche et services géométriques.
Les deux catalogues Volume 24 restent au million de contrôles. Les limites
physiques et la qualification globale restent dans `remaining.md` ; les
[sources et critères d'expériences CBS](../../../../docs/cbs_scalability.md)
ne constituent pas des améliorations déjà intégrées.

`evidence.zip` : 173 entrées, 2 110 189 octets,
SHA-256 `2412ad3044865899ca0c2acdf60fb1c11c37b1b99562e278bccbe762ecc9276f`.
Le manifeste conserve chaque taille/hash, logs, sources, référence, configuration
et producteurs ; le contenu de l'archive est relu et vérifié lors de l'assemblage.
